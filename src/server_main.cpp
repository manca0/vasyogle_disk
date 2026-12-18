#include <cstdint>
#include <exception>
#include <iostream>
#include <string>

#include "logger.h"
#include "tcp_server.h"
#include "file_storage.h"

int main(int argc, char* argv[]) {
    std::uint16_t port = 9000;
    std::string storage_directory = "data";

    try {
        if (argc >= 2) {
            const int parsed_port = std::stoi(argv[1]);
            if (parsed_port < 1 || parsed_port > 65535) {
                std::cerr << "Port must be between 1 and 65535.\n";
                return 1;
            }
            port = static_cast<std::uint16_t>(parsed_port);
        }
        if (argc >= 3) {
            storage_directory = argv[2];
        }
        if (argc > 3) {
            std::cerr << "Usage: vasyoogle-server [port] [storage_directory]\n";
            return 1;
        }

        vasyoogle::logging::Logger logger;
        vasyoogle::storage::FileStorage storage(storage_directory);
        vasyoogle::server::TcpServer server(storage, logger);
        return server.Run(port);
    } catch (const std::exception& exception) {
        std::cerr << "Server error: " << exception.what() << '\n';
        return 1;
    }
}
