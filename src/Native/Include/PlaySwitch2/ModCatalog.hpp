#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace playswitch2 {

struct Cheat {
    std::string name;
    std::vector<std::string> code_lines;
};

struct ModPackage {
    std::string title_id;
    std::string name;
    std::filesystem::path directory;
    bool has_exefs{false};
    bool has_romfs{false};
    bool has_cheats{false};
    std::vector<std::filesystem::path> patch_files;
    std::vector<std::filesystem::path> cheat_files;
};

std::vector<Cheat> ParseCheatFile(const std::filesystem::path& file);

class ModCatalog {
public:
    explicit ModCatalog(std::filesystem::path game_files_root);

    std::vector<ModPackage> ModsFor(const std::string& title_id) const;
    std::filesystem::path ModsDirectoryFor(const std::string& title_id) const;

private:
    std::filesystem::path mods_root_;
};

}  // namespace playswitch2
