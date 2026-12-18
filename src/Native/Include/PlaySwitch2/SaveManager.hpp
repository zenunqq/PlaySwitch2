#pragma once

#include <filesystem>
#include <stdexcept>
#include <string>

namespace playswitch2 {

class SaveError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class SaveManager {
public:
    SaveManager(std::filesystem::path game_files_root, std::filesystem::path app_data_root);

    std::filesystem::path ExportSave(const std::string& title_id,
                                     const std::filesystem::path& live_save_directory) const;

    std::filesystem::path ImportSave(const std::string& title_id,
                                     const std::filesystem::path& live_save_directory) const;

    bool HasImportableSave(const std::string& title_id) const;

private:
    std::filesystem::path BackupDirectoryFor(const std::string& title_id) const;
    static std::string Timestamp();

    std::filesystem::path export_root_;
    std::filesystem::path import_root_;
    std::filesystem::path backup_root_;
};

}  // namespace playswitch2
