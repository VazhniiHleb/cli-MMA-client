
#include <cstdint>
class Network 
{
    private:
        asio::io_context io;
        MmaFramerConfig conf;
    protected:
        asio::ip::tcp::socket socket;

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

        string get_response()
        {
            std::vector<uint8_t> header(conf.header_length);

            asio::read(socket, asio::buffer(header));

            uint32_t payload_len = read_u32_be(header,  header.size() - 12 + 4 * (conf.big_bytes_config.payload - 1));

            std::vector<uint8_t> response(payload_len);

            asio::read(socket, asio::buffer(response));

            string response_;
            for (uint8_t byte : response) {
                response_ += static_cast<char>(byte);
            }

            return response_;
        }

        string HPChResponse(vector<uint8_t> packet)
        {
            std::vector<uint8_t> response(packet.begin() + conf.header_length, 
                    packet.end());

            string response_;
            for (uint8_t byte : response) {
                response_ += static_cast<char>(byte);
            }

            return response_;
        }

};
