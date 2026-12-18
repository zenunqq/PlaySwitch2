#include "PlaySwitch2/CoreConfig.hpp"

#include <array>
#include <cmath>
#include <fstream>
#include <sstream>
#include <system_error>

namespace playswitch2 {
namespace {

namespace fs = std::filesystem;

struct ScaleEntry {
    double scale;
    int index;
};

constexpr std::array<ScaleEntry, 9> kScales{{
    {0.25, 0}, {0.5, 1}, {0.75, 2}, {1.0, 3}, {1.25, 4}, {1.5, 5}, {2.0, 6}, {3.0, 7}, {4.0, 8},
}};

void WriteCustom(std::ostringstream& out, const char* key, int value) {
    out << key << "\\default=false\n" << key << '=' << value << '\n';
}

}  // namespace

int ResolutionSetupIndex(double scale) {
    for (const ScaleEntry& entry : kScales) {
        if (std::fabs(entry.scale - scale) < 1e-9) return entry.index;
    }
    throw ConfigError("unsupported resolution scale " + std::to_string(scale));
}

std::string RenderCoreConfig(const CoreConfig& config) {
    std::ostringstream out;
    out << "[Renderer]\n";
    WriteCustom(out, "backend", static_cast<int>(config.backend));
    WriteCustom(out, "resolution_setup", ResolutionSetupIndex(config.resolution_scale));
    WriteCustom(out, "scaling_filter", static_cast<int>(config.filter));
    WriteCustom(out, "use_asynchronous_shaders", config.async_shaders ? 1 : 0);
    WriteCustom(out, "gpu_accuracy", static_cast<int>(config.gpu_accuracy));
    WriteCustom(out, "dma_accuracy", static_cast<int>(config.dma_accuracy));
    WriteCustom(out, "use_reactive_flushing", config.reactive_flushing ? 1 : 0);
    out << "\n[Cpu]\n";
    WriteCustom(out, "cpu_accuracy", static_cast<int>(config.cpu_accuracy));
    out << "\n[System]\n";
    WriteCustom(out, "use_docked_mode", config.docked ? 1 : 0);
    return out.str();
}

void WriteCoreConfig(const CoreConfig& config, const fs::path& destination) {
    const std::string text = RenderCoreConfig(config);
    std::error_code error;
    if (destination.has_parent_path()) {
        fs::create_directories(destination.parent_path(), error);
        if (error) throw ConfigError("cannot create " + destination.parent_path().string() + ": " + error.message());
    }
    const fs::path temporary = destination.string() + ".tmp";
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream) throw ConfigError("cannot write " + temporary.string());
        stream << text;
        stream.flush();
        if (!stream) throw ConfigError("write failed for " + temporary.string());
    }
    fs::rename(temporary, destination, error);
    if (error) throw ConfigError("cannot replace " + destination.string() + ": " + error.message());
}

}  // namespace playswitch2
