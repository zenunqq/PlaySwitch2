#include "PlaySwitch2/SaveManager.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <system_error>
#include <utility>

namespace playswitch2 {
namespace {

namespace fs = std::filesystem;

fs::path UnusedPath(const fs::path& wanted) {
    std::error_code error;
    fs::path candidate = wanted;
    for (int suffix = 2; fs::exists(candidate, error); ++suffix) {
        candidate = wanted;
        candidate += "-" + std::to_string(suffix);
    }
    return candidate;
}

std::string ValidatedTitleId(const std::string& title_id) {
    if (title_id.size() != 16) throw SaveError("title id must be 16 hexadecimal characters");
    std::string upper = title_id;
    for (char& c : upper) {
        if (!std::isxdigit(static_cast<unsigned char>(c))) {
            throw SaveError("title id must be 16 hexadecimal characters");
        }
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return upper;
}

void CopyTree(const fs::path& from, const fs::path& to) {
    std::error_code error;
    fs::create_directories(to, error);
    if (error) throw SaveError("cannot create " + to.string() + ": " + error.message());
    fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing, error);
    if (error) throw SaveError("cannot copy " + from.string() + ": " + error.message());
}

bool IsEmptyDirectory(const fs::path& directory) {
    std::error_code error;
    return fs::is_directory(directory, error) && fs::directory_iterator(directory, error) == fs::directory_iterator();
}

void RemoveContents(const fs::path& directory) {
    std::error_code error;
    for (fs::directory_iterator it(directory, error), end; !error && it != end; it.increment(error)) {
        std::error_code remove_error;
        fs::remove_all(it->path(), remove_error);
        if (remove_error) throw SaveError("cannot remove " + it->path().string() + ": " + remove_error.message());
    }
    if (error) throw SaveError("cannot list " + directory.string() + ": " + error.message());
}

}  // namespace

SaveManager::SaveManager(fs::path game_files_root, fs::path app_data_root)
    : export_root_(game_files_root / "save-export"),
      import_root_(game_files_root / "save-import"),
      backup_root_(std::move(app_data_root) / "backup" / "save-import") {}

std::string SaveManager::Timestamp() {
    const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    std::ostringstream out;
    out << std::put_time(&local, "%Y%m%d-%H%M%S");
    return out.str();
}

fs::path SaveManager::BackupDirectoryFor(const std::string& title_id) const {
    return UnusedPath(backup_root_ / title_id / Timestamp());
}

bool SaveManager::HasImportableSave(const std::string& title_id) const {
    const std::string id = ValidatedTitleId(title_id);
    std::error_code error;
    const fs::path directory = import_root_ / id;
    return fs::is_directory(directory, error) && !IsEmptyDirectory(directory);
}

fs::path SaveManager::ExportSave(const std::string& title_id, const fs::path& live_save_directory) const {
    const std::string id = ValidatedTitleId(title_id);
    std::error_code error;
    if (!fs::is_directory(live_save_directory, error)) {
        throw SaveError("no save data at " + live_save_directory.string());
    }
    const fs::path destination = UnusedPath(export_root_ / (id + "-" + Timestamp()));
    CopyTree(live_save_directory, destination);
    return destination;
}

fs::path SaveManager::ImportSave(const std::string& title_id, const fs::path& live_save_directory) const {
    const std::string id = ValidatedTitleId(title_id);
    const fs::path source = import_root_ / id;
    std::error_code error;
    if (!fs::is_directory(source, error) || IsEmptyDirectory(source)) {
        throw SaveError("nothing to import for " + id);
    }

    fs::path backup;
    const bool had_live_save = fs::is_directory(live_save_directory, error) && !IsEmptyDirectory(live_save_directory);
    if (had_live_save) {
        backup = BackupDirectoryFor(id);
        CopyTree(live_save_directory, backup);
        RemoveContents(live_save_directory);
    }

    try {
        CopyTree(source, live_save_directory);
    } catch (const SaveError& failure) {
        if (had_live_save) {
            try {
                RemoveContents(live_save_directory);
                CopyTree(backup, live_save_directory);
            } catch (const SaveError& restore_failure) {
                throw SaveError(std::string(failure.what()) + "; restore from " + backup.string() +
                                " also failed: " + restore_failure.what());
            }
            throw SaveError(std::string(failure.what()) + "; the previous save was restored");
        }
        throw;
    }
    return backup;
}

}  // namespace playswitch2
