#include "PlaySwitch2/EmulatorSession.hpp"

#include <thread>
#include <utility>

#if defined(__unix__) || defined(__APPLE__)
#include <csignal>
#include <cerrno>
#include <cstring>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#define PS2_HAS_POSIX_SPAWN 1
#endif

namespace playswitch2 {
namespace {

namespace fs = std::filesystem;

constexpr int kMaxUserIndex = 7;

}  // namespace

void ValidateRequest(const EmulatorLaunchRequest& request) {
    std::error_code error;
    if (request.core_executable.empty() || !fs::is_regular_file(request.core_executable, error)) {
        throw SessionError("emulator core not found: " + request.core_executable.string());
    }
    if (request.game_file.empty() || !fs::is_regular_file(request.game_file, error)) {
        throw SessionError("game file not found: " + request.game_file.string());
    }
    if (request.config_file && !fs::is_regular_file(*request.config_file, error)) {
        throw SessionError("config file not found: " + request.config_file->string());
    }
    if (request.user_index && (*request.user_index < 0 || *request.user_index > kMaxUserIndex)) {
        throw SessionError("user index must be between 0 and 7");
    }
}

std::vector<std::string> BuildArguments(const EmulatorLaunchRequest& request) {
    std::vector<std::string> arguments;
    arguments.push_back(request.core_executable.string());
    if (request.config_file) {
        arguments.push_back("-c");
        arguments.push_back(request.config_file->string());
    }
    if (request.fullscreen) arguments.push_back("-f");
    if (request.user_index) {
        arguments.push_back("-u");
        arguments.push_back(std::to_string(*request.user_index));
    }
    arguments.insert(arguments.end(), request.extra_arguments.begin(), request.extra_arguments.end());
    arguments.push_back("-g");
    arguments.push_back(request.game_file.string());
    return arguments;
}

EmulatorSession::EmulatorSession(EmulatorSession&& other) noexcept
    : process_id_(std::exchange(other.process_id_, -1)), status_(std::exchange(other.status_, SessionStatus{})) {}

EmulatorSession& EmulatorSession::operator=(EmulatorSession&& other) noexcept {
    if (this != &other) {
        try {
            Stop(std::chrono::milliseconds(0));
        } catch (...) {
        }
        process_id_ = std::exchange(other.process_id_, -1);
        status_ = std::exchange(other.status_, SessionStatus{});
    }
    return *this;
}

EmulatorSession::~EmulatorSession() {
    try {
        Stop(std::chrono::milliseconds(2000));
    } catch (...) {
    }
}

#if defined(PS2_HAS_POSIX_SPAWN)

void EmulatorSession::Start(const EmulatorLaunchRequest& request) {
    if (status_.state == SessionState::Running) throw SessionError("a session is already running");
    ValidateRequest(request);

    std::vector<std::string> arguments = BuildArguments(request);
    std::vector<char*> argv;
    argv.reserve(arguments.size() + 1);
    for (std::string& argument : arguments) argv.push_back(argument.data());
    argv.push_back(nullptr);

    pid_t pid = 0;
    const int result = posix_spawn(&pid, request.core_executable.c_str(), nullptr, nullptr, argv.data(), environ);
    if (result != 0) {
        throw SessionError(std::string("cannot start emulator core: ") + std::strerror(result));
    }
    process_id_ = static_cast<long>(pid);
    status_ = SessionStatus{SessionState::Running, 0, 0};
}

void EmulatorSession::Reap(bool blocking) {
    if (status_.state != SessionState::Running) return;
    int wait_status = 0;
    const pid_t reaped = ::waitpid(static_cast<pid_t>(process_id_), &wait_status, blocking ? 0 : WNOHANG);
    if (reaped == 0) return;
    if (reaped < 0) {
        if (errno == EINTR) return;
        status_ = SessionStatus{SessionState::Exited, -1, 0};
        process_id_ = -1;
        return;
    }
    if (WIFEXITED(wait_status)) {
        status_ = SessionStatus{SessionState::Exited, WEXITSTATUS(wait_status), 0};
        process_id_ = -1;
    } else if (WIFSIGNALED(wait_status)) {
        status_ = SessionStatus{SessionState::Signaled, 0, WTERMSIG(wait_status)};
        process_id_ = -1;
    }
}

SessionStatus EmulatorSession::Poll() {
    Reap(false);
    return status_;
}

SessionStatus EmulatorSession::Wait(std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (Poll().state == SessionState::Running && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return status_;
}

SessionStatus EmulatorSession::Stop(std::chrono::milliseconds grace_period) {
    if (Poll().state != SessionState::Running) return status_;
    ::kill(static_cast<pid_t>(process_id_), SIGTERM);
    if (Wait(grace_period).state != SessionState::Running) return status_;
    ::kill(static_cast<pid_t>(process_id_), SIGKILL);
    Reap(true);
    return status_;
}

#else

void EmulatorSession::Start(const EmulatorLaunchRequest&) {
    throw SessionError("launching the emulator core is not supported on this platform");
}
void EmulatorSession::Reap(bool) {}
SessionStatus EmulatorSession::Poll() { return status_; }
SessionStatus EmulatorSession::Wait(std::chrono::milliseconds) { return status_; }
SessionStatus EmulatorSession::Stop(std::chrono::milliseconds) { return status_; }

#endif

}  // namespace playswitch2
