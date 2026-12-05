#include <cstdlib>
#include <future>
#include <vector>

class MMAclient
{
public:
    int s_count = 1;
    int p_count = 1;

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
        std::vector<std::future<void>> futures;

        for (int n = 0; n != s_count; n++)
        {
            futures.emplace_back(
                std::async(std::launch::async, [this]
                {
                    TlsNetwork tls(
                        cli.get("ip", "127.0.0.1"),
                        static_cast<uint16_t>(
                            std::stoi(cli.get("port", "8080"))
                        ),
                        conf,
                        cli.get("host-name", "mma.local"),
                        cli.get("cert", "/home/bichanus/tls-cert/fullchain.pem")
                    );

                    tls.complete_tls_handshake();

                    for (int n = 0; n != p_count; n++)
                    {
                        std::vector<uint8_t> packet;

                        packet = tls.new_packet(
                            conf,
                            std::stoi(cli.get("opcode", "2")),
                            cli.get("r", "POW"),
                            cli.get("p", "21"),
                            {{cli.get("o_key", "pow"),
                              cli.get("o", "2")}}
                        );

                        tls.send_packet(packet);

                        auto response = tls.HPChResponse(tls.decrypt_response());
                        // std::cout
                        //     << "\n id: "
                        //     << response.req_id
                        //     << "\n"
                        //     << response.payload
                        //     << "\n\n\n";
                    }
                })
            );
        }

        for (auto& future : futures)
            future.get();

        return 0;
    }
    int run()
    {
        std::vector<std::future<void>> futures;

        for (int n = 0; n != s_count; n++)
        {
            futures.emplace_back(
                std::async(std::launch::async, [this]
                {
                    Network net(
                        cli.get("ip", "127.0.0.1"),
                        static_cast<uint16_t>(
                            std::stoi(cli.get("port", "8080"))
                        ),
                        conf
                    );

                    for (int n = 0; n != p_count; n++)
                    {
                        std::vector<uint8_t> packet;

                        packet = net.new_packet(
                            conf,
                            std::stoi(cli.get("opcode", "2")),
                            cli.get("r", "POW"),
                            cli.get("p", "21"),
                            {{cli.get("o_key", "pow"),
                              cli.get("o", "2")}}
                        );

                        net.send_packet(packet);

                        auto response = net.get_response();
                        /*
                        std::cout
                            << "\n id: "
                            << response.req_id
                            << "\n"
                            << response.payload
                            << "\n\n\n";
                        */
                    }
                })
            );
        }

        for (auto& future : futures)
            future.get();

        return 0;
    }
};
