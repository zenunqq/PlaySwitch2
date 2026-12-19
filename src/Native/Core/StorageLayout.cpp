#include "PlaySwitch2/StorageLayout.hpp"

#include <stdexcept>
#include <system_error>
#include <utility>

namespace playswitch2 {

bool IsValidDataRoot(std::string_view path) {
    if (path.empty() || path.size() > 240 || path.front() != '/') return false;
    if (path.size() > 1 && path.back() == '/') return false;
    for (const unsigned char c : path) {
        if (c < 32 || c == 127 || c == '\\') return false;
    }
    std::size_t start = 1;
    while (start < path.size()) {
        const std::size_t end = path.find('/', start);
        const std::string_view part =
            path.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        if (part.empty() || part == "." || part == "..") return false;
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    return true;
}

StorageLayout::StorageLayout(std::filesystem::path data_root) : root_(std::move(data_root)) {
    if (!IsValidDataRoot(root_.generic_string())) {
        throw std::invalid_argument("invalid data root: " + root_.string());
    }
}

void StorageLayout::EnsureCreated() const {
    for (const auto& directory : {ConfigDirectory(), CoreConfigDirectory(), LogsDirectory(), CoversDirectory(),
                                  UserDirectory(), BackupDirectory()}) {
        std::error_code error;
        std::filesystem::create_directories(directory, error);
        if (error) {
            throw std::runtime_error("cannot create " + directory.string() + ": " + error.message());
        }
    }
}

}  // namespace playswitch2
