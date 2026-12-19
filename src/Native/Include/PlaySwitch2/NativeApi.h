#ifndef PLAYSWITCH2_NATIVE_API_H
#define PLAYSWITCH2_NATIVE_API_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#define PS2_API __declspec(dllexport)
#else
#define PS2_API __attribute__((visibility("default")))
#endif

#define PS2_NATIVE_VERSION 1u

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Ps2Library Ps2Library;

typedef struct Ps2GameInfo {
    const char* title_id;
    const char* display_name;
    const char* file_path;
    int32_t format;
    uint64_t size_bytes;
    uint32_t update_count;
    uint32_t dlc_count;
} Ps2GameInfo;

typedef struct Ps2SetupInfo {
    uint32_t key_files;
    uint32_t firmware_files;
    uint32_t game_files;
} Ps2SetupInfo;

typedef struct Ps2ModInfo {
    const char* name;
    const char* directory;
    int32_t has_exefs;
    int32_t has_romfs;
    int32_t has_cheats;
} Ps2ModInfo;

typedef struct Ps2ModList Ps2ModList;
typedef struct Ps2Session Ps2Session;

typedef struct Ps2CoreConfig {
    int32_t backend;
    double resolution_scale;
    int32_t filter;
    int32_t async_shaders;
    int32_t gpu_accuracy;
    int32_t cpu_accuracy;
    int32_t dma_accuracy;
    int32_t reactive_flushing;
    int32_t docked;
} Ps2CoreConfig;

typedef struct Ps2SessionStatus {
    int32_t state;
    int32_t exit_code;
    int32_t signal_number;
} Ps2SessionStatus;

enum Ps2SessionState {
    PS2_SESSION_NOT_STARTED = 0,
    PS2_SESSION_RUNNING = 1,
    PS2_SESSION_EXITED = 2,
    PS2_SESSION_SIGNALED = 3
};

enum Ps2Status {
    PS2_OK = 0,
    PS2_ERROR_ARGUMENT = 1,
    PS2_ERROR_IO = 2,
    PS2_ERROR_INDEX = 3
};

PS2_API Ps2Library* ps2_library_open(const char* game_files_root);
PS2_API void ps2_library_close(Ps2Library* library);
PS2_API int32_t ps2_library_rescan(Ps2Library* library);
PS2_API uint32_t ps2_library_count(const Ps2Library* library);
PS2_API int32_t ps2_library_get(const Ps2Library* library, uint32_t index, Ps2GameInfo* out_info);
PS2_API int32_t ps2_library_setup(const Ps2Library* library, Ps2SetupInfo* out_setup);

PS2_API Ps2ModList* ps2_mods_open(const char* game_files_root, const char* title_id);
PS2_API void ps2_mods_close(Ps2ModList* mods);
PS2_API uint32_t ps2_mods_count(const Ps2ModList* mods);
PS2_API int32_t ps2_mods_get(const Ps2ModList* mods, uint32_t index, Ps2ModInfo* out_info);

PS2_API int32_t ps2_save_export(const char* game_files_root, const char* app_data_root,
                                const char* title_id, const char* live_save_directory,
                                char* out_path, size_t out_capacity);
PS2_API int32_t ps2_save_import(const char* game_files_root, const char* app_data_root,
                                const char* title_id, const char* live_save_directory,
                                char* out_backup_path, size_t out_capacity);

PS2_API Ps2Session* ps2_session_start(const char* core_executable, const char* game_file,
                                      const char* config_file, int32_t fullscreen, int32_t user_index);
PS2_API int32_t ps2_session_poll(Ps2Session* session, Ps2SessionStatus* out_status);
PS2_API int32_t ps2_session_wait(Ps2Session* session, uint32_t timeout_ms, Ps2SessionStatus* out_status);
PS2_API int32_t ps2_session_stop(Ps2Session* session, uint32_t grace_ms, Ps2SessionStatus* out_status);
PS2_API void ps2_session_close(Ps2Session* session);

PS2_API int32_t ps2_config_write(const Ps2CoreConfig* config, const char* destination);

PS2_API int32_t ps2_mapping_default(int32_t* out_pads, size_t count);
PS2_API int32_t ps2_mapping_assign(int32_t* pads, size_t count, int32_t game_button, int32_t pad_button);
PS2_API int32_t ps2_mapping_validate(const int32_t* pads, size_t count);
PS2_API int32_t ps2_mapping_serialize(const int32_t* pads, size_t count, char* out_text, size_t out_capacity);
PS2_API int32_t ps2_mapping_parse(const char* text, int32_t* out_pads, size_t count);

enum Ps2UpdateDecision {
    PS2_UPDATE_UP_TO_DATE = 0,
    PS2_UPDATE_AVAILABLE = 1,
    PS2_UPDATE_BAD_INSTALLED = 2,
    PS2_UPDATE_BAD_AVAILABLE = 3
};

typedef struct Ps2TrimResult {
    uint64_t files_removed;
    uint64_t bytes_removed;
    uint64_t bytes_remaining;
} Ps2TrimResult;

PS2_API int32_t ps2_update_decide(const char* installed, const char* available);
PS2_API int32_t ps2_cache_trim(const char* directory, uint64_t budget_bytes, const char* extension,
                               Ps2TrimResult* out_result);

PS2_API const char* ps2_last_error(void);
PS2_API uint32_t ps2_native_version(void);

#ifdef __cplusplus
}
#endif

#endif
