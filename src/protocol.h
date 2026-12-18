#ifndef PROTOCOL_H_
#define PROTOCOL_H_

#include <cstdint>
#include <string>
#include <vector>

namespace vasyoogle::protocol {

enum class Command : std::uint8_t {
    kUpload = 1,
    kDownload = 2,
    kList = 3,
    kDelete = 4,
    kPing = 5,
    kSuccess = 128,
    kError = 129,
};

struct Frame {
    Command command;
    std::vector<std::uint8_t> payload;
};

constexpr std::uint32_t kMaxPayloadBytes = 64U * 1024U * 1024U;

// A frame consists of a one-byte command, a four-byte big-endian size and a payload.
bool SendFrame(int socket_fd, const Frame& frame, std::string* error);
bool ReceiveFrame(int socket_fd, Frame* frame, std::string* error);

void AppendUint16(std::vector<std::uint8_t>* data, std::uint16_t value);
void AppendUint64(std::vector<std::uint8_t>* data, std::uint64_t value);
bool ReadUint16(const std::vector<std::uint8_t>& data, std::size_t* offset,
                std::uint16_t* value);
bool ReadUint64(const std::vector<std::uint8_t>& data, std::size_t* offset,
                std::uint64_t* value);

}  // namespace vasyoogle::protocol

#endif  // PROTOCOL_H_
