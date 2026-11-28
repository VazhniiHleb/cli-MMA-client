#include <algorithm>
#include <array>
#include <asio.hpp>
#include <asio/buffer.hpp>
#include <asio/impl/read.hpp>
#include <asio/io_context.hpp>
#include <asio/ip/tcp.hpp>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

using std::string;
using std::vector; 

#include "include/tools.hpp"
#include "include/conf.hpp"
#include "include/parsers.hpp"
#include "include/network.hpp"
#include "include/tls.hpp"
#include "include/cli.hpp"

#include <botan/auto_rng.h>
#include <botan/certstor.h>
#include <botan/certstor_system.h>
#include <botan/tls.h>
#include <botan/hex.h>



std::vector<uint8_t> test_packet()
{
    const string route = "POW";
    const string payload = "6";

    std::vector<uint8_t> packet(29, 0);

    // Header
    packet[0] = 2;  // Opcode
    packet[3] = 1;  // Version
    packet[5] = route.size();
    packet[6] = 0;  // Options count

    // Header lengths
    write_u32_be(packet, 17, 0);              // Options length
    write_u32_be(packet, 21, payload.size()); // Payload length
    write_u32_be(packet, 25, 1);              // Request ID

    // Body: Payload -> Options -> Route
    packet.insert(packet.end(), payload.begin(), payload.end());
    packet.insert(packet.end(), route.begin(), route.end());

    // Print packet
    std::cout << "POW test packet (" << packet.size() << " bytes):\n";

    print_bytes(packet);

    std::cout << std::dec << '\n';

    return packet;
}


/*
std::vector<uint8_t> new_packet(
        MmaFramerConfig& conf, uint8_t opcode, uint32_t req_id, 
        string route, string payload, string options)
{

    std::vector<uint8_t> packet_;
    
    uint8_t route_len = route.size();
    uint32_t options_len = options.size();
    uint32_t payload_len = payload.size();

    uint32_t body_len = route_len + options_len + payload_len;
    uint32_t frame_len = conf.header_length + body_len;

    std::vector<uint8_t> header_(conf.header_length);
    header_.at(conf.opcode_pos - 1) = opcode;
    header_.at(conf.version_pos - 1) = MmaProtocol::VERSION;
    header_.at(conf.route_len_pos - 1) = route_len;
    header_.at(conf.options_count_pos - 1) = 0;

// Options length
    write_u32_be(header_, header_.size() - 12 + 4 * (conf.big_bytes_config.options - 1), options_len);

// Payload length
    write_u32_be(header_, header_.size() - 12 + 4 * (conf.big_bytes_config.payload - 1), payload_len);

// Request ID
    write_u32_be(header_, header_.size() - 12 + 4 * (conf.big_bytes_config.route - 1), req_id);// route на самом деле это req_id
    
    std::vector<uint8_t> routeByte(route.begin(), route.end());
    std::vector<uint8_t> optionsByte(options.begin(), options.end());
    std::vector<uint8_t> payloadByte(payload.begin(), payload.end());
    std::vector<uint8_t> body_;

    for (int n = 1; n != 4; n++) {
        std::cout << n;
        if (conf.body_orders.payload == n) 
            body_.insert(body_.end(), payloadByte.begin(), payloadByte.end());
        else if (conf.body_orders.options == n)
            body_.insert(body_.end(), optionsByte.begin(), optionsByte.end());
        else if (conf.body_orders.route == n)
            body_.insert(body_.end(), routeByte.begin(), routeByte.end());
    }
    packet_.insert(packet_.end(), header_.begin(), header_.end());
    packet_.insert(packet_.end(), body_.begin(), body_.end());
    
    // Print packet
    std::cout << "отправлен пакет (" << packet_.size() << " bytes):\n";

    print_bytes(packet_);

    std::cout << std::dec << '\n';

    return packet_;
}
*/

int main(int argc, char* argv[]) {

    CLIParser cli(argc, argv);
    
    std::cout << "\n\n";

    MmaFramerConfig conf;

    conf_parser(conf, cli.get("conf-patch", "framer.cfg"));

    TlsNetwork tls(

         cli.get("ip", "127.0.0.1"), 
         static_cast<uint16_t>(std::stoi(cli.get("port", "8080"))),
         conf,
         cli.get("host-name", "mma.local"),
         cli.get("cert", "/home/bichanus/tls-cert/fullchain.pem")

         );
    
    tls.complete_tls_handshake();

    std::vector<uint8_t> packet;
    packet = new_packet(conf,
            std::stoi(cli.get("opcode", "2")),
            1,
            cli.get("r", "POW"),
            cli.get("p", "21"),
            {{cli.get("o_key", "pow"),
            cli.get("o", "2")}});

    tls.send_packet(packet);
    
    std::cout << "\n" << tls.HPChResponse(tls.decrypt_response());

    return 0;
}
