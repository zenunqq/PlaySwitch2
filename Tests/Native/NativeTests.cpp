#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/stat.h>

#include "PlaySwitch2/ButtonMapping.hpp"
#include "PlaySwitch2/CacheTrimmer.hpp"
#include "PlaySwitch2/ContentVersion.hpp"
#include "PlaySwitch2/CoreConfig.hpp"
#include "PlaySwitch2/EmulatorSession.hpp"
#include "PlaySwitch2/GameLibrary.hpp"
#include "PlaySwitch2/ModCatalog.hpp"
#include "PlaySwitch2/NativeApi.h"
#include "PlaySwitch2/SaveManager.hpp"
#include "PlaySwitch2/StorageLayout.hpp"

namespace fs = std::filesystem;

namespace {

int g_failures = 0;

void Check(bool condition, const char* expression, int line) {
    if (!condition) {
        ++g_failures;
        std::cerr << "FAIL line " << line << ": " << expression << "\n";
    }
}

#define CHECK(expr) Check((expr), #expr, __LINE__)

void Touch(const fs::path& path, const std::string& content = "x") {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << content;
}

fs::path MakeTempRoot(const std::string& name) {
    const fs::path root = fs::temp_directory_path() / ("playswitch2-tests-" + name);
    fs::remove_all(root);
    fs::create_directories(root);
    return root;
}

void TestTitleIdAndNames() {
    using namespace playswitch2;
    CHECK(ExtractTitleId("Game [0100ABCD12345000][v0].nsp") == std::optional<std::string>("0100ABCD12345000"));
    CHECK(ExtractTitleId("game 0100abcd12345000.xci") == std::optional<std::string>("0100ABCD12345000"));
    CHECK(!ExtractTitleId("no id here.nsp").has_value());
    CHECK(!ExtractTitleId("x0100ABCD12345000.nsp").has_value());
    CHECK(DeriveDisplayName("Super_Game  [0100ABCD12345000] (US).nsp") == "Super Game");
    CHECK(DeriveDisplayName("[0100ABCD12345000].nsp") == "[0100ABCD12345000]");
    CHECK(BaseTitleId("0100abcd12345800") == "0100ABCD12345000");
}

void TestLibraryScan() {
    using namespace playswitch2;
    const fs::path root = MakeTempRoot("library");
    Touch(root / "keys" / "prod.keys");
    Touch(root / "keys" / "notes.txt");
    Touch(root / "firmware" / "a.nca");
    Touch(root / "firmware" / "b.nca");
    Touch(root / "roms" / "Zeta [0100AAAA00000000].nsp", "12345");
    Touch(root / "roms" / "nested" / "alpha [0100BBBB00000000].XCI", "123");
    Touch(root / "roms" / "readme.txt");
    Touch(root / "updates" / "Zeta update [0100AAAA00000800].nsp");
    Touch(root / "updates" / "Zeta dlc [0100AAAA00001001].nsp");
    Touch(root / "updates" / "Other update [0100CCCC00000800].nsp");

    GameLibrary library(root);
    library.Rescan();
    CHECK(library.Games().size() == 2);
    CHECK(library.Games()[0].display_name == "alpha");
    CHECK(library.Games()[0].format == GameFormat::Xci);
    CHECK(library.Games()[0].size_bytes == 3);
    CHECK(library.Games()[1].display_name == "Zeta");
    CHECK(library.Games()[1].update_files.size() == 1);
    CHECK(library.Games()[1].dlc_files.size() == 1);
    CHECK(library.FindByTitleId("0100aaaa00000000") != nullptr);
    CHECK(library.FindByTitleId("0100DDDD00000000") == nullptr);

    const auto setup = library.InspectSetup();
    CHECK(setup.key_files == 1);
    CHECK(setup.firmware_files == 2);
    CHECK(setup.game_files == 2);

    GameLibrary empty(root / "missing");
    empty.Rescan();
    CHECK(empty.Games().empty());
    fs::remove_all(root);
}

void TestMods() {
    using namespace playswitch2;
    const fs::path root = MakeTempRoot("mods");
    const std::string id = "0100AAAA00000000";
    Touch(root / "mods" / id / "FastPatch" / "exefs" / "60fps.pchtxt");
    Touch(root / "mods" / id / "Textures" / "romfs" / "a" / "b.bin");
    Touch(root / "mods" / id / "Cheats" / "cheats" / "ABCDEF.txt",
          "[Infinite health]\n04000000 00112233 00000001\n\n[Max money]\n04000000 00445566 000F423F\n");
    Touch(root / "mods" / id / "cheat_1.txt", "[Solo]\n00000000 00000000\n");
    Touch(root / "mods" / id / "Empty" / "readme.txt");

    ModCatalog catalog(root);
    const auto mods = catalog.ModsFor("0100aaaa00000000");
    CHECK(mods.size() == 4);

    bool found_patch = false, found_romfs = false, found_cheats = false, found_solo = false;
    for (const auto& mod : mods) {
        if (mod.name == "FastPatch") found_patch = mod.has_exefs && !mod.has_romfs;
        if (mod.name == "Textures") found_romfs = mod.has_romfs && !mod.has_exefs;
        if (mod.name == "Cheats") found_cheats = mod.has_cheats && mod.cheat_files.size() == 1;
        if (mod.name == "cheat_1") found_solo = mod.has_cheats;
    }
    CHECK(found_patch);
    CHECK(found_romfs);
    CHECK(found_cheats);
    CHECK(found_solo);

    const auto cheats = ParseCheatFile(root / "mods" / id / "Cheats" / "cheats" / "ABCDEF.txt");
    CHECK(cheats.size() == 2);
    CHECK(cheats[0].name == "Infinite health");
    CHECK(cheats[0].code_lines.size() == 1);
    CHECK(cheats[1].name == "Max money");
    CHECK(catalog.ModsFor("0100ZZZZ00000000").empty());
    fs::remove_all(root);
}

void TestSaves() {
    using namespace playswitch2;
    const fs::path root = MakeTempRoot("saves-games");
    const fs::path data = MakeTempRoot("saves-data");
    const fs::path live = MakeTempRoot("saves-live") / "save";
    const std::string id = "0100AAAA00000000";

    SaveManager manager(root, data);
    bool threw = false;
    try {
        manager.ExportSave(id, live);
    } catch (const SaveError&) {
        threw = true;
    }
    CHECK(threw);

    Touch(live / "slot0" / "data.bin", "original");
    const fs::path exported = manager.ExportSave(id, live);
    CHECK(fs::exists(exported / "slot0" / "data.bin"));

    CHECK(!manager.HasImportableSave(id));
    Touch(root / "save-import" / id / "slot0" / "data.bin", "imported");
    CHECK(manager.HasImportableSave(id));

    const fs::path backup = manager.ImportSave(id, live);
    CHECK(!backup.empty());
    std::ifstream backup_file(backup / "slot0" / "data.bin");
    std::string backup_content;
    std::getline(backup_file, backup_content);
    CHECK(backup_content == "original");
    std::ifstream live_file(live / "slot0" / "data.bin");
    std::string live_content;
    std::getline(live_file, live_content);
    CHECK(live_content == "imported");

    threw = false;
    try {
        manager.ExportSave("bad", live);
    } catch (const SaveError&) {
        threw = true;
    }
    CHECK(threw);

    fs::remove_all(root);
    fs::remove_all(data);
    fs::remove_all(live.parent_path());
}

void TestCApi() {
    const fs::path root = MakeTempRoot("capi");
    const fs::path data = MakeTempRoot("capi-data");
    const fs::path live = MakeTempRoot("capi-live") / "save";
    const std::string root_text = root.string();
    const std::string id = "0100AAAA00000000";

    Touch(root / "roms" / "Game [0100AAAA00000000].nsp", "abcd");
    Touch(root / "mods" / id / "Patch" / "exefs" / "a.ips");
    Touch(live / "file.bin", "z");

    Ps2Library* library = ps2_library_open(root_text.c_str());
    CHECK(library != nullptr);
    CHECK(ps2_library_count(library) == 1);
    Ps2GameInfo info{};
    CHECK(ps2_library_get(library, 0, &info) == PS2_OK);
    CHECK(std::string(info.title_id) == id);
    CHECK(std::string(info.display_name) == "Game");
    CHECK(info.size_bytes == 4);
    CHECK(info.format == 0);
    CHECK(ps2_library_get(library, 5, &info) == PS2_ERROR_INDEX);
    CHECK(ps2_library_get(nullptr, 0, &info) == PS2_ERROR_ARGUMENT);
    Ps2SetupInfo setup{};
    CHECK(ps2_library_setup(library, &setup) == PS2_OK);
    CHECK(setup.game_files == 1);
    CHECK(ps2_library_rescan(library) == PS2_OK);
    ps2_library_close(library);

    Ps2ModList* mods = ps2_mods_open(root_text.c_str(), id.c_str());
    CHECK(mods != nullptr);
    CHECK(ps2_mods_count(mods) == 1);
    Ps2ModInfo mod{};
    CHECK(ps2_mods_get(mods, 0, &mod) == PS2_OK);
    CHECK(std::string(mod.name) == "Patch");
    CHECK(mod.has_exefs == 1);
    ps2_mods_close(mods);

    char buffer[4096];
    const std::string data_text = data.string();
    const std::string live_text = live.string();
    CHECK(ps2_save_export(root_text.c_str(), data_text.c_str(), id.c_str(), live_text.c_str(), buffer,
                          sizeof(buffer)) == PS2_OK);
    CHECK(fs::exists(fs::path(buffer) / "file.bin"));
    char tiny[2];
    CHECK(ps2_save_export(root_text.c_str(), data_text.c_str(), id.c_str(), live_text.c_str(), tiny,
                          sizeof(tiny)) == PS2_ERROR_ARGUMENT);
    CHECK(ps2_save_import(root_text.c_str(), data_text.c_str(), id.c_str(), live_text.c_str(), buffer,
                          sizeof(buffer)) == PS2_ERROR_IO);
    CHECK(std::string(ps2_last_error()).find("nothing to import") != std::string::npos);

    fs::remove_all(root);
    fs::remove_all(data);
    fs::remove_all(live.parent_path());
}


fs::path MakeFakeCore(const fs::path& directory, const std::string& body) {
    const fs::path script = directory / "fake-core.sh";
    Touch(script, "#!/bin/sh\n" + body + "\n");
    chmod(script.c_str(), 0755);
    return script;
}

void TestSessionArguments() {
    using namespace playswitch2;
    EmulatorLaunchRequest request;
    request.core_executable = "/opt/core";
    request.game_file = "/games/a.nsp";
    CHECK((BuildArguments(request) == std::vector<std::string>{"/opt/core", "-g", "/games/a.nsp"}));

    request.config_file = fs::path("/cfg/a.ini");
    request.fullscreen = true;
    request.user_index = 3;
    request.extra_arguments = {"--mcp"};
    CHECK((BuildArguments(request) ==
           std::vector<std::string>{"/opt/core", "-c", "/cfg/a.ini", "-f", "-u", "3", "--mcp", "-g", "/games/a.nsp"}));
}

void TestSessionLifecycle() {
    using namespace playswitch2;
    const fs::path root = MakeTempRoot("session");
    const fs::path game = root / "Game [0100AAAA00000000].nsp";
    Touch(game);
    const fs::path output = root / "args.txt";
    setenv("PS2_TEST_OUT", output.c_str(), 1);

    EmulatorLaunchRequest request;
    request.game_file = game;

    bool threw = false;
    request.core_executable = root / "missing-core";
    try {
        ValidateRequest(request);
    } catch (const SessionError&) {
        threw = true;
    }
    CHECK(threw);

    request.core_executable = MakeFakeCore(root, "printf '%s\\n' \"$@\" > \"$PS2_TEST_OUT\"\nexit 7");
    request.user_index = 9;
    threw = false;
    try {
        ValidateRequest(request);
    } catch (const SessionError&) {
        threw = true;
    }
    CHECK(threw);

    request.user_index = 1;
    request.fullscreen = true;
    EmulatorSession session;
    CHECK(session.Poll().state == SessionState::NotStarted);
    session.Start(request);
    const SessionStatus finished = session.Wait(std::chrono::milliseconds(5000));
    CHECK(finished.state == SessionState::Exited);
    CHECK(finished.exit_code == 7);

    std::ifstream captured(output);
    std::stringstream text;
    text << captured.rdbuf();
    CHECK(text.str().find("-f") != std::string::npos);
    CHECK(text.str().find("-u\n1\n") != std::string::npos);
    CHECK(text.str().find(game.string()) != std::string::npos);

    request.core_executable = MakeFakeCore(root, "sleep 30");
    EmulatorSession sleeper;
    sleeper.Start(request);
    CHECK(sleeper.IsRunning());
    const SessionStatus stopped = sleeper.Stop(std::chrono::milliseconds(2000));
    CHECK(stopped.state == SessionState::Signaled);
    CHECK(!sleeper.IsRunning());

    request.core_executable = MakeFakeCore(root, "trap '' TERM\nwhile true; do sleep 1; done");
    EmulatorSession stubborn;
    stubborn.Start(request);
    CHECK(stubborn.Stop(std::chrono::milliseconds(200)).state == SessionState::Signaled);

    Ps2Session* handle = ps2_session_start(request.core_executable.c_str(), game.c_str(), nullptr, 0, -1);
    CHECK(handle != nullptr);
    Ps2SessionStatus status{};
    CHECK(ps2_session_poll(handle, &status) == PS2_OK);
    CHECK(status.state == PS2_SESSION_RUNNING);
    CHECK(ps2_session_stop(handle, 100, &status) == PS2_OK);
    CHECK(status.state == PS2_SESSION_SIGNALED);
    ps2_session_close(handle);
    CHECK(ps2_session_start("/nonexistent/core", game.c_str(), nullptr, 0, -1) == nullptr);
    CHECK(std::string(ps2_last_error()).find("not found") != std::string::npos);

    fs::remove_all(root);
}

void TestCoreConfig() {
    using namespace playswitch2;
    CHECK(ResolutionSetupIndex(1.0) == 3);
    CHECK(ResolutionSetupIndex(2.0) == 6);
    CHECK(ResolutionSetupIndex(0.5) == 1);
    bool threw = false;
    try {
        ResolutionSetupIndex(1.7);
    } catch (const ConfigError&) {
        threw = true;
    }
    CHECK(threw);

    CoreConfig config;
    config.backend = RendererBackend::OpenGl;
    config.resolution_scale = 2.0;
    config.filter = ScalingFilter::Fsr;
    config.async_shaders = true;
    config.cpu_accuracy = CpuAccuracy::Unsafe;
    config.docked = true;
    const std::string text = RenderCoreConfig(config);
    CHECK(text.find("[Renderer]\nbackend\\default=false\nbackend=0\n") != std::string::npos);
    CHECK(text.find("resolution_setup=6\n") != std::string::npos);
    CHECK(text.find("scaling_filter=6\n") != std::string::npos);
    CHECK(text.find("use_asynchronous_shaders=1\n") != std::string::npos);
    CHECK(text.find("[Cpu]\ncpu_accuracy\\default=false\ncpu_accuracy=2\n") != std::string::npos);
    CHECK(text.find("[System]\nuse_docked_mode\\default=false\nuse_docked_mode=1\n") != std::string::npos);

    const fs::path root = MakeTempRoot("config");
    const fs::path file = root / "nested" / "sdl2-config.ini";
    WriteCoreConfig(config, file);
    std::ifstream written(file);
    std::stringstream content;
    content << written.rdbuf();
    CHECK(content.str() == text);
    CHECK(!fs::exists(file.string() + ".tmp"));

    Ps2CoreConfig native{};
    native.backend = 1;
    native.resolution_scale = 3.5;
    CHECK(ps2_config_write(&native, file.c_str()) == PS2_ERROR_ARGUMENT);
    native.resolution_scale = 1.0;
    native.filter = 1;
    native.gpu_accuracy = 1;
    native.reactive_flushing = 1;
    CHECK(ps2_config_write(&native, file.c_str()) == PS2_OK);
    fs::remove_all(root);
}

void TestButtonMapping() {
    using namespace playswitch2;
    const ButtonMapping base = ButtonMapping::Default();
    CHECK(base.PadFor(GameButton::A) == PadButton::Circle);
    CHECK(base.PadFor(GameButton::B) == PadButton::Cross);
    CHECK(base.PadFor(GameButton::Minus) == PadButton::Touchpad);
    CHECK(base.GameFor(PadButton::Create) == std::nullopt);
    CHECK(base.GameFor(PadButton::L1) == std::optional<GameButton>(GameButton::L));

    const ButtonMapping swapped = base.Assign(GameButton::A, PadButton::Cross);
    CHECK(swapped.PadFor(GameButton::A) == PadButton::Cross);
    CHECK(swapped.PadFor(GameButton::B) == PadButton::Circle);
    CHECK(base.PadFor(GameButton::A) == PadButton::Circle);

    const ButtonMapping freed = base.Assign(GameButton::Minus, PadButton::Create);
    CHECK(freed.PadFor(GameButton::Minus) == PadButton::Create);
    CHECK(freed.GameFor(PadButton::Touchpad) == std::nullopt);
    CHECK(base.Assign(GameButton::A, PadButton::Circle) == base);

    const std::string text = swapped.Serialize();
    CHECK(text.rfind("a=cross;b=circle;", 0) == 0);
    CHECK(ButtonMapping::Parse(text) == swapped);
    CHECK(ButtonMapping::Parse(" A = Cross ;" + text.substr(text.find(';') + 1)) == swapped);

    auto fails = [](const std::string& input) {
        try {
            ButtonMapping::Parse(input);
        } catch (const MappingError&) {
            return true;
        }
        return false;
    };
    CHECK(fails(""));
    CHECK(fails("a=cross"));
    CHECK(fails(base.Serialize() + ";a=cross"));
    CHECK(fails("a=nope;" + text.substr(text.find(';') + 1)));
    CHECK(fails("a=circle;b=circle;" + text.substr(text.find(';', text.find(';') + 1) + 1)));
    CHECK(fails("q=cross;" + text.substr(text.find(';') + 1)));

    int32_t pads[kGameButtonCount];
    CHECK(ps2_mapping_default(pads, kGameButtonCount) == PS2_OK);
    CHECK(ps2_mapping_validate(pads, kGameButtonCount) == PS2_OK);
    CHECK(ps2_mapping_assign(pads, kGameButtonCount, 0, 0) == PS2_OK);
    CHECK(pads[0] == 0 && pads[1] == 1);
    CHECK(ps2_mapping_assign(pads, kGameButtonCount, 99, 0) == PS2_ERROR_INDEX);
    char buffer[512];
    CHECK(ps2_mapping_serialize(pads, kGameButtonCount, buffer, sizeof(buffer)) == PS2_OK);
    int32_t parsed[kGameButtonCount];
    CHECK(ps2_mapping_parse(buffer, parsed, kGameButtonCount) == PS2_OK);
    CHECK(std::equal(std::begin(pads), std::end(pads), std::begin(parsed)));
    pads[1] = pads[0];
    CHECK(ps2_mapping_validate(pads, kGameButtonCount) == PS2_ERROR_ARGUMENT);
    CHECK(ps2_mapping_parse("a=cross", parsed, kGameButtonCount) == PS2_ERROR_ARGUMENT);
}

void TestStorageLayout() {
    using namespace playswitch2;
    CHECK(IsValidDataRoot("/data/playswitch2"));
    CHECK(IsValidDataRoot("/"));
    CHECK(!IsValidDataRoot(""));
    CHECK(!IsValidDataRoot("relative/path"));
    CHECK(!IsValidDataRoot("/data/"));
    CHECK(!IsValidDataRoot("/data/../etc"));
    CHECK(!IsValidDataRoot("/data//x"));
    CHECK(!IsValidDataRoot("/data/./x"));
    CHECK(!IsValidDataRoot("/data/back\\slash"));

    bool threw = false;
    try {
        StorageLayout bad("data");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    const fs::path root = MakeTempRoot("storage");
    StorageLayout layout(root / "ps2");
    CHECK(layout.SettingsFile() == root / "ps2" / "config" / "playswitch2.json");
    layout.EnsureCreated();
    CHECK(fs::is_directory(layout.CoreConfigDirectory()));
    CHECK(fs::is_directory(layout.LogsDirectory()));
    CHECK(fs::is_directory(layout.BackupDirectory()));
    layout.EnsureCreated();
    fs::remove_all(root);
}

void TestContentVersion() {
    using namespace playswitch2;
    const auto parsed = ParseContentVersion("01.000.040");
    CHECK(parsed.has_value());
    CHECK(parsed->parts[0] == 1 && parsed->parts[1] == 0 && parsed->parts[2] == 40);
    CHECK(parsed->ToString() == "01.000.040");
    for (const char* bad : {"", "v1.000.040", "1.0.40", "01.000", "01.000.040.1", "01.000.04x", "01..040", "01.000.0400"}) {
        CHECK(!ParseContentVersion(bad).has_value());
    }
    CHECK(DecideUpdate("01.000.040", "01.000.050") == UpdateDecision::Available);
    CHECK(DecideUpdate("01.000.990", "01.001.000") == UpdateDecision::Available);
    CHECK(DecideUpdate("01.999.999", "02.000.000") == UpdateDecision::Available);
    CHECK(DecideUpdate("01.000.040", "01.000.040") == UpdateDecision::UpToDate);
    CHECK(DecideUpdate("01.000.050", "01.000.040") == UpdateDecision::UpToDate);
    CHECK(DecideUpdate("development", "01.000.040") == UpdateDecision::BadInstalledVersion);
    CHECK(DecideUpdate("01.000.040", "latest") == UpdateDecision::BadAvailableVersion);
    CHECK(ps2_update_decide("01.000.040", "01.000.050") == PS2_UPDATE_AVAILABLE);
    CHECK(ps2_update_decide("x", "01.000.050") == PS2_UPDATE_BAD_INSTALLED);
    CHECK(ps2_update_decide(nullptr, "01.000.050") == PS2_ERROR_ARGUMENT);
}

void TestCacheTrimmer() {
    using namespace playswitch2;
    const fs::path root = MakeTempRoot("cache");
    const auto base = fs::file_time_type::clock::now();
    const std::string chunk(100, 'x');
    for (int index = 0; index < 5; ++index) {
        const fs::path file = root / ("shader" + std::to_string(index) + ".bin");
        Touch(file, chunk);
        fs::last_write_time(file, base - std::chrono::hours(10 - index));
    }
    Touch(root / "notes.txt", chunk);
    fs::create_directories(root / "nested.bin");

    const TrimResult none = TrimCache(root, 1000);
    CHECK(none.files_removed == 0 && none.bytes_remaining == 500);

    const TrimResult trimmed = TrimCache(root, 250);
    CHECK(trimmed.files_removed == 3);
    CHECK(trimmed.bytes_removed == 300);
    CHECK(trimmed.bytes_remaining == 200);
    CHECK(!fs::exists(root / "shader0.bin"));
    CHECK(!fs::exists(root / "shader2.bin"));
    CHECK(fs::exists(root / "shader3.bin"));
    CHECK(fs::exists(root / "shader4.bin"));
    CHECK(fs::exists(root / "notes.txt"));
    CHECK(fs::is_directory(root / "nested.bin"));

    CHECK(TrimCache(root / "missing", 0).files_removed == 0);

    Ps2TrimResult native{};
    CHECK(ps2_cache_trim(root.c_str(), 0, nullptr, &native) == PS2_OK);
    CHECK(native.files_removed == 2 && native.bytes_remaining == 0);
    CHECK(ps2_cache_trim(nullptr, 0, nullptr, &native) == PS2_ERROR_ARGUMENT);
    fs::remove_all(root);
}

void TestCompanionsInRoms() {
    using namespace playswitch2;
    const fs::path root = MakeTempRoot("companions");
    Touch(root / "roms" / "Base [0100AAAA00000000].nsp");
    Touch(root / "roms" / "Base patch [0100AAAA00000800].nsp");
    Touch(root / "roms" / "Base extra [0100AAAA00001001].nsp");
    Touch(root / "roms" / "Orphan patch [0100BBBB00000800].nsp");

    GameLibrary library(root);
    library.Rescan();
    CHECK(library.Games().size() == 2);
    const GameEntry* base = library.FindByTitleId("0100AAAA00000000");
    CHECK(base != nullptr && base->update_files.size() == 1 && base->dlc_files.size() == 1);
    CHECK(library.FindByTitleId("0100BBBB00000800") != nullptr);
    fs::remove_all(root);
}

void TestRepeatedSaveOperationsKeepEveryCopy() {
    using namespace playswitch2;
    const fs::path root = MakeTempRoot("repeat-games");
    const fs::path data = MakeTempRoot("repeat-data");
    const fs::path live = MakeTempRoot("repeat-live") / "save";
    const std::string id = "0100AAAA00000000";
    Touch(live / "data.bin", "first");
    Touch(root / "save-import" / id / "data.bin", "second");

    SaveManager manager(root, data);
    CHECK(manager.ExportSave(id, live) != manager.ExportSave(id, live));
    const fs::path first_backup = manager.ImportSave(id, live);
    const fs::path second_backup = manager.ImportSave(id, live);
    CHECK(first_backup != second_backup);
    std::ifstream kept(first_backup / "data.bin");
    std::string content;
    std::getline(kept, content);
    CHECK(content == "first");

    fs::remove_all(root);
    fs::remove_all(data);
    fs::remove_all(live.parent_path());
}

}  // namespace

int main() {
    TestTitleIdAndNames();
    TestLibraryScan();
    TestMods();
    TestSaves();
    TestCApi();
    TestCompanionsInRoms();
    TestRepeatedSaveOperationsKeepEveryCopy();
    TestContentVersion();
    TestCacheTrimmer();
    TestButtonMapping();
    TestStorageLayout();
    TestCoreConfig();
    TestSessionArguments();
    TestSessionLifecycle();
    CHECK(ps2_native_version() == PS2_NATIVE_VERSION);
    if (g_failures != 0) {
        std::cerr << g_failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "all native tests passed\n";
    return EXIT_SUCCESS;
}
