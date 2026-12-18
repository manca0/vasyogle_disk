#include "protocol.h"

#include <array>
#include <cerrno>
#include <cstring>
#include <sys/socket.h>

#include <arpa/inet.h>

namespace vasyoogle::protocol {
namespace {

bool SendAll(int socket_fd, const std::uint8_t* data, std::size_t size,
             std::string* error) {
    std::size_t sent = 0;
    while (sent < size) {
        const ssize_t result = ::send(socket_fd, data + sent, size - sent, MSG_NOSIGNAL);
        if (result < 0 && errno == EINTR) {
            continue;
        }
        if (result <= 0) {
            if (error != nullptr) {
                *error = result == 0 ? "socket closed while sending"
                                     : std::strerror(errno);
            }
            return false;
        }
        sent += static_cast<std::size_t>(result);
    }
    return true;
}

bool ReceiveAll(int socket_fd, std::uint8_t* data, std::size_t size,
                std::string* error) {
    std::size_t received = 0;
    while (received < size) {
        const ssize_t result = ::recv(socket_fd, data + received, size - received, 0);
        if (result < 0 && errno == EINTR) {
            continue;
        }
        if (result <= 0) {
            if (error != nullptr) {
                *error = result == 0 ? "peer closed the connection"
                                     : std::strerror(errno);
            }
            return false;
        }
        received += static_cast<std::size_t>(result);
    }
    return true;
}

}  // namespace

bool SendFrame(int socket_fd, const Frame& frame, std::string* error) {
    if (frame.payload.size() > kMaxPayloadBytes) {
        if (error != nullptr) {
            *error = "payload is larger than the protocol limit";
        }
        return false;
    }

    const std::uint8_t command = static_cast<std::uint8_t>(frame.command);
    const std::uint32_t payload_size =
        htonl(static_cast<std::uint32_t>(frame.payload.size()));
    std::array<std::uint8_t, 5> header{};
    header[0] = command;
    std::memcpy(header.data() + 1, &payload_size, sizeof(payload_size));

    if (!SendAll(socket_fd, header.data(), header.size(), error)) {
        return false;
    }
    return frame.payload.empty() ||
           SendAll(socket_fd, frame.payload.data(), frame.payload.size(), error);
}

bool ReceiveFrame(int socket_fd, Frame* frame, std::string* error) {
    if (frame == nullptr) {
        if (error != nullptr) {
            *error = "frame output pointer is null";
        }
        return false;
    }

    std::array<std::uint8_t, 5> header{};
    if (!ReceiveAll(socket_fd, header.data(), header.size(), error)) {
        return false;
    }

    std::uint32_t network_size = 0;
    std::memcpy(&network_size, header.data() + 1, sizeof(network_size));
    const std::uint32_t payload_size = ntohl(network_size);
    if (payload_size > kMaxPayloadBytes) {
        if (error != nullptr) {
            *error = "incoming payload is larger than the protocol limit";
        }
        return false;
    }

    frame->command = static_cast<Command>(header[0]);
    frame->payload.resize(payload_size);
    if (!frame->payload.empty() &&
        !ReceiveAll(socket_fd, frame->payload.data(), frame->payload.size(), error)) {
        return false;
    }
    return true;
}

void AppendUint16(std::vector<std::uint8_t>* data, std::uint16_t value) {
    data->push_back(static_cast<std::uint8_t>((value >> 8U) & 0xFFU));
    data->push_back(static_cast<std::uint8_t>(value & 0xFFU));
}

void AppendUint64(std::vector<std::uint8_t>* data, std::uint64_t value) {
    for (int shift = 56; shift >= 0; shift -= 8) {
        data->push_back(static_cast<std::uint8_t>((value >> shift) & 0xFFU));
    }
}

bool ReadUint16(const std::vector<std::uint8_t>& data, std::size_t* offset,
                std::uint16_t* value) {
    if (offset == nullptr || value == nullptr || *offset > data.size() ||
        data.size() - *offset < 2) {
        return false;
    }
    *value = static_cast<std::uint16_t>(data[*offset]) << 8U;
    *value |= static_cast<std::uint16_t>(data[*offset + 1]);
    *offset += 2;
    return true;
}

bool ReadUint64(const std::vector<std::uint8_t>& data, std::size_t* offset,
                std::uint64_t* value) {
    if (offset == nullptr || value == nullptr || *offset > data.size() ||
        data.size() - *offset < 8) {
        return false;
    }
    *value = 0;
    for (int index = 0; index < 8; ++index) {
        *value = (*value << 8U) | data[*offset + static_cast<std::size_t>(index)];
    }
    *offset += 8;
    return true;
}

}  // namespace vasyoogle::protocol
