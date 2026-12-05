#include <cstdlib>
class MMAclient
{
    public:
        int s_count;
        int p_count;
        CLIParser& cli;
        MmaFramerConfig& conf;

        MMAclient(CLIParser& cli_, MmaFramerConfig& conf_)
            : cli(cli_), conf(conf_)
        {
            try 
            {
                s_count = std::stoi(cli.get("s-count","1"));
            } 
            catch (const std::invalid_argument& e) 
            {
                std::cerr << "не удалось считать s-count :" << e.what() << "\n";
                std::exit(1);
            }
            catch (const std::out_of_range& e) 
            {
                std::cerr << "s-count слишком большой :" << e.what() << "\n";
                std::exit(1);
            }

            try 
            {
                p_count = std::stoi(cli.get("p-count","1"));
            } 
            catch (const std::invalid_argument& e) 
            {
                std::cerr << "не удалось считать p-count :" << e.what() << "\n";
                std::exit(1);
            }
            catch (const std::out_of_range& e) 
            {
                std::cerr << "p-count слишком большой :" << e.what() << "\n";
                std::exit(1);
            }

        }

        int run_tls()
        {
            for (int n = 0; n != s_count; n++) {
            
                auto future = std::async(std::launch::async, [&conf, &cli, &p_count] 
                        {
                            TlsNetwork tls(

                                 cli.get("ip", "127.0.0.1"), 
                                 static_cast<uint16_t>(std::stoi(cli.get("port", "8080"))),
                                 conf,
                                 cli.get("host-name", "mma.local"),
                                 cli.get("cert", "/home/bichanus/tls-cert/fullchain.pem")

                                 );
                            
                            tls.complete_tls_handshake();

                            for (int n = 0; n != p_count; n++) 
                            {
                                std::vector<uint8_t> packet;
                                packet = tls.new_packet(conf,
                                        std::stoi(cli.get("opcode", "2")),
                                        cli.get("r", "POW"),
                                        cli.get("p", "21"),
                                        {{cli.get("o_key", "pow"),
                                        cli.get("o", "2")}});

                                tls.send_packet(packet);

                                std::cout 
                                    << "\n" 
                                    << tls.HPChResponse(tls.decrypt_response()) 
                                    << "\n\n\n";
                            }
                        });
            }
            return 0;
        }
};
