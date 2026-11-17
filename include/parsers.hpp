
void conf_parser(MmaFramerConfig& conf, string file_path)
{
    std::ifstream file(file_path);
    if (!file.is_open()) {
        std::cerr << "Не удолось открыть файл\n";
        std::exit(EXIT_FAILURE); 
    }
    std::string line;
    std::unordered_map<string, 
        std::function<void(MmaFramerConfig&, uint32_t&)>> handler =
    {
        {"header_length", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.header_length = value;}},

        {"big_bytes_config.payload", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.big_bytes_config.payload = value;}},
        {"big_bytes_config.options", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.big_bytes_config.options = value;}},
        {"big_bytes_config.req_id", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.big_bytes_config.route = value;}},

        {"body_orders.payload", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.body_orders.payload = value;}},
        {"body_orders.options", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.body_orders.options = value;}},
        {"body_orders.route", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.body_orders.route = value;}},

        {"max_message_length", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.max_message_length = value;}},

        {"opcode_pos", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.opcode_pos = value;}},

        {"options_count_pos", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.options_count_pos = value;}},

        {"options_key_first", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.options_key_first = value;}},

        {"options_len_order", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.options_len_order = value;}},
        
        {"payload_len_order", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.payload_len_order = value;}},

        {"req_id_order", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.req_id_order = value;}},

        {"route_len_pos", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.route_len_pos = value;}},

        {"version_pos", [](MmaFramerConfig& conf, uint32_t& value)
            {conf.version_pos = value;}}
    };

    while (std::getline(file, line)) 
    {
        std::istringstream iss(line);
        string key;
        uint32_t value;
        iss >> key >> value;

        auto it = handler.find(key);
        it->second(conf, value);
        
    }

};
