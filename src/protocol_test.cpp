#include <array>
#include <cstdint>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "protocol.h"

TEST_CASE("Frames are sent and received with the same payload") {
    int sockets[2] = {-1, -1};
    REQUIRE(::socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);

    const vasyoogle::protocol::Frame sent{
        vasyoogle::protocol::Command::kPing, {0x10, 0x20, 0x30}};
    std::string error;
    REQUIRE(vasyoogle::protocol::SendFrame(sockets[0], sent, &error));

    vasyoogle::protocol::Frame received{};
    REQUIRE(vasyoogle::protocol::ReceiveFrame(sockets[1], &received, &error));
    CHECK(received.command == sent.command);
    CHECK(received.payload == sent.payload);

    ::close(sockets[0]);
    ::close(sockets[1]);
}

TEST_CASE("Integer helpers use big-endian byte order") {
    std::vector<std::uint8_t> bytes;
    vasyoogle::protocol::AppendUint16(&bytes, 0x1234);
    vasyoogle::protocol::AppendUint64(&bytes, 0x0102030405060708ULL);

    const std::vector<std::uint8_t> expected{
        0x12, 0x34, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
    CHECK(bytes == expected);

    std::size_t offset = 0;
    std::uint16_t small_value = 0;
    std::uint64_t large_value = 0;
    REQUIRE(vasyoogle::protocol::ReadUint16(bytes, &offset, &small_value));
    REQUIRE(vasyoogle::protocol::ReadUint64(bytes, &offset, &large_value));
    CHECK(small_value == 0x1234);
    CHECK(large_value == 0x0102030405060708ULL);
    CHECK(offset == bytes.size());
}

TEST_CASE("Integer helpers reject incomplete input") {
    const std::vector<std::uint8_t> bytes{0x01, 0x02, 0x03};
    std::size_t offset = 0;
    std::uint64_t value = 0;
    CHECK_FALSE(vasyoogle::protocol::ReadUint64(bytes, &offset, &value));
}
