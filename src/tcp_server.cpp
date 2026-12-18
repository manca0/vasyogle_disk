#include "tcp_server.h"

#include <arpa/inet.h>
#include <cerrno>
#include <csignal>
#include <cstring>
#include <iostream>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <functional>
#include <vector>

#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "protocol.h"

namespace vasyoogle::server {
namespace {

volatile std::sig_atomic_t g_running = 1;

void HandleSignal(int signal_number) {
    (void)signal_number;
    g_running = 0;
}

bool ReadFileName(const std::vector<std::uint8_t>& payload, std::string* name) {
    std::size_t offset = 0;
    std::uint16_t name_size = 0;
    if (!protocol::ReadUint16(payload, &offset, &name_size) ||
        payload.size() - offset != name_size) {
        return false;
    }
    name->assign(payload.begin() + static_cast<std::ptrdiff_t>(offset),
                 payload.end());
    return true;
}

void SendSuccess(int client_fd, const std::vector<std::uint8_t>& payload = {}) {
    std::string error;
    if (!protocol::SendFrame(client_fd,
                             {protocol::Command::kSuccess, payload}, &error)) {
        // The connection may have been closed by the client.
    }
}

void SendError(int client_fd, const std::string& message) {
    const std::vector<std::uint8_t> payload(message.begin(), message.end());
    std::string error;
    if (!protocol::SendFrame(client_fd,
                             {protocol::Command::kError, payload}, &error)) {
        // The connection may have been closed by the client.
    }
}

void HandleRequest(int client_fd, const protocol::Frame& request,
                   storage::FileStorage& storage, logging::Logger& logger) {
    std::string error;
    switch (request.command) {
        case protocol::Command::kUpload: {
            std::size_t offset = 0;
            std::uint16_t name_size = 0;
            std::uint64_t file_size = 0;
            if (!protocol::ReadUint16(request.payload, &offset, &name_size) ||
                request.payload.size() - offset < name_size) {
                SendError(client_fd, "invalid upload request");
                return;
            }
            const std::string name(
                request.payload.begin() + static_cast<std::ptrdiff_t>(offset),
                request.payload.begin() + static_cast<std::ptrdiff_t>(offset + name_size));
            offset += name_size;
            if (!protocol::ReadUint64(request.payload, &offset, &file_size) ||
                file_size != request.payload.size() - offset) {
                SendError(client_fd, "invalid upload size");
                return;
            }
            std::vector<std::uint8_t> content(
                request.payload.begin() + static_cast<std::ptrdiff_t>(offset),
                request.payload.end());
            if (!storage.Put(name, content, &error)) {
                logger.Warning("Upload rejected: " + name + ": " + error);
                SendError(client_fd, error);
                return;
            }
            logger.Info("File uploaded: " + name);
            SendSuccess(client_fd);
            return;
        }
        case protocol::Command::kDownload: {
            std::string name;
            std::vector<std::uint8_t> content;
            if (!ReadFileName(request.payload, &name) ||
                !storage.Get(name, &content, &error)) {
                SendError(client_fd, error.empty() ? "invalid download request" : error);
                return;
            }
            std::vector<std::uint8_t> response;
            protocol::AppendUint64(&response, content.size());
            response.insert(response.end(), content.begin(), content.end());
            logger.Info("File downloaded: " + name);
            SendSuccess(client_fd, response);
            return;
        }
        case protocol::Command::kList: {
            if (!request.payload.empty()) {
                SendError(client_fd, "list request must be empty");
                return;
            }
            const std::vector<storage::FileInfo> files = storage.List(&error);
            if (!error.empty()) {
                SendError(client_fd, error);
                return;
            }
            std::string listing;
            for (const storage::FileInfo& file : files) {
                listing += file.name + "\t" + std::to_string(file.size_bytes) + " bytes\n";
            }
            SendSuccess(client_fd,
                        std::vector<std::uint8_t>(listing.begin(), listing.end()));
            return;
        }
        case protocol::Command::kDelete: {
            std::string name;
            if (!ReadFileName(request.payload, &name) ||
                !storage.Remove(name, &error)) {
                SendError(client_fd, error.empty() ? "invalid delete request" : error);
                return;
            }
            logger.Info("File deleted: " + name);
            SendSuccess(client_fd);
            return;
        }
        case protocol::Command::kPing:
            if (!request.payload.empty()) {
                SendError(client_fd, "ping request must be empty");
                return;
            }
            SendSuccess(client_fd, {'P', 'O', 'N', 'G'});
            return;
        default:
            SendError(client_fd, "unknown command");
            return;
    }
}

struct ServerState {
    std::mutex clients_mutex;
    std::set<int> active_clients;
};

void HandleClient(int client_fd, storage::FileStorage& storage,
                  logging::Logger& logger, ServerState& state) {
    std::string error;
    while (true) {
        protocol::Frame request{};
        if (!protocol::ReceiveFrame(client_fd, &request, &error)) {
            break;
        }
        HandleRequest(client_fd, request, storage, logger);
    }
    ::close(client_fd);
    std::lock_guard<std::mutex> lock(state.clients_mutex);
    state.active_clients.erase(client_fd);
}

}  // namespace

TcpServer::TcpServer(storage::FileStorage& storage, logging::Logger& logger)
    : storage_(storage), logger_(logger) {}

int TcpServer::Run(std::uint16_t port) {
    g_running = 1;
    struct sigaction signal_action {};
    signal_action.sa_handler = HandleSignal;
    ::sigemptyset(&signal_action.sa_mask);
    signal_action.sa_flags = 0;
    ::sigaction(SIGINT, &signal_action, nullptr);
    ::sigaction(SIGTERM, &signal_action, nullptr);

    const int server_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        logger_.Error("Cannot create TCP socket: " + std::string(std::strerror(errno)));
        return 1;
    }

    int reuse_address = 1;
    ::setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse_address,
                 sizeof(reuse_address));

    sockaddr_in server_address{};
    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = htonl(INADDR_ANY);
    server_address.sin_port = htons(port);

    if (::bind(server_fd, reinterpret_cast<sockaddr*>(&server_address),
               sizeof(server_address)) < 0) {
        logger_.Error("Cannot bind TCP socket: " + std::string(std::strerror(errno)));
        ::close(server_fd);
        return 1;
    }
    if (::listen(server_fd, 16) < 0) {
        logger_.Error("Cannot listen on TCP socket: " + std::string(std::strerror(errno)));
        ::close(server_fd);
        return 1;
    }

    logger_.Info("Server started on port " + std::to_string(port));
    std::cout << "Vasyoogle Disk server is listening on port " << port
              << ". Press Ctrl+C to stop.\n";

    ServerState state;
    std::vector<std::thread> client_threads;
    while (g_running != 0) {
        sockaddr_in client_address{};
        socklen_t address_size = sizeof(client_address);
        const int client_fd = ::accept(
            server_fd, reinterpret_cast<sockaddr*>(&client_address), &address_size);
        if (client_fd < 0) {
            if (errno == EINTR) {
                continue;
            }
            if (g_running == 0) {
                break;
            }
            logger_.Warning("Could not accept client: " + std::string(std::strerror(errno)));
            continue;
        }

        char address_text[INET_ADDRSTRLEN]{};
        ::inet_ntop(AF_INET, &client_address.sin_addr, address_text,
                    sizeof(address_text));
        logger_.Info("Client connected: " + std::string(address_text));
        {
            std::lock_guard<std::mutex> lock(state.clients_mutex);
            state.active_clients.insert(client_fd);
        }
        client_threads.emplace_back(HandleClient, client_fd, std::ref(storage_),
                                    std::ref(logger_), std::ref(state));
    }

    ::close(server_fd);
    {
        std::lock_guard<std::mutex> lock(state.clients_mutex);
        for (const int client_fd : state.active_clients) {
            ::shutdown(client_fd, SHUT_RDWR);
        }
    }
    for (std::thread& client_thread : client_threads) {
        if (client_thread.joinable()) {
            client_thread.join();
        }
    }
    logger_.Info("Server stopped");
    return 0;
}

}  // namespace vasyoogle::server
