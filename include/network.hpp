#pragma once

using Option = std::pair<std::string, std::string>;
using Options = std::vector<Option>;

std::vector<uint8_t> serialize_options(
    const Options& options,
    bool key_first
) {
    if (options.size() > 255)
        throw std::runtime_error("Too many options");

    std::vector<uint8_t> result;

    for (const auto& [key, value] : options) {
        if (key.empty() || value.empty())
            throw std::runtime_error("Empty option key/value");

        if (key.size() > 65535 || value.size() > 65535)
            throw std::runtime_error("Option is too large");

        // Lengths: uint16 big-endian
        result.push_back((key.size() >> 8) & 0xFF);
        result.push_back(key.size() & 0xFF);

        result.push_back((value.size() >> 8) & 0xFF);
        result.push_back(value.size() & 0xFF);

        const auto& first  = key_first ? key : value;
        const auto& second = key_first ? value : key;

        result.insert(result.end(), first.begin(), first.end());
        result.insert(result.end(), second.begin(), second.end());
    }

    return result;
}



struct RequestResponse
{
    vector<string> request;
    vector<string> response;
};


#include <cstdint>

uint32_t req_id;
RequestResponse exchanges;

class Network 
{
    private:
        asio::io_context io;
        MmaFramerConfig conf;
    protected:
        asio::ip::tcp::socket socket;
        uint32_t my_req_id;

    public:


        Network(string ip, uint16_t port, MmaFramerConfig conf_) : socket(io)
        {
            conf = conf_;

            try 
            {
                socket.connect({
                    asio::ip::make_address(ip),
                    port
                });
            } 
            catch (const asio::system_error& e)
            {
                std::cerr << "Connection error: "
                          << e.what() << '\n';
                std::exit(EXIT_FAILURE);
            }

        }

        void send_packet(vector<uint8_t> packet)
        {

            asio::write(socket, asio::buffer(packet));

        }

        void new_req_id()
        {
            req_id++;
            my_req_id = req_id;

        }

        struct Response
        {
            uint32_t req_id;
            string payload;
        };

        Response get_response()
        {
            std::vector<uint8_t> header(conf.header_length);
            asio::read(socket, asio::buffer(header));

            // три 4-байтовых поля лежат в последних 12 байтах заголовка,
            // слот n начинается с header_length - 12 + 4 * (n - 1)
            const size_t base = header.size() - 12;

            uint32_t payload_len = read_u32_be(header, base + 4 * (conf.big_bytes_config.payload - 1));
            uint32_t req_id      = read_u32_be(
                    header, base + 4 * (conf.big_bytes_config.route - 1)
                    );

            std::vector<uint8_t> body(payload_len);
            asio::read(socket, asio::buffer(body));

            exchanges.response.push_back(string(body.begin(), body.end()));
            return Response{ my_req_id, string(body.begin(), body.end()) };
        }

    Response HPChResponse(const vector<uint8_t>& packet)
    {
        // Извлекаем req_id 
        const size_t base = conf.header_length - 12;

        uint32_t req_id_ = read_u32_be(
            packet,
            base + 4 * (conf.big_bytes_config.route - 1)
        );

        // Извлекаем тело ответа
        std::vector<uint8_t> response(
            packet.begin() + conf.header_length,
            packet.end()
        );

        string response_;

        for (uint8_t byte : response)
            response_ += static_cast<char>(byte);

        exchanges.response.push_back(response_);

        return Response{req_id_, response_};
    }

        std::vector<uint8_t> new_packet(
            MmaFramerConfig& conf,
            uint8_t opcode,
            const std::string& route,
            const std::string& payload,
            const Options& options
        ) {
            new_req_id();

            if (route.size() > 255)
                throw std::runtime_error("Route is too large");

            if (options.size() > 255)
                throw std::runtime_error("Too many options");

            // Serialize options
            auto optionsByte = serialize_options(
                options,
                conf.options_key_first
            );

            std::vector<uint8_t> routeByte(
                route.begin(), route.end()
            );

            std::vector<uint8_t> payloadByte(
                payload.begin(), payload.end()
            );

            const uint32_t options_len = optionsByte.size();
            const uint32_t payload_len = payloadByte.size();

            const uint64_t body_len =
                routeByte.size() + options_len + payload_len;

            if (body_len > conf.max_message_length)
                throw std::runtime_error("Message exceeds maximum size");

            // Header
            std::vector<uint8_t> header_(conf.header_length, 0);

            header_.at(conf.opcode_pos - 1) = opcode;
            header_.at(conf.version_pos - 1) = MmaProtocol::VERSION;
            header_.at(conf.route_len_pos - 1) =
                static_cast<uint8_t>(route.size());

            header_.at(conf.options_count_pos - 1) =
                static_cast<uint8_t>(options.size());

            // Last 12 bytes contain three configurable uint32 fields.
            const size_t base = header_.size() - 12;

            write_u32_be(
                header_,
                base + 4 * (conf.big_bytes_config.options - 1),
                options_len
            );

            write_u32_be(
                header_,
                base + 4 * (conf.big_bytes_config.payload - 1),
                payload_len
            );

            write_u32_be(
                header_,
                base + 4 * (conf.big_bytes_config.route - 1),
                my_req_id
            );

            // Body sections
            std::vector<uint8_t> body_;

            for (uint8_t n = 1; n <= 3; ++n) {
                if (conf.body_orders.route == n) {
                    body_.insert(
                        body_.end(),
                        routeByte.begin(),
                        routeByte.end()
                    );
                }
                else if (conf.body_orders.options == n) {
                    body_.insert(
                        body_.end(),
                        optionsByte.begin(),
                        optionsByte.end()
                    );
                }
                else if (conf.body_orders.payload == n) {
                    body_.insert(
                        body_.end(),
                        payloadByte.begin(),
                        payloadByte.end()
                    );
                }
            }

            // Final packet
            std::vector<uint8_t> packet_;

            packet_.reserve(header_.size() + body_.size());

            packet_.insert(
                packet_.end(),
                header_.begin(),
                header_.end()
            );

            packet_.insert(
                packet_.end(),
                body_.begin(),
                body_.end()
            );

            std::cout << my_req_id << "] Sent packet (" << packet_.size()
                      << " bytes):\n";

            print_bytes(packet_);

            std::cout << std::dec << '\n';

            exchanges.request.push_back(vector_to_string<uint8_t>(packet_));

            return packet_;
        }
};
