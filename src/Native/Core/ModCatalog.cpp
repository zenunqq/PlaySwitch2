#include "PlaySwitch2/ModCatalog.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <system_error>
#include <utility>

namespace playswitch2 {
namespace {

namespace fs = std::filesystem;

std::string ToLower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

std::string ToUpper(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return value;
}

std::string Trim(const std::string& value) {
    std::size_t begin = 0;
    std::size_t end = value.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(value[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1]))) --end;
    return value.substr(begin, end - begin);
}

fs::path FindChildCaseInsensitive(const fs::path& parent, const std::string& wanted_lower) {
    std::error_code error;
    for (fs::directory_iterator it(parent, error), end; !error && it != end; it.increment(error)) {
        if (ToLower(it->path().filename().string()) == wanted_lower) return it->path();
    }
    return {};
}

std::vector<fs::path> RegularFilesIn(const fs::path& directory, const std::vector<std::string>& extensions) {
    std::vector<fs::path> files;
    std::error_code error;
    if (directory.empty() || !fs::is_directory(directory, error)) return files;
    for (fs::recursive_directory_iterator it(directory, fs::directory_options::skip_permission_denied, error), end;
         !error && it != end; it.increment(error)) {
        std::error_code entry_error;
        if (!it->is_regular_file(entry_error)) continue;
        const std::string extension = ToLower(it->path().extension().string());
        if (std::find(extensions.begin(), extensions.end(), extension) != extensions.end()) {
            files.push_back(it->path());
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

bool IsStandaloneCheatName(const std::string& name_lower) {
    return name_lower.rfind("cheat_", 0) == 0 && name_lower.size() > 10 &&
           name_lower.compare(name_lower.size() - 4, 4, ".txt") == 0;
}

}  // namespace

std::vector<Cheat> ParseCheatFile(const fs::path& file) {
    std::vector<Cheat> cheats;
    std::ifstream stream(file);
    if (!stream) return cheats;

    std::string line;
    while (std::getline(stream, line)) {
        const std::string trimmed = Trim(line);
        if (trimmed.empty()) continue;
        if (trimmed.front() == '[' && trimmed.back() == ']' && trimmed.size() > 2) {
            cheats.push_back(Cheat{trimmed.substr(1, trimmed.size() - 2), {}});
        } else if (!cheats.empty()) {
            cheats.back().code_lines.push_back(trimmed);
        }
    }
    return cheats;
}

ModCatalog::ModCatalog(fs::path game_files_root) : mods_root_(std::move(game_files_root) / "mods") {}

fs::path ModCatalog::ModsDirectoryFor(const std::string& title_id) const {
    return mods_root_ / ToUpper(title_id);
}

std::vector<ModPackage> ModCatalog::ModsFor(const std::string& title_id) const {
    std::vector<ModPackage> packages;
    const std::string normalized = ToUpper(title_id);
    const fs::path title_directory = FindChildCaseInsensitive(mods_root_, ToLower(normalized));
    std::error_code error;
    if (title_directory.empty() || !fs::is_directory(title_directory, error)) return packages;

    for (fs::directory_iterator it(title_directory, error), end; !error && it != end; it.increment(error)) {
        std::error_code entry_error;
        const std::string file_name = it->path().filename().string();

        if (it->is_directory(entry_error)) {
            ModPackage package;
            package.title_id = normalized;
            package.name = file_name;
            package.directory = it->path();

            const fs::path exefs = FindChildCaseInsensitive(it->path(), "exefs");
            const fs::path romfs = FindChildCaseInsensitive(it->path(), "romfs");
            const fs::path cheats = FindChildCaseInsensitive(it->path(), "cheats");

            package.patch_files = RegularFilesIn(exefs, {".pchtxt", ".ips"});
            package.cheat_files = RegularFilesIn(cheats, {".txt"});
            package.has_exefs = !package.patch_files.empty();
            package.has_romfs = !romfs.empty() && fs::is_directory(romfs, entry_error);
            package.has_cheats = !package.cheat_files.empty();

            if (package.has_exefs || package.has_romfs || package.has_cheats) {
                packages.push_back(std::move(package));
            }
        } else if (it->is_regular_file(entry_error) && IsStandaloneCheatName(ToLower(file_name))) {
            ModPackage package;
            package.title_id = normalized;
            package.name = fs::path(file_name).stem().string();
            package.directory = title_directory;
            package.cheat_files.push_back(it->path());
            package.has_cheats = true;
            packages.push_back(std::move(package));
        }
    }

    std::sort(packages.begin(), packages.end(), [](const ModPackage& a, const ModPackage& b) {
        return ToLower(a.name) < ToLower(b.name);
    });
    return packages;
}

}  // namespace playswitch2
