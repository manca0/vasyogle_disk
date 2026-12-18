#ifndef FILE_STORAGE_H_
#define FILE_STORAGE_H_

#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

namespace vasyoogle::storage {

struct FileInfo {
    std::string name;
    std::uint64_t size_bytes;
};

class FileStorage {
public:
    explicit FileStorage(std::filesystem::path root_directory);

    bool Put(const std::string& name, const std::vector<std::uint8_t>& content,
             std::string* error);
    bool Get(const std::string& name, std::vector<std::uint8_t>* content,
             std::string* error);
    bool Remove(const std::string& name, std::string* error);
    std::vector<FileInfo> List(std::string* error);

    static bool IsValidName(const std::string& name);

private:
    std::filesystem::path MakePath(const std::string& name) const;

    std::filesystem::path root_directory_;
    std::mutex mutex_;
};

}  // namespace vasyoogle::storage

#endif  // FILE_STORAGE_H_
