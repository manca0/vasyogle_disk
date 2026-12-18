#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
#include <unistd.h>

#include <catch2/catch_test_macros.hpp>

#include "file_storage.h"

namespace {

std::filesystem::path MakeTemporaryDirectory() {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() /
        ("vasyoogle-tests-" + std::to_string(::getpid()));
    std::filesystem::remove_all(path);
    return path;
}

}  // namespace

TEST_CASE("Storage supports upload, list, download and delete") {
    const std::filesystem::path root = MakeTemporaryDirectory();
    vasyoogle::storage::FileStorage storage(root);
    const std::vector<std::uint8_t> original{0x41, 0x00, 0x42, 0xFF};
    std::string error;

    REQUIRE(storage.Put("sample.bin", original, &error));
    const auto files = storage.List(&error);
    REQUIRE(files.size() == 1);
    CHECK(files[0].name == "sample.bin");
    CHECK(files[0].size_bytes == original.size());

    std::vector<std::uint8_t> downloaded;
    REQUIRE(storage.Get("sample.bin", &downloaded, &error));
    CHECK(downloaded == original);

    REQUIRE(storage.Remove("sample.bin", &error));
    CHECK(storage.List(&error).empty());
    std::filesystem::remove_all(root);
}

TEST_CASE("Storage rejects path traversal names") {
    const std::filesystem::path root = MakeTemporaryDirectory();
    vasyoogle::storage::FileStorage storage(root);
    std::string error;
    const std::vector<std::uint8_t> content{0x01};

    CHECK_FALSE(storage.Put("../outside.txt", content, &error));
    CHECK_FALSE(storage.Put("folder\\outside.txt", content, &error));
    CHECK_FALSE(storage.Put("", content, &error));
    CHECK_FALSE(vasyoogle::storage::FileStorage::IsValidName(".."));
    std::filesystem::remove_all(root);
}

TEST_CASE("Storage reports missing files") {
    const std::filesystem::path root = MakeTemporaryDirectory();
    vasyoogle::storage::FileStorage storage(root);
    std::string error;
    std::vector<std::uint8_t> content;

    CHECK_FALSE(storage.Get("missing.txt", &content, &error));
    CHECK_FALSE(storage.Remove("missing.txt", &error));
    std::filesystem::remove_all(root);
}
