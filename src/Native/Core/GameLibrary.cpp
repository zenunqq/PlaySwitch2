#include "PlaySwitch2/GameLibrary.hpp"

#include "StringUtil.hpp"

#include <algorithm>
#include <cctype>
#include <system_error>
#include <utility>

namespace playswitch2 {
namespace {

using text::ToLower;
using text::ToUpper;
using text::Trim;

namespace fs = std::filesystem;

bool IsHex(char c) { return std::isxdigit(static_cast<unsigned char>(c)) != 0; }

bool IsAlnum(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }

std::optional<GameFormat> FormatFromPath(const fs::path& path) {
    const std::string extension = ToLower(path.extension().string());
    if (extension == ".nsp") return GameFormat::Nsp;
    if (extension == ".xci") return GameFormat::Xci;
    return std::nullopt;
}

std::uint64_t ParseHex64(const std::string& id) {
    std::uint64_t value = 0;
    for (char c : id) {
        value <<= 4;
        if (c >= '0' && c <= '9') value |= static_cast<std::uint64_t>(c - '0');
        else value |= static_cast<std::uint64_t>(std::tolower(static_cast<unsigned char>(c)) - 'a' + 10);
    }
    return value;
}

enum class Companion { None, Update, Dlc };

Companion Classify(std::uint64_t game_id, std::uint64_t other_id) {
    if ((game_id & 0xFFFULL) == 0 && other_id == (game_id | 0x800ULL)) return Companion::Update;
    if ((other_id >> 12) == (game_id >> 12) + 1 && (game_id & 0xFFFULL) == 0) return Companion::Dlc;
    return Companion::None;
}

bool CaseInsensitiveLess(const std::string& a, const std::string& b) {
    return ToLower(a) < ToLower(b);
}

std::size_t CountFilesWithExtension(const fs::path& directory, const std::string& extension,
                                    bool recursive) {
    std::error_code error;
    if (!fs::is_directory(directory, error)) return 0;
    std::size_t count = 0;
    auto consider = [&](const fs::directory_entry& entry) {
        std::error_code entry_error;
        if (entry.is_regular_file(entry_error) &&
            ToLower(entry.path().extension().string()) == extension) {
            ++count;
        }
    };
    if (recursive) {
        for (fs::recursive_directory_iterator it(directory, fs::directory_options::skip_permission_denied, error), end;
             !error && it != end; it.increment(error)) {
            consider(*it);
        }
    } else {
        for (fs::directory_iterator it(directory, fs::directory_options::skip_permission_denied, error), end;
             !error && it != end; it.increment(error)) {
            consider(*it);
        }
    }
    return count;
}

}  // namespace

std::optional<std::string> ExtractTitleId(const std::string& file_name) {
    constexpr std::size_t kIdLength = 16;
    if (file_name.size() < kIdLength) return std::nullopt;
    for (std::size_t start = 0; start + kIdLength <= file_name.size(); ++start) {
        if (start > 0 && IsAlnum(file_name[start - 1])) continue;
        bool all_hex = true;
        for (std::size_t offset = 0; offset < kIdLength; ++offset) {
            if (!IsHex(file_name[start + offset])) {
                all_hex = false;
                break;
            }
        }
        if (!all_hex) continue;
        const std::size_t after = start + kIdLength;
        if (after < file_name.size() && IsAlnum(file_name[after])) continue;
        return ToUpper(file_name.substr(start, kIdLength));
    }
    return std::nullopt;
}

std::string DeriveDisplayName(const std::string& file_name) {
    std::string stem = fs::path(file_name).stem().string();
    std::string cleaned;
    int depth = 0;
    for (char c : stem) {
        if (c == '[' || c == '(') {
            ++depth;
            continue;
        }
        if (c == ']' || c == ')') {
            if (depth > 0) --depth;
            continue;
        }
        if (depth == 0) cleaned.push_back(c == '_' ? ' ' : c);
    }
    std::string collapsed;
    bool previous_space = false;
    for (char c : cleaned) {
        const bool is_space = std::isspace(static_cast<unsigned char>(c)) != 0;
        if (is_space && previous_space) continue;
        collapsed.push_back(is_space ? ' ' : c);
        previous_space = is_space;
    }
    collapsed = Trim(collapsed);
    return collapsed.empty() ? stem : collapsed;
}

std::string BaseTitleId(const std::string& title_id) {
    if (title_id.size() != 16) return title_id;
    return ToUpper(title_id.substr(0, 13)) + "000";
}

GameLibrary::GameLibrary(fs::path game_files_root) : root_(std::move(game_files_root)) {}

void GameLibrary::Rescan() {
    games_.clear();
    ScanRoms();
    AttachInstalledCompanions();
    AttachUpdates();
    SortCompanions();
}

const GameEntry* GameLibrary::FindByTitleId(const std::string& title_id) const {
    const std::string wanted = ToUpper(title_id);
    for (const GameEntry& game : games_) {
        if (game.title_id == wanted) return &game;
    }
    return nullptr;
}

GameLibrary::Setup GameLibrary::InspectSetup() const {
    Setup setup;
    setup.key_files = CountFilesWithExtension(root_ / "keys", ".keys", false);
    setup.firmware_files = CountFilesWithExtension(root_ / "firmware", ".nca", true);
    setup.game_files = CountFilesWithExtension(RomsDirectory(), ".nsp", true) +
                       CountFilesWithExtension(RomsDirectory(), ".xci", true);
    return setup;
}

void GameLibrary::ScanRoms() {
    std::error_code error;
    const fs::path roms = RomsDirectory();
    if (!fs::is_directory(roms, error)) return;

    for (fs::recursive_directory_iterator it(roms, fs::directory_options::skip_permission_denied, error), end;
         !error && it != end; it.increment(error)) {
        std::error_code entry_error;
        if (!it->is_regular_file(entry_error)) continue;
        const auto format = FormatFromPath(it->path());
        if (!format) continue;

        GameEntry entry;
        const std::string file_name = it->path().filename().string();
        entry.title_id = ExtractTitleId(file_name).value_or("");
        entry.display_name = DeriveDisplayName(file_name);
        entry.file_path = it->path();
        entry.format = *format;
        entry.size_bytes = it->file_size(entry_error);
        if (entry_error) entry.size_bytes = 0;
        games_.push_back(std::move(entry));
    }

    std::sort(games_.begin(), games_.end(), [](const GameEntry& a, const GameEntry& b) {
        if (a.display_name != b.display_name) return CaseInsensitiveLess(a.display_name, b.display_name);
        return a.file_path < b.file_path;
    });
}

void GameLibrary::Attach(const fs::path& file, const std::string& title_id) {
    const std::uint64_t other_id = ParseHex64(title_id);
    for (GameEntry& game : games_) {
        if (game.title_id.empty()) continue;
        switch (Classify(ParseHex64(game.title_id), other_id)) {
            case Companion::Update:
                game.update_files.push_back(file);
                break;
            case Companion::Dlc:
                game.dlc_files.push_back(file);
                break;
            case Companion::None:
                break;
        }
    }
}

void GameLibrary::AttachInstalledCompanions() {
    const auto has_base = [this](const GameEntry& entry) {
        if (entry.title_id.empty()) return false;
        const std::uint64_t id = ParseHex64(entry.title_id);
        return std::any_of(games_.begin(), games_.end(), [id](const GameEntry& base) {
            return !base.title_id.empty() && Classify(ParseHex64(base.title_id), id) != Companion::None;
        });
    };

    std::vector<std::pair<fs::path, std::string>> companions;
    std::vector<GameEntry> bases;
    for (const GameEntry& entry : games_) {
        if (has_base(entry)) companions.emplace_back(entry.file_path, entry.title_id);
        else bases.push_back(entry);
    }
    games_ = std::move(bases);
    for (const auto& [file, title_id] : companions) Attach(file, title_id);
}

void GameLibrary::AttachUpdates() {
    std::error_code error;
    const fs::path updates = UpdatesDirectory();
    if (!fs::is_directory(updates, error)) return;

    for (fs::recursive_directory_iterator it(updates, fs::directory_options::skip_permission_denied, error), end;
         !error && it != end; it.increment(error)) {
        std::error_code entry_error;
        if (!it->is_regular_file(entry_error) || !FormatFromPath(it->path())) continue;
        if (const auto title_id = ExtractTitleId(it->path().filename().string())) Attach(it->path(), *title_id);
    }
}

void GameLibrary::SortCompanions() {
    for (GameEntry& game : games_) {
        std::sort(game.update_files.begin(), game.update_files.end());
        std::sort(game.dlc_files.begin(), game.dlc_files.end());
    }
}

}  // namespace playswitch2
