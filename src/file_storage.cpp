#include "file_storage.h"

#include <algorithm>
#include <fstream>
#include <limits>
#include <system_error>

namespace vasyoogle::storage {

FileStorage::FileStorage(std::filesystem::path root_directory)
    : root_directory_(std::move(root_directory)) {
    std::error_code error;
    std::filesystem::create_directories(root_directory_, error);
    if (error) {
        throw std::filesystem::filesystem_error(
            "cannot create storage directory", root_directory_, error);
    }
}

bool FileStorage::Put(const std::string& name,
                      const std::vector<std::uint8_t>& content,
                      std::string* error) {
    if (!IsValidName(name)) {
        if (error != nullptr) {
            *error = "invalid file name";
        }
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    std::ofstream output(MakePath(name), std::ios::binary | std::ios::trunc);
    if (!output) {
        if (error != nullptr) {
            *error = "cannot open destination file";
        }
        return false;
    }
    if (!content.empty()) {
        output.write(reinterpret_cast<const char*>(content.data()),
                     static_cast<std::streamsize>(content.size()));
    }
    if (!output) {
        if (error != nullptr) {
            *error = "failed to write file";
        }
        return false;
    }
    return true;
}

bool FileStorage::Get(const std::string& name,
                      std::vector<std::uint8_t>* content,
                      std::string* error) {
    if (!IsValidName(name) || content == nullptr) {
        if (error != nullptr) {
            *error = "invalid file name or output pointer";
        }
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    const std::filesystem::path path = MakePath(name);
    std::error_code file_error;
    if (!std::filesystem::is_regular_file(path, file_error) || file_error) {
        if (error != nullptr) {
            *error = "file does not exist";
        }
        return false;
    }

    const std::uintmax_t size = std::filesystem::file_size(path, file_error);
    if (file_error || size > std::numeric_limits<std::uint32_t>::max()) {
        if (error != nullptr) {
            *error = "cannot read file size";
        }
        return false;
    }

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        if (error != nullptr) {
            *error = "cannot open source file";
        }
        return false;
    }
    content->resize(static_cast<std::size_t>(size));
    if (!content->empty()) {
        input.read(reinterpret_cast<char*>(content->data()),
                   static_cast<std::streamsize>(content->size()));
    }
    if (input.gcount() != static_cast<std::streamsize>(content->size())) {
        if (error != nullptr) {
            *error = "failed to read complete file";
        }
        return false;
    }
    return true;
}

bool FileStorage::Remove(const std::string& name, std::string* error) {
    if (!IsValidName(name)) {
        if (error != nullptr) {
            *error = "invalid file name";
        }
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    std::error_code file_error;
    const bool removed = std::filesystem::remove(MakePath(name), file_error);
    if (file_error || !removed) {
        if (error != nullptr) {
            *error = file_error ? file_error.message() : "file does not exist";
        }
        return false;
    }
    return true;
}

std::vector<FileInfo> FileStorage::List(std::string* error) {
    std::vector<FileInfo> result;
    std::lock_guard<std::mutex> lock(mutex_);
    std::error_code iterator_error;
    for (std::filesystem::directory_iterator iterator(root_directory_, iterator_error), end;
         !iterator_error && iterator != end; iterator.increment(iterator_error)) {
        std::error_code entry_error;
        if (!iterator->is_regular_file(entry_error) || entry_error) {
            continue;
        }
        const std::uintmax_t size = iterator->file_size(entry_error);
        if (entry_error) {
            continue;
        }
        result.push_back({iterator->path().filename().string(),
                          static_cast<std::uint64_t>(size)});
    }
    if (iterator_error && error != nullptr) {
        *error = iterator_error.message();
    }
    std::sort(result.begin(), result.end(),
              [](const FileInfo& left, const FileInfo& right) {
                  return left.name < right.name;
              });
    return result;
}

bool FileStorage::IsValidName(const std::string& name) {
    if (name.empty() || name.size() > 255 || name == "." || name == "..") {
        return false;
    }
    for (const unsigned char character : name) {
        if (character < 32U || character == 127U || character == '/' ||
            character == '\\') {
            return false;
        }
    }
    return std::filesystem::path(name).filename().string() == name;
}

std::filesystem::path FileStorage::MakePath(const std::string& name) const {
    return root_directory_ / name;
}

}  // namespace vasyoogle::storage
