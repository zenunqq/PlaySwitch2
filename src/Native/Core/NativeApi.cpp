#include "PlaySwitch2/NativeApi.h"

#include <array>
#include <cstring>
#include <exception>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "PlaySwitch2/ButtonMapping.hpp"
#include "PlaySwitch2/CacheTrimmer.hpp"
#include "PlaySwitch2/ContentVersion.hpp"
#include "PlaySwitch2/CoreConfig.hpp"
#include "PlaySwitch2/EmulatorSession.hpp"
#include "PlaySwitch2/GameLibrary.hpp"
#include "PlaySwitch2/ModCatalog.hpp"
#include "PlaySwitch2/SaveManager.hpp"

struct Ps2Library {
    explicit Ps2Library(std::filesystem::path root) : library(std::move(root)) {}

    void Refresh() {
        playswitch2::GameLibrary scanned(library.Root());
        scanned.Rescan();
        std::vector<std::string> paths;
        paths.reserve(scanned.Games().size());
        for (const auto& game : scanned.Games()) paths.push_back(game.file_path.string());
        library = std::move(scanned);
        path_cache = std::move(paths);
    }

    playswitch2::GameLibrary library;
    std::vector<std::string> path_cache;
};

struct Ps2Session {
    playswitch2::EmulatorSession session;
};

struct Ps2ModList {
    std::vector<playswitch2::ModPackage> packages;
    std::vector<std::string> directory_cache;
};

namespace {

thread_local std::string g_last_error;

void SetError(const std::string& message) { g_last_error = message; }

int32_t CopyOut(const std::string& value, char* buffer, size_t capacity) {
    if (buffer == nullptr || capacity == 0) return PS2_OK;
    if (value.size() + 1 > capacity) {
        SetError("output buffer too small");
        return PS2_ERROR_ARGUMENT;
    }
    std::memcpy(buffer, value.c_str(), value.size() + 1);
    return PS2_OK;
}

template <typename Callable>
int32_t Guarded(Callable&& body) {
    try {
        return body();
    } catch (const playswitch2::SaveError& error) {
        SetError(error.what());
        return PS2_ERROR_IO;
    } catch (const playswitch2::MappingError& error) {
        SetError(error.what());
        return PS2_ERROR_ARGUMENT;
    } catch (const playswitch2::ConfigError& error) {
        SetError(error.what());
        return PS2_ERROR_ARGUMENT;
    } catch (const playswitch2::SessionError& error) {
        SetError(error.what());
        return PS2_ERROR_IO;
    } catch (const std::exception& error) {
        SetError(error.what());
        return PS2_ERROR_IO;
    } catch (...) {
        SetError("unknown native failure");
        return PS2_ERROR_IO;
    }
}

void FillStatus(const playswitch2::SessionStatus& status, Ps2SessionStatus* out) {
    if (out == nullptr) return;
    out->state = static_cast<int32_t>(status.state);
    out->exit_code = status.exit_code;
    out->signal_number = status.signal_number;
}

std::optional<playswitch2::ButtonMapping> MappingFromArray(const int32_t* pads, size_t count) {
    if (pads == nullptr || count != static_cast<size_t>(playswitch2::kGameButtonCount)) {
        SetError("mapping needs one entry per game button");
        return std::nullopt;
    }
    std::array<bool, playswitch2::kPadButtonCount> used{};
    auto mapping = playswitch2::ButtonMapping::Default();
    for (int game = 0; game < playswitch2::kGameButtonCount; ++game) {
        const int32_t pad = pads[game];
        if (pad < 0 || pad >= playswitch2::kPadButtonCount || used[static_cast<size_t>(pad)]) {
            SetError("mapping is not a valid one-to-one assignment");
            return std::nullopt;
        }
        used[static_cast<size_t>(pad)] = true;
        mapping = mapping.Assign(static_cast<playswitch2::GameButton>(game), static_cast<playswitch2::PadButton>(pad));
    }
    return mapping;
}

void MappingToArray(const playswitch2::ButtonMapping& mapping, int32_t* pads) {
    for (int game = 0; game < playswitch2::kGameButtonCount; ++game) {
        pads[game] = static_cast<int32_t>(mapping.PadFor(static_cast<playswitch2::GameButton>(game)));
    }
}

}  // namespace

extern "C" {

Ps2Library* ps2_library_open(const char* game_files_root) {
    if (game_files_root == nullptr) {
        SetError("game files root is null");
        return nullptr;
    }
    try {
        auto handle = std::make_unique<Ps2Library>(std::filesystem::path(game_files_root));
        handle->Refresh();
        return handle.release();
    } catch (const std::exception& error) {
        SetError(error.what());
        return nullptr;
    }
}

void ps2_library_close(Ps2Library* library) { delete library; }

int32_t ps2_library_rescan(Ps2Library* library) {
    if (library == nullptr) {
        SetError("library handle is null");
        return PS2_ERROR_ARGUMENT;
    }
    return Guarded([&] {
        library->Refresh();
        return PS2_OK;
    });
}

uint32_t ps2_library_count(const Ps2Library* library) {
    return library == nullptr ? 0u : static_cast<uint32_t>(library->library.Games().size());
}

int32_t ps2_library_get(const Ps2Library* library, uint32_t index, Ps2GameInfo* out_info) {
    if (library == nullptr || out_info == nullptr) {
        SetError("null argument");
        return PS2_ERROR_ARGUMENT;
    }
    const auto& games = library->library.Games();
    if (index >= games.size()) {
        SetError("game index out of range");
        return PS2_ERROR_INDEX;
    }
    const auto& game = games[index];
    out_info->title_id = game.title_id.c_str();
    out_info->display_name = game.display_name.c_str();
    out_info->file_path = library->path_cache[index].c_str();
    out_info->format = game.format == playswitch2::GameFormat::Nsp ? 0 : 1;
    out_info->size_bytes = static_cast<uint64_t>(game.size_bytes);
    out_info->update_count = static_cast<uint32_t>(game.update_files.size());
    out_info->dlc_count = static_cast<uint32_t>(game.dlc_files.size());
    return PS2_OK;
}

int32_t ps2_library_setup(const Ps2Library* library, Ps2SetupInfo* out_setup) {
    if (library == nullptr || out_setup == nullptr) {
        SetError("null argument");
        return PS2_ERROR_ARGUMENT;
    }
    return Guarded([&] {
        const auto setup = library->library.InspectSetup();
        out_setup->key_files = static_cast<uint32_t>(setup.key_files);
        out_setup->firmware_files = static_cast<uint32_t>(setup.firmware_files);
        out_setup->game_files = static_cast<uint32_t>(setup.game_files);
        return PS2_OK;
    });
}

Ps2ModList* ps2_mods_open(const char* game_files_root, const char* title_id) {
    if (game_files_root == nullptr || title_id == nullptr) {
        SetError("null argument");
        return nullptr;
    }
    try {
        auto list = std::make_unique<Ps2ModList>();
        list->packages = playswitch2::ModCatalog(std::filesystem::path(game_files_root)).ModsFor(title_id);
        for (const auto& package : list->packages) list->directory_cache.push_back(package.directory.string());
        return list.release();
    } catch (const std::exception& error) {
        SetError(error.what());
        return nullptr;
    }
}

void ps2_mods_close(Ps2ModList* mods) { delete mods; }

uint32_t ps2_mods_count(const Ps2ModList* mods) {
    return mods == nullptr ? 0u : static_cast<uint32_t>(mods->packages.size());
}

int32_t ps2_mods_get(const Ps2ModList* mods, uint32_t index, Ps2ModInfo* out_info) {
    if (mods == nullptr || out_info == nullptr) {
        SetError("null argument");
        return PS2_ERROR_ARGUMENT;
    }
    if (index >= mods->packages.size()) {
        SetError("mod index out of range");
        return PS2_ERROR_INDEX;
    }
    const auto& package = mods->packages[index];
    out_info->name = package.name.c_str();
    out_info->directory = mods->directory_cache[index].c_str();
    out_info->has_exefs = package.has_exefs ? 1 : 0;
    out_info->has_romfs = package.has_romfs ? 1 : 0;
    out_info->has_cheats = package.has_cheats ? 1 : 0;
    return PS2_OK;
}

int32_t ps2_save_export(const char* game_files_root, const char* app_data_root, const char* title_id,
                        const char* live_save_directory, char* out_path, size_t out_capacity) {
    if (!game_files_root || !app_data_root || !title_id || !live_save_directory) {
        SetError("null argument");
        return PS2_ERROR_ARGUMENT;
    }
    return Guarded([&] {
        playswitch2::SaveManager manager(game_files_root, app_data_root);
        const auto destination = manager.ExportSave(title_id, live_save_directory);
        return CopyOut(destination.string(), out_path, out_capacity);
    });
}

int32_t ps2_save_import(const char* game_files_root, const char* app_data_root, const char* title_id,
                        const char* live_save_directory, char* out_backup_path, size_t out_capacity) {
    if (!game_files_root || !app_data_root || !title_id || !live_save_directory) {
        SetError("null argument");
        return PS2_ERROR_ARGUMENT;
    }
    return Guarded([&] {
        playswitch2::SaveManager manager(game_files_root, app_data_root);
        const auto backup = manager.ImportSave(title_id, live_save_directory);
        return CopyOut(backup.string(), out_backup_path, out_capacity);
    });
}

Ps2Session* ps2_session_start(const char* core_executable, const char* game_file, const char* config_file,
                              int32_t fullscreen, int32_t user_index) {
    if (core_executable == nullptr || game_file == nullptr) {
        SetError("null argument");
        return nullptr;
    }
    try {
        playswitch2::EmulatorLaunchRequest request;
        request.core_executable = core_executable;
        request.game_file = game_file;
        if (config_file != nullptr && config_file[0] != '\0') request.config_file = std::filesystem::path(config_file);
        request.fullscreen = fullscreen != 0;
        if (user_index >= 0) request.user_index = user_index;

        auto handle = std::make_unique<Ps2Session>();
        handle->session.Start(request);
        return handle.release();
    } catch (const std::exception& error) {
        SetError(error.what());
        return nullptr;
    }
}

int32_t ps2_session_poll(Ps2Session* session, Ps2SessionStatus* out_status) {
    if (session == nullptr) {
        SetError("session handle is null");
        return PS2_ERROR_ARGUMENT;
    }
    return Guarded([&] {
        FillStatus(session->session.Poll(), out_status);
        return PS2_OK;
    });
}

int32_t ps2_session_wait(Ps2Session* session, uint32_t timeout_ms, Ps2SessionStatus* out_status) {
    if (session == nullptr) {
        SetError("session handle is null");
        return PS2_ERROR_ARGUMENT;
    }
    return Guarded([&] {
        FillStatus(session->session.Wait(std::chrono::milliseconds(timeout_ms)), out_status);
        return PS2_OK;
    });
}

int32_t ps2_session_stop(Ps2Session* session, uint32_t grace_ms, Ps2SessionStatus* out_status) {
    if (session == nullptr) {
        SetError("session handle is null");
        return PS2_ERROR_ARGUMENT;
    }
    return Guarded([&] {
        FillStatus(session->session.Stop(std::chrono::milliseconds(grace_ms)), out_status);
        return PS2_OK;
    });
}

void ps2_session_close(Ps2Session* session) { delete session; }

int32_t ps2_config_write(const Ps2CoreConfig* config, const char* destination) {
    if (config == nullptr || destination == nullptr) {
        SetError("null argument");
        return PS2_ERROR_ARGUMENT;
    }
    return Guarded([&] {
        playswitch2::CoreConfig core;
        core.backend = static_cast<playswitch2::RendererBackend>(config->backend);
        core.resolution_scale = config->resolution_scale;
        core.filter = static_cast<playswitch2::ScalingFilter>(config->filter);
        core.async_shaders = config->async_shaders != 0;
        core.gpu_accuracy = static_cast<playswitch2::GpuAccuracy>(config->gpu_accuracy);
        core.cpu_accuracy = static_cast<playswitch2::CpuAccuracy>(config->cpu_accuracy);
        core.dma_accuracy = static_cast<playswitch2::DmaAccuracy>(config->dma_accuracy);
        core.reactive_flushing = config->reactive_flushing != 0;
        core.docked = config->docked != 0;
        playswitch2::WriteCoreConfig(core, destination);
        return PS2_OK;
    });
}

int32_t ps2_mapping_default(int32_t* out_pads, size_t count) {
    if (out_pads == nullptr || count != static_cast<size_t>(playswitch2::kGameButtonCount)) {
        SetError("mapping needs one entry per game button");
        return PS2_ERROR_ARGUMENT;
    }
    MappingToArray(playswitch2::ButtonMapping::Default(), out_pads);
    return PS2_OK;
}

int32_t ps2_mapping_assign(int32_t* pads, size_t count, int32_t game_button, int32_t pad_button) {
    const auto mapping = MappingFromArray(pads, count);
    if (!mapping) return PS2_ERROR_ARGUMENT;
    if (game_button < 0 || game_button >= playswitch2::kGameButtonCount || pad_button < 0 ||
        pad_button >= playswitch2::kPadButtonCount) {
        SetError("button index out of range");
        return PS2_ERROR_INDEX;
    }
    MappingToArray(mapping->Assign(static_cast<playswitch2::GameButton>(game_button),
                                   static_cast<playswitch2::PadButton>(pad_button)),
                   pads);
    return PS2_OK;
}

int32_t ps2_mapping_validate(const int32_t* pads, size_t count) {
    return MappingFromArray(pads, count) ? PS2_OK : PS2_ERROR_ARGUMENT;
}

int32_t ps2_mapping_serialize(const int32_t* pads, size_t count, char* out_text, size_t out_capacity) {
    const auto mapping = MappingFromArray(pads, count);
    if (!mapping) return PS2_ERROR_ARGUMENT;
    return Guarded([&] { return CopyOut(mapping->Serialize(), out_text, out_capacity); });
}

int32_t ps2_mapping_parse(const char* text, int32_t* out_pads, size_t count) {
    if (text == nullptr || out_pads == nullptr || count != static_cast<size_t>(playswitch2::kGameButtonCount)) {
        SetError("invalid mapping arguments");
        return PS2_ERROR_ARGUMENT;
    }
    return Guarded([&] {
        MappingToArray(playswitch2::ButtonMapping::Parse(text), out_pads);
        return PS2_OK;
    });
}

int32_t ps2_update_decide(const char* installed, const char* available) {
    if (installed == nullptr || available == nullptr) {
        SetError("null argument");
        return PS2_ERROR_ARGUMENT;
    }
    switch (playswitch2::DecideUpdate(installed, available)) {
        case playswitch2::UpdateDecision::UpToDate: return PS2_UPDATE_UP_TO_DATE;
        case playswitch2::UpdateDecision::Available: return PS2_UPDATE_AVAILABLE;
        case playswitch2::UpdateDecision::BadInstalledVersion: return PS2_UPDATE_BAD_INSTALLED;
        case playswitch2::UpdateDecision::BadAvailableVersion: return PS2_UPDATE_BAD_AVAILABLE;
    }
    return PS2_ERROR_ARGUMENT;
}

int32_t ps2_cache_trim(const char* directory, uint64_t budget_bytes, const char* extension,
                       Ps2TrimResult* out_result) {
    if (directory == nullptr || out_result == nullptr) {
        SetError("null argument");
        return PS2_ERROR_ARGUMENT;
    }
    return Guarded([&] {
        const auto result = playswitch2::TrimCache(directory, static_cast<std::uintmax_t>(budget_bytes),
                                                   extension != nullptr ? extension : ".bin");
        out_result->files_removed = result.files_removed;
        out_result->bytes_removed = result.bytes_removed;
        out_result->bytes_remaining = result.bytes_remaining;
        return PS2_OK;
    });
}

const char* ps2_last_error(void) { return g_last_error.c_str(); }

uint32_t ps2_native_version(void) { return PS2_NATIVE_VERSION; }

}  // extern "C"
