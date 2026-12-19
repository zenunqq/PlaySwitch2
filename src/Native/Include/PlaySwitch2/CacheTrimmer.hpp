#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace playswitch2 {

struct TrimResult {
    std::size_t files_removed{0};
    std::uintmax_t bytes_removed{0};
    std::uintmax_t bytes_remaining{0};
};

inline constexpr std::uintmax_t kDefaultCacheBudget = 64ULL * 1024 * 1024;

TrimResult TrimCache(const std::filesystem::path& directory, std::uintmax_t budget_bytes,
                     const std::string& extension = ".bin");

}  // namespace playswitch2
