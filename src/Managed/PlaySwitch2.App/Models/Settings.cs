using System.Text.Json.Serialization;

namespace PlaySwitch2.Models;

public enum Renderer
{
    Vulkan,
    OpenGl
}

public enum UpscalingFilter
{
    Bilinear,
    Fsr,
    Bicubic,
    Nearest
}

public sealed class PerformanceSettings
{
    [JsonPropertyName("block_list")] public bool? CompileAhead { get; set; }
    [JsonPropertyName("async_shaders")] public bool? AsyncShaders { get; set; }
    [JsonPropertyName("fast_gpu")] public bool? FastGpu { get; set; }
    [JsonPropertyName("unsafe_cpu")] public bool? UnsafeCpu { get; set; }
    [JsonPropertyName("unsafe_dma")] public bool? UnsafeDma { get; set; }
    [JsonPropertyName("reactive_flushing")] public bool? ReactiveFlushing { get; set; }
    [JsonPropertyName("skip_invalidation")] public bool? SkipInvalidation { get; set; }

    public static PerformanceSettings Defaults() => new()
    {
        CompileAhead = false,
        AsyncShaders = false,
        FastGpu = false,
        UnsafeCpu = false,
        UnsafeDma = false,
        ReactiveFlushing = true,
        SkipInvalidation = false
    };

    public PerformanceSettings MergedOver(PerformanceSettings baseline) => new()
    {
        CompileAhead = CompileAhead ?? baseline.CompileAhead,
        AsyncShaders = AsyncShaders ?? baseline.AsyncShaders,
        FastGpu = FastGpu ?? baseline.FastGpu,
        UnsafeCpu = UnsafeCpu ?? baseline.UnsafeCpu,
        UnsafeDma = UnsafeDma ?? baseline.UnsafeDma,
        ReactiveFlushing = ReactiveFlushing ?? baseline.ReactiveFlushing,
        SkipInvalidation = SkipInvalidation ?? baseline.SkipInvalidation
    };
}

public sealed class VideoSettings
{
    [JsonPropertyName("renderer")] public Renderer? Renderer { get; set; }
    [JsonPropertyName("resolution_scale")] public double? ResolutionScale { get; set; }
    [JsonPropertyName("filter")] public UpscalingFilter? Filter { get; set; }
    [JsonPropertyName("refresh_rate")] public int? RefreshRate { get; set; }

    public static VideoSettings Defaults() => new()
    {
        Renderer = Models.Renderer.Vulkan,
        ResolutionScale = 1.0,
        Filter = UpscalingFilter.Bilinear,
        RefreshRate = 60
    };

    public VideoSettings MergedOver(VideoSettings baseline) => new()
    {
        Renderer = Renderer ?? baseline.Renderer,
        ResolutionScale = ResolutionScale ?? baseline.ResolutionScale,
        Filter = Filter ?? baseline.Filter,
        RefreshRate = RefreshRate ?? baseline.RefreshRate
    };
}

public sealed class GameOverrides
{
    [JsonPropertyName("video")] public VideoSettings Video { get; set; } = new();
    [JsonPropertyName("performance")] public PerformanceSettings Performance { get; set; } = new();
    [JsonPropertyName("disabled_mods")] public List<string> DisabledMods { get; set; } = new();
}

public sealed class Profile
{
    [JsonPropertyName("id")] public string Id { get; set; } = Guid.NewGuid().ToString("N").ToUpperInvariant();
    [JsonPropertyName("name")] public string Name { get; set; } = "Player 1";
    [JsonPropertyName("video")] public VideoSettings Video { get; set; } = VideoSettings.Defaults();
    [JsonPropertyName("performance")] public PerformanceSettings Performance { get; set; } = PerformanceSettings.Defaults();
    [JsonPropertyName("button_mapping")] public string? ButtonMapping { get; set; }
    [JsonPropertyName("games")] public Dictionary<string, GameOverrides> Games { get; set; } = new();
    [JsonPropertyName("recent")] public List<string> RecentlyPlayed { get; set; } = new();
}

public sealed class AppSettings
{
    public const int MaxProfiles = 8;

    [JsonPropertyName("version")] public int Version { get; set; } = 1;
    [JsonPropertyName("core_executable")] public string CoreExecutable { get; set; } = "/data/playswitch2/core/yuzu-cmd";
    [JsonPropertyName("installed_version")] public string InstalledVersion { get; set; } = "01.000.000";
    [JsonPropertyName("update_feed_url")] public string UpdateFeedUrl { get; set; } = string.Empty;
    [JsonPropertyName("cache_budget_bytes")] public ulong CacheBudgetBytes { get; set; } = 64UL * 1024 * 1024;
    [JsonPropertyName("game_files_root")] public string GameFilesRoot { get; set; } = "/data/playswitch2";
    [JsonPropertyName("active_profile")] public string ActiveProfileId { get; set; } = string.Empty;
    [JsonPropertyName("profiles")] public List<Profile> Profiles { get; set; } = new();
}
