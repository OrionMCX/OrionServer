#include <iostream>
#include <stdexcept>
#include <functional>

#include "utils/config.hpp"
#include "utils/logger.hpp"

#include "server/router.hpp"
#include "server/server.hpp"

#include "handlers/infoHandler.hpp"
#include "handlers/healthzHandler.hpp"
#include "handlers/manifestHandler.hpp"
#include "handlers/downloadHandler.hpp"
#include "handlers/reloadHandler.hpp"

using boost::asio::ip::tcp;

namespace {
struct CommandLineOptions {
    std::string configPath = "config.yaml";
    uint32_t port = 0;
    bool showHelp = false;
};

void printUsage(const char* executable) {
    std::cout
        << "Usage: " << executable << " [options]\n\n"
        << "Options:\n"
        << "  -c, --config <path>  Path to configuration file\n"
        << "  -h, --help           Show this help message\n";
}

CommandLineOptions parseArguments(int argc, char* argv[]) {
    CommandLineOptions options;

    for (int index = 1; index < argc; index++) {
        const std::string argument = argv[index];

        if (argument == "-h" || argument == "--help") {
            options.showHelp = true;
        } else if (argument == "-c" || argument == "--config") {
            if (index + 1 >= argc) {
                throw std::invalid_argument("Missing configuration file path after " + argument);
            }

            options.configPath = argv[++index];
        } else if (argument == "-p" || argument == "--port") {
            if (index + 1 >= argc) {
                throw std::invalid_argument("Missing port number after " + argument);
            }

            try {
                size_t parsed = 0;
                const std::string portArgument = argv[++index];
                const unsigned long port = std::stoul(portArgument, &parsed);

                if (parsed != portArgument.size() || port < 1 || port > 65535) {
                    throw std::invalid_argument("Port must be between 1 and 65535");
                }

                options.port = static_cast<uint32_t>(port);
            } catch (const std::exception& ex) {
                throw std::invalid_argument(std::format("Invalid port number: {}", ex.what()));
            }
        } else {
            throw std::invalid_argument("Unknown argument: " + argument);
        }
    }

    return options;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const CommandLineOptions options = parseArguments(argc, argv);

        if (options.showHelp) {
            printUsage(argv[0]);
            return EXIT_SUCCESS;
        }

        Config& config = Config::getInstance();

        config.loadFromFile(options.configPath);
        config.validate();

        const uint32_t port = config.get<uint32_t>("server.port");

        if (!port) {
            throw std::runtime_error("Server port is not specified in configuration");
        }

        boost::asio::io_context io_context{};
        Server server(io_context, port);

        std::cout << "OrionServer is running on port " << port << std::endl;
        Logger::getInstance().info("OrionServer started successfully");

        io_context.run();

    } catch (const std::exception& ex) {
        std::cerr << "Failed to start OrionServer: " << ex.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
