class CLIParser {
private:
    std::unordered_map<std::string, std::string> options;
    std::unordered_map<std::string, bool> flags;

public:
    CLIParser(int argc, char* argv[]) {
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];

            // Параметр --ключ значение
            if (arg.starts_with("--")) {
                std::string key = arg.substr(2);

                if (i + 1 < argc &&
                    !std::string(argv[i + 1]).starts_with("-")) {
                    options[key] = argv[++i];
                } else {
                    options[key] = "";
                }
            }
            // Флаг -флаг
            else if (arg.starts_with("-")) {
                std::string flag = arg.substr(1);
                flags[flag] = true;
            }
        }
    }

    std::string get(const std::string& key,
                    const std::string& defaultValue = "") const {
        auto it = options.find(key);
        return it != options.end() ? it->second : defaultValue;
    }

    bool hasFlag(const std::string& flag) const {
        auto it = flags.find(flag);
        return it != flags.end() && it->second;
    }

    bool hasOption(const std::string& key) const {
        return options.find(key) != options.end();
    }
};
