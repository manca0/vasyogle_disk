#include <arpa/inet.h>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <netdb.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <sys/socket.h>
#include <unistd.h>

#include "protocol.h"

namespace {

using vasyoogle::protocol::Command;
using vasyoogle::protocol::Frame;

class Connection {
public:
    Connection(const std::string& host, const std::string& port) {
        addrinfo hints{};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;

        addrinfo* addresses = nullptr;
        const int lookup_result = ::getaddrinfo(host.c_str(), port.c_str(),
                                                &hints, &addresses);
        if (lookup_result != 0) {
            throw std::runtime_error("Host lookup failed: " +
                                     std::string(::gai_strerror(lookup_result)));
        }

        for (addrinfo* address = addresses; address != nullptr;
             address = address->ai_next) {
            socket_fd_ = ::socket(address->ai_family, address->ai_socktype,
                                  address->ai_protocol);
            if (socket_fd_ < 0) {
                continue;
            }
            if (::connect(socket_fd_, address->ai_addr, address->ai_addrlen) == 0) {
                break;
            }
            ::close(socket_fd_);
            socket_fd_ = -1;
        }
        ::freeaddrinfo(addresses);

        if (socket_fd_ < 0) {
            throw std::runtime_error("Could not connect to " + host + ":" + port);
        }
    }

    ~Connection() {
        if (socket_fd_ >= 0) {
            ::close(socket_fd_);
        }
    }

    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    Frame Request(Command command, const std::vector<std::uint8_t>& payload = {}) {
        std::string error;
        if (!vasyoogle::protocol::SendFrame(socket_fd_, {command, payload}, &error)) {
            throw std::runtime_error("Network send failed: " + error);
        }
        Frame response{};
        if (!vasyoogle::protocol::ReceiveFrame(socket_fd_, &response, &error)) {
            throw std::runtime_error("Network receive failed: " + error);
        }
        if (response.command == Command::kError) {
            throw std::runtime_error(std::string(response.payload.begin(),
                                                 response.payload.end()));
        }
        if (response.command != Command::kSuccess) {
            throw std::runtime_error("Unexpected server response");
        }
        return response;
    }

private:
    int socket_fd_ = -1;
};

std::vector<std::uint8_t> MakeNamePayload(const std::string& name) {
    if (name.empty() || name.size() > 255) {
        throw std::runtime_error("Remote file name must contain 1 to 255 bytes");
    }
    std::vector<std::uint8_t> payload;
    vasyoogle::protocol::AppendUint16(
        &payload, static_cast<std::uint16_t>(name.size()));
    payload.insert(payload.end(), name.begin(), name.end());
    return payload;
}

std::vector<std::uint8_t> ReadLocalFile(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Cannot open local file: " + path);
    }
    input.seekg(0, std::ios::end);
    const std::streamoff file_size = input.tellg();
    if (file_size < 0 ||
        static_cast<std::uint64_t>(file_size) >
            vasyoogle::protocol::kMaxPayloadBytes - 10U) {
        throw std::runtime_error("Local file is too large for this MVP (64 MiB limit)");
    }
    input.seekg(0, std::ios::beg);
    std::vector<std::uint8_t> content(static_cast<std::size_t>(file_size));
    if (!content.empty()) {
        input.read(reinterpret_cast<char*>(content.data()), file_size);
    }
    if (input.gcount() != static_cast<std::streamsize>(content.size())) {
        throw std::runtime_error("Failed to read complete local file: " + path);
    }
    return content;
}

void WriteLocalFile(const std::string& path,
                    const std::vector<std::uint8_t>& content) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::runtime_error("Cannot create local file: " + path);
    }
    if (!content.empty()) {
        output.write(reinterpret_cast<const char*>(content.data()),
                     static_cast<std::streamsize>(content.size()));
    }
    if (!output) {
        throw std::runtime_error("Failed to write local file: " + path);
    }
}

void PrintHelp() {
    std::cout << "Commands:\n"
              << "  help                         Show this help\n"
              << "  ls                           List remote files\n"
              << "  put <local> [remote]          Upload a file\n"
              << "  get <remote> [local]          Download a file\n"
              << "  rm <remote>                  Delete a remote file\n"
              << "  ping                         Check server connection\n"
              << "  exit                         Close the client\n"
              << "Use double quotes around paths or names that contain spaces.\n";
}

void RunCommand(Connection& connection, const std::string& line, bool* should_exit) {
    std::istringstream input(line);
    std::string command;
    input >> command;
    if (command.empty()) {
        return;
    }
    if (command == "help") {
        PrintHelp();
        return;
    }
    if (command == "exit" || command == "quit") {
        *should_exit = true;
        return;
    }
    if (command == "ls") {
        const Frame response = connection.Request(Command::kList);
        const std::string listing(response.payload.begin(), response.payload.end());
        std::cout << (listing.empty() ? "No files on the server.\n" : listing);
        return;
    }
    if (command == "ping") {
        const Frame response = connection.Request(Command::kPing);
        std::cout << std::string(response.payload.begin(), response.payload.end()) << '\n';
        return;
    }
    if (command == "put") {
        std::string local_path;
        std::string remote_name;
        if (!(input >> std::quoted(local_path))) {
            throw std::runtime_error("Usage: put <local_path> [remote_name]");
        }
        if (!(input >> std::quoted(remote_name))) {
            remote_name = std::filesystem::path(local_path).filename().string();
        }
        std::vector<std::uint8_t> content = ReadLocalFile(local_path);
        std::vector<std::uint8_t> payload = MakeNamePayload(remote_name);
        vasyoogle::protocol::AppendUint64(&payload, content.size());
        payload.insert(payload.end(), content.begin(), content.end());
        if (payload.size() > vasyoogle::protocol::kMaxPayloadBytes) {
            throw std::runtime_error("Upload request exceeds the 64 MiB limit");
        }
        connection.Request(Command::kUpload, payload);
        std::cout << "Uploaded " << remote_name << " (" << content.size()
                  << " bytes).\n";
        return;
    }
    if (command == "get") {
        std::string remote_name;
        std::string local_path;
        if (!(input >> std::quoted(remote_name))) {
            throw std::runtime_error("Usage: get <remote_name> [local_path]");
        }
        if (!(input >> std::quoted(local_path))) {
            local_path = remote_name;
        }
        const Frame response = connection.Request(
            Command::kDownload, MakeNamePayload(remote_name));
        std::size_t offset = 0;
        std::uint64_t file_size = 0;
        if (!vasyoogle::protocol::ReadUint64(response.payload, &offset, &file_size) ||
            file_size != response.payload.size() - offset) {
            throw std::runtime_error("Server returned an invalid file payload");
        }
        std::vector<std::uint8_t> content(
            response.payload.begin() + static_cast<std::ptrdiff_t>(offset),
            response.payload.end());
        WriteLocalFile(local_path, content);
        std::cout << "Downloaded " << remote_name << " to " << local_path << ".\n";
        return;
    }
    if (command == "rm") {
        std::string remote_name;
        if (!(input >> std::quoted(remote_name))) {
            throw std::runtime_error("Usage: rm <remote_name>");
        }
        connection.Request(Command::kDelete, MakeNamePayload(remote_name));
        std::cout << "Deleted " << remote_name << ".\n";
        return;
    }

    throw std::runtime_error("Unknown command. Type 'help' to see available commands.");
}

}  // namespace

int RunClient(const std::string& host, const std::string& port) {
    try {
        Connection connection(host, port);
        std::cout << "Connected to Vasyoogle Disk at " << host << ':' << port
                  << ". Type 'help' for commands.\n";
        bool should_exit = false;
        std::string line;
        while (!should_exit) {
            std::cout << "vasyoogle> " << std::flush;
            if (!std::getline(std::cin, line)) {
                break;
            }
            try {
                RunCommand(connection, line, &should_exit);
            } catch (const std::exception& exception) {
                std::cerr << "Error: " << exception.what() << '\n';
            }
        }
        return 0;
    } catch (const std::exception& exception) {
        std::cerr << "Client error: " << exception.what() << '\n';
        return 1;
    }
}
