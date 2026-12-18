#pragma once

#include <chrono>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace playswitch2 {

class SessionError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct EmulatorLaunchRequest {
    std::filesystem::path core_executable;
    std::filesystem::path game_file;
    std::optional<std::filesystem::path> config_file;
    bool fullscreen{false};
    std::optional<int> user_index;
    std::vector<std::string> extra_arguments;
};

void ValidateRequest(const EmulatorLaunchRequest& request);
std::vector<std::string> BuildArguments(const EmulatorLaunchRequest& request);

enum class SessionState { NotStarted, Running, Exited, Signaled };

struct SessionStatus {
    SessionState state{SessionState::NotStarted};
    int exit_code{0};
    int signal_number{0};
};

class EmulatorSession {
public:
    EmulatorSession() = default;
    EmulatorSession(const EmulatorSession&) = delete;
    EmulatorSession& operator=(const EmulatorSession&) = delete;
    EmulatorSession(EmulatorSession&& other) noexcept;
    EmulatorSession& operator=(EmulatorSession&& other) noexcept;
    ~EmulatorSession();

    void Start(const EmulatorLaunchRequest& request);
    SessionStatus Poll();
    SessionStatus Wait(std::chrono::milliseconds timeout);
    SessionStatus Stop(std::chrono::milliseconds grace_period);

    bool IsRunning() { return Poll().state == SessionState::Running; }

private:
    void Reap(bool blocking);

    long process_id_{-1};
    SessionStatus status_;
};

}  // namespace playswitch2
