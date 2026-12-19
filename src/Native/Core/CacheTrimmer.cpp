#include "PlaySwitch2/CacheTrimmer.hpp"

#include <algorithm>
#include <system_error>
#include <vector>

#include "StringUtil.hpp"

namespace playswitch2 {
namespace {

namespace fs = std::filesystem;

struct Record {
    fs::path path;
    std::uintmax_t bytes;
    fs::file_time_type modified;
};

}  // namespace

TrimResult TrimCache(const fs::path& directory, std::uintmax_t budget_bytes, const std::string& extension) {
    TrimResult result;
    std::error_code error;
    if (!fs::is_directory(directory, error)) return result;

    const std::string wanted = text::ToLower(extension);
    std::vector<Record> records;
    std::uintmax_t total = 0;
    for (fs::directory_iterator it(directory, error), end; !error && it != end; it.increment(error)) {
        std::error_code entry_error;
        if (!it->is_regular_file(entry_error)) continue;
        if (text::ToLower(it->path().extension().string()) != wanted) continue;
        const std::uintmax_t bytes = it->file_size(entry_error);
        if (entry_error) continue;
        const fs::file_time_type modified = it->last_write_time(entry_error);
        if (entry_error) continue;
        records.push_back({it->path(), bytes, modified});
        total += bytes;
    }

    std::sort(records.begin(), records.end(), [](const Record& a, const Record& b) {
        if (a.modified != b.modified) return a.modified < b.modified;
        return a.path < b.path;
    });

    for (const Record& record : records) {
        if (total <= budget_bytes) break;
        std::error_code remove_error;
        if (fs::remove(record.path, remove_error) && !remove_error) {
            total -= record.bytes;
            result.bytes_removed += record.bytes;
            ++result.files_removed;
        }
    }
    result.bytes_remaining = total;
    return result;
}

}  // namespace playswitch2
