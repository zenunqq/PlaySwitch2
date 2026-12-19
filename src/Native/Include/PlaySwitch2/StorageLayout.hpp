#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace playswitch2 {

bool IsValidDataRoot(std::string_view path);

class StorageLayout {
public:
    explicit StorageLayout(std::filesystem::path data_root);

    const std::filesystem::path& Root() const noexcept { return root_; }
    std::filesystem::path ConfigDirectory() const { return root_ / "config"; }
    std::filesystem::path CoreConfigDirectory() const { return root_ / "config" / "core"; }
    std::filesystem::path LogsDirectory() const { return root_ / "logs"; }
    std::filesystem::path CoversDirectory() const { return root_ / "covers"; }
    std::filesystem::path UserDirectory() const { return root_ / "user"; }
    std::filesystem::path BackupDirectory() const { return root_ / "backup"; }
    std::filesystem::path SettingsFile() const { return ConfigDirectory() / "playswitch2.json"; }

    void EnsureCreated() const;

private:
    std::filesystem::path root_;
};

}  // namespace playswitch2
