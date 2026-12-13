#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <yaml-cpp/yaml.h>

class Config {
private:
    YAML::Node configData;
    std::string configPath = "config.yaml";

    Config();

    void loadConfig(const std::string& filename);
    const std::vector<std::string> splitKey(const std::string& key) const;

public:
    static Config& getInstance();

    void loadFromFile(const std::string& filename);
    void validate() const;
    void reload();

    uint32_t getChunkSize() const;
    bool isSynchronizationEnabled() const;

    bool has(const std::string& key) const;

    template<typename Type>
    Type get(const std::string& key) const {
        const auto keys = splitKey(key);
        YAML::Node current = configData;

        for (const std::string& _key : keys) {
            if (!current.IsMap() || !current[_key]) {
                return Type{};
            }

            current.reset(current[_key]);
        }
        return current.as<Type>();
    }
};