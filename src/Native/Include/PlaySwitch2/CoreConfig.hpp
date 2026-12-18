#pragma once

#include <filesystem>
#include <stdexcept>
#include <string>

namespace playswitch2 {

class ConfigError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

enum class RendererBackend : int { OpenGl = 0, Vulkan = 1 };

enum class ScalingFilter : int {
    Nearest = 0,
    Bilinear = 1,
    Bicubic = 2,
    Gaussian = 3,
    Lanczos = 4,
    ScaleForce = 5,
    Fsr = 6
};

enum class GpuAccuracy : int { Low = 0, High = 1 };
enum class CpuAccuracy : int { Auto = 0, Accurate = 1, Unsafe = 2 };
enum class DmaAccuracy : int { Default = 0, Unsafe = 1, Safe = 2 };

struct CoreConfig {
    RendererBackend backend{RendererBackend::Vulkan};
    double resolution_scale{1.0};
    ScalingFilter filter{ScalingFilter::Bilinear};
    bool async_shaders{false};
    GpuAccuracy gpu_accuracy{GpuAccuracy::High};
    CpuAccuracy cpu_accuracy{CpuAccuracy::Auto};
    DmaAccuracy dma_accuracy{DmaAccuracy::Default};
    bool reactive_flushing{true};
    bool docked{false};
};

int ResolutionSetupIndex(double scale);
std::string RenderCoreConfig(const CoreConfig& config);
void WriteCoreConfig(const CoreConfig& config, const std::filesystem::path& destination);

}  // namespace playswitch2
