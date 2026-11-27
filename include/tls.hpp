#pragma once

#include <deque>
#include <algorithm>
#include <stdexcept>
#include <span>
#include <asio/read.hpp>
#include <asio/write.hpp>
#include <asio/buffer.hpp>
#include <asio/impl/read.hpp>
#include <asio/registered_buffer.hpp>
#include <botan/auto_rng.h>
#include <botan/hex.h>
#include <botan/certstor.h>
#include <botan/certstor_system.h>
#include <botan/credentials_manager.h>
#include <botan/tls.h>
#include <botan/tls_client.h>
#include <botan/tls_policy.h>
#include <botan/x509cert.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// Перехватываем исходящие данные TLS
class ClientHelloCallbacks final : public Botan::TLS::Callbacks {
public:
    // Зашифрованные исходящие TLS-данные
    std::vector<uint8_t> output;

    // Расшифрованные входящие application data records
    std::deque<std::vector<uint8_t>> received;

    std::string last_alert;

    void tls_emit_data(std::span<const uint8_t> data) override {
        output.insert(output.end(), data.begin(), data.end());
    }

    void tls_record_received(
        uint64_t,
        std::span<const uint8_t> data
    ) override {
        received.emplace_back(data.begin(), data.end());
    }

    void tls_alert(Botan::TLS::Alert alert) override {
        last_alert = alert.type_string();
    }

    std::vector<uint8_t> take_output() {
        std::vector<uint8_t> result;
        result.swap(output);
        return result;
    }

    std::vector<uint8_t> take_received() {
        if (received.empty()) {
            return {};
        }

        auto result = std::move(received.front());
        received.pop_front();

        return result;
    }
};

// Хранилище доверенных сертификатов:
// системное + (опционально) свой самоподписанный сертификат / CA из файла
class ClientCredentials final : public Botan::Credentials_Manager {
public:
    explicit ClientCredentials(const std::string& trusted_cert_path = "")
    {
        if (!trusted_cert_path.empty()) {
            custom_store.add_certificate(
                Botan::X509_Certificate(trusted_cert_path)
            );
        }
    }

    std::vector<Botan::Certificate_Store*>
    trusted_certificate_authorities(
        const std::string&,
        const std::string&
    ) override {
        return { &custom_store, &cert_store };
    }

private:
    Botan::System_Certificate_Store cert_store;
    Botan::Certificate_Store_In_Memory custom_store;
};

// Генерируем и возвращаем исходящие байты при запуске TLS handshake
inline std::vector<uint8_t> generate_client_hello(
    const std::string& hostname,
    uint16_t port = 443
) {
    auto callbacks = std::make_shared<ClientHelloCallbacks>();
    auto rng = std::make_shared<Botan::AutoSeeded_RNG>();

    auto session_manager =
        std::make_shared<Botan::TLS::Session_Manager_In_Memory>(rng);

    auto credentials = std::make_shared<ClientCredentials>();
    auto policy = std::make_shared<Botan::TLS::Default_Policy>();

    {
        Botan::TLS::Client client(
            callbacks,
            session_manager,
            credentials,
            policy,
            rng,
            Botan::TLS::Server_Information(hostname, port),
            Botan::TLS::Protocol_Version::TLS_V13
        );

        // Конструктор Client запускает handshake.
        // tls_emit_data сохраняет отправляемые TLS-байты.
    }

    return callbacks->output;
}


class TlsNetwork : public Network
{
private:
    std::shared_ptr<ClientHelloCallbacks> callbacks;
    std::shared_ptr<Botan::AutoSeeded_RNG> rng;

    std::shared_ptr<Botan::TLS::Session_Manager_In_Memory> session_manager;
    std::shared_ptr<ClientCredentials> credentials;
    std::shared_ptr<Botan::TLS::Default_Policy> policy;

    std::unique_ptr<Botan::TLS::Client> tls_client;

    // Читаем один полный TLS Record из TCP
    std::vector<uint8_t> read_tls_record()
    {
        uint8_t header[5];

        asio::read(socket, asio::buffer(header, 5));

        uint16_t length =
            (static_cast<uint16_t>(header[3]) << 8) |
            static_cast<uint16_t>(header[4]);

        if (length > 18432) {
            throw std::runtime_error("TLS record too large");
        }

        std::vector<uint8_t> record(5 + length);

        std::copy(header, header + 5, record.begin());

        if (length > 0) {
            asio::read(
                socket,
                asio::buffer(record.data() + 5, length)
            );
        }

        return record;
    }

    // Отправляем всё, что Botan сформировал через callback
    void flush_tls_output()
    {
        auto data = callbacks->take_output();

        if (!data.empty()) {
            asio::write(socket, asio::buffer(data));
        }
    }

    // Передаём запись в Botan; при ошибке TLS отправляем alert серверу
    // и превращаем исключение Botan в понятный runtime_error
    void feed_record(const std::vector<uint8_t>& record)
    {
        try {
            tls_client->received_data(
                std::span<const uint8_t>(record.data(), record.size())
            );
        } catch (const Botan::TLS::TLS_Exception& e) {
            try { flush_tls_output(); } catch (...) {}
            throw std::runtime_error(
                std::string("TLS error: ") + e.what()
            );
        }
    }

public:

    // ip, port       - куда открывается TCP-соединение (Network)
    // server_name    - имя, которое проверяется по сертификату (SNI + SAN/CN),
    //                  может отличаться от ip
    // trusted_cert   - путь к fullchain.pem (самоподписанный сертификат
    //                  или CA сервера); пустая строка = только системное хранилище
    TlsNetwork(
        string ip,
        uint16_t port,
        MmaFramerConfig conf,
        const std::string& server_name,
        const std::string& trusted_cert = ""
    )
        : Network(ip, port, conf)
    {
        callbacks = std::make_shared<ClientHelloCallbacks>();
        rng = std::make_shared<Botan::AutoSeeded_RNG>();

        session_manager =
            std::make_shared<Botan::TLS::Session_Manager_In_Memory>(rng);

        credentials = std::make_shared<ClientCredentials>(trusted_cert);
        policy = std::make_shared<Botan::TLS::Default_Policy>();

        tls_client = std::make_unique<Botan::TLS::Client>(
            callbacks,
            session_manager,
            credentials,
            policy,
            rng,
            Botan::TLS::Server_Information(server_name, port),
            Botan::TLS::Protocol_Version::TLS_V13
        );

        // Отправляем ClientHello
        flush_tls_output();
    }

    // Завершение TLS handshake
    void complete_tls_handshake()
    {
        while (!tls_client->is_active()) {

            if (tls_client->is_closed()) {
                throw std::runtime_error(
                    "TLS connection closed" +
                    (callbacks->last_alert.empty()
                        ? std::string()
                        : " (alert: " + callbacks->last_alert + ")")
                );
            }

            feed_record(read_tls_record());

            // Например, здесь Botan может отправить Client Finished
            flush_tls_output();
        }
    }

    // Шифрование твоего пакета
    std::vector<uint8_t> encrypt_packet(
        const std::vector<uint8_t>& packet
    )
    {
        if (!tls_client || !tls_client->is_active()) {
            throw std::runtime_error("TLS handshake not completed");
        }

        if (!callbacks->output.empty()) {
            throw std::runtime_error("Pending TLS output");
        }

        tls_client->send(
            std::span<const uint8_t>(
                packet.data(),
                packet.size()
            )
        );

        // Возвращаем готовые TLS Records
        return callbacks->take_output();
    }

    // Получение и расшифровка ответа сервера
    std::vector<uint8_t> decrypt_response()
    {
        if (!tls_client || !tls_client->is_active()) {
            throw std::runtime_error("TLS connection is not active");
        }

        // Читаем, пока не получим application data
        while (callbacks->received.empty()) {

            if (tls_client->is_closed()) {
                throw std::runtime_error("TLS connection closed");
            }

            feed_record(read_tls_record());

            // Отправляем возможные TLS control messages
            flush_tls_output();
        }

        // Возвращаем уже расшифрованные данные
        return callbacks->take_received();
    }

    void send_packet(const std::vector<uint8_t>& packet)
    {
        auto encrypted = encrypt_packet(packet);

        if (!encrypted.empty()) {
            asio::write(socket, asio::buffer(encrypted));
        }
    }
};

int rng (int entropy)
{
    Botan::AutoSeeded_RNG rng;
    auto rand_bytes = rng.random_vec(entropy);

    return std::stoi(Botan::hex_encode(rand_bytes));
}
