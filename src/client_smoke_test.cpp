#include <cstdio>
#include <cstddef>
#include <cstdlib>
#include <string>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Client executable prints usage when arguments are missing") {
    const int result = std::system("./vasyoogle-cli >/tmp/vasyoogle-client-test.txt 2>&1");
    CHECK(result != -1);
    FILE* output = std::fopen("/tmp/vasyoogle-client-test.txt", "r");
    REQUIRE(output != nullptr);
    char buffer[256]{};
    const std::size_t count = std::fread(buffer, 1, sizeof(buffer) - 1, output);
    std::fclose(output);
    CHECK(std::string(buffer, count).find("Usage: vasyoogle-cli") != std::string::npos);
}
