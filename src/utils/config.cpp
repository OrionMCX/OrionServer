#include "config.hpp"

#include "utils/logger.hpp"

#include <iostream>
#include <filesystem>
#include <boost/asio/ip/address.hpp>

constexpr uint32_t MAX_CHUNK_SIZE = 16 * 1024 * 1024; // 16MB

Config::Config() = default;

void Config::loadConfig(const std::string& filename) {
    try {
        configData = YAML::LoadFile(filename);
    } catch (const YAML::Exception& ex) {
        throw std::runtime_error(std::format("Failed to load configuration file '{}': {}", filename, ex.what()));
    }

    Logger::getInstance().info(std::format("Configuration file loaded: {}", filename));
}

Config& Config::getInstance() {
    static Config instance;
    return instance;
}

void Config::loadFromFile(const std::string& filename) {
    loadConfig(filename);
    configPath = filename;
}

void Config::reload() {
    Logger::getInstance().info("Reloading configuration...");
    loadConfig(configPath);
    validate();
}

void Config::validate() const {
    const std::string host = get<std::string>("server.host");
    try {
        boost::asio::ip::make_address(host);
    } catch (const boost::system::system_error& ex) {
        throw std::runtime_error(std::format("Invalid configuration parameter 'server.host': expected a valid IPv4 or IPv6 address. Details: {}", ex.what()));
    }

    const uint32_t port = get<uint32_t>("server.port");
    if (port == 0 || 65535 < port) {
        throw std::runtime_error("Invalid configuration parameter 'server.port': expected value between 1 and 65535");
    }

    get<bool>("synchronization.enabled");

    const std::string modsDirectory = get<std::string>("mods.directory");
    const std::filesystem::path modsPath(modsDirectory);
    std::error_code ec;

    if (!std::filesystem::exists(modsPath, ec)) {
        if (ec) {
            throw std::runtime_error(std::format("Failed to access 'mods.directory': {}", ec.message()));
        }

        throw std::runtime_error(std::format("Invalid configuration parameter 'mods.directory': directory does not exist: '{}'", modsDirectory));
    }

    if (!std::filesystem::is_directory(modsPath, ec)) {
        if (ec) {
            throw std::runtime_error(std::format("Failed to access 'mods.directory': {}", ec.message()));
        }

        throw std::runtime_error(std::format("Invalid configuration parameter 'mods.directory': expected a directory: '{}'", modsDirectory));
    }

    const uint32_t updateChunkSize = get<uint32_t>("update.chunk_size");
    if (updateChunkSize == 0 || updateChunkSize > MAX_CHUNK_SIZE) {
        throw std::runtime_error("Invalid configuration parameter 'update.chunk_size': expected value between 1 and 16777216 (16MB)");
    }
}

uint32_t Config::getChunkSize() const {
    return get<uint32_t>("update.chunk_size");
}

bool Config::isSynchronizationEnabled() const {
    if (has("synchronization.enabled")) {
        return get<bool>("synchronization.enabled");
    }

    return true;
}

bool Config::has(const std::string& key) const {
    const std::vector<std::string> keys = splitKey(key);
    YAML::Node current = configData;

    for (const std::string& _key : keys) {
        if (!current.IsMap() || !current[_key]) {
            return false;
        }

        current.reset(current[_key]);
    }

    return true;
}

const std::vector<std::string> Config::splitKey(const std::string& key) const {
    std::vector<std::string> keys;

    size_t start = 0;
    size_t end = key.find('.');

    while (end != std::string::npos) {
        keys.push_back(key.substr(start, end - start));
        start = end + 1;
        end = key.find('.', start);
    }

    keys.push_back(key.substr(start));

    return keys;
}