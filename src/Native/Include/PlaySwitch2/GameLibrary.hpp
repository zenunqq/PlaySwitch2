#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace playswitch2 {

enum class GameFormat { Nsp, Xci };

struct GameEntry {
    std::string title_id;
    std::string display_name;
    std::filesystem::path file_path;
    GameFormat format{GameFormat::Nsp};
    std::uintmax_t size_bytes{0};
    std::vector<std::filesystem::path> update_files;
    std::vector<std::filesystem::path> dlc_files;
};

std::optional<std::string> ExtractTitleId(const std::string& file_name);
std::string DeriveDisplayName(const std::string& file_name);
std::string BaseTitleId(const std::string& title_id);

class GameLibrary {
public:
    explicit GameLibrary(std::filesystem::path game_files_root);

    void Rescan();

    const std::vector<GameEntry>& Games() const noexcept { return games_; }
    const GameEntry* FindByTitleId(const std::string& title_id) const;
    const std::filesystem::path& Root() const noexcept { return root_; }

    std::filesystem::path RomsDirectory() const { return root_ / "roms"; }
    std::filesystem::path UpdatesDirectory() const { return root_ / "updates"; }

    struct Setup {
        std::size_t key_files{0};
        std::size_t firmware_files{0};
        std::size_t game_files{0};
    };
    Setup InspectSetup() const;

private:
    void ScanRoms();
    void AttachInstalledCompanions();
    void AttachUpdates();
    void Attach(const std::filesystem::path& file, const std::string& title_id);
    void SortCompanions();

    std::filesystem::path root_;
    std::vector<GameEntry> games_;
};

}  // namespace playswitch2
