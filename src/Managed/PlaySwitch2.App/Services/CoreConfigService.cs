using PlaySwitch2.Interop;
using PlaySwitch2.Models;

namespace PlaySwitch2.Services;

public sealed class CoreConfigService(string configDirectory)
{
    public string PathFor(string titleId) => Path.Combine(configDirectory, $"{titleId.ToUpperInvariant()}.ini");

    public string Write(string titleId, VideoSettings video, PerformanceSettings performance, bool docked = false)
    {
        var destination = PathFor(titleId);
        var info = new NativeMethods.CoreConfigInfo
        {
            Backend = (video.Renderer ?? Renderer.Vulkan) == Renderer.Vulkan ? 1 : 0,
            ResolutionScale = video.ResolutionScale ?? 1.0,
            Filter = MapFilter(video.Filter ?? UpscalingFilter.Bilinear),
            AsyncShaders = Flag(performance.AsyncShaders),
            GpuAccuracy = performance.FastGpu == true ? 0 : 1,
            CpuAccuracy = performance.UnsafeCpu == true ? 2 : 0,
            DmaAccuracy = performance.UnsafeDma == true ? 1 : 0,
            ReactiveFlushing = performance.ReactiveFlushing ?? true ? 1 : 0,
            Docked = docked ? 1 : 0
        };

        var status = NativeMethods.ConfigWrite(in info, destination);
        if (status != NativeMethods.StatusOk)
        {
            throw new NativeException($"Cannot write core config: {NativeMethods.ReadLastError()}");
        }

        return destination;
    }

    private static int Flag(bool? value) => value == true ? 1 : 0;

    private static int MapFilter(UpscalingFilter filter) => filter switch
    {
        UpscalingFilter.Nearest => 0,
        UpscalingFilter.Bilinear => 1,
        UpscalingFilter.Bicubic => 2,
        UpscalingFilter.Fsr => 6,
        _ => throw new ArgumentOutOfRangeException(nameof(filter), filter, "Unsupported filter.")
    };
}
