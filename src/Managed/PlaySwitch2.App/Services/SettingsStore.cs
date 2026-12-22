using System.Text.Json;
using System.Text.Json.Serialization;
using PlaySwitch2.Models;

namespace PlaySwitch2.Services;

public sealed class SettingsStore(string settingsPath)
{
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        WriteIndented = true,
        DefaultIgnoreCondition = JsonIgnoreCondition.WhenWritingNull,
        Converters = { new JsonStringEnumConverter(JsonNamingPolicy.SnakeCaseLower) }
    };

    public string Path => settingsPath;

    public async Task<AppSettings> LoadAsync(CancellationToken cancellationToken = default)
    {
        if (!File.Exists(settingsPath))
        {
            return CreateDefault();
        }

        await using var stream = File.OpenRead(settingsPath);
        var settings = await JsonSerializer.DeserializeAsync<AppSettings>(stream, JsonOptions, cancellationToken)
                       ?? throw new InvalidDataException($"Settings file {settingsPath} is empty.");
        return Normalize(settings);
    }

    public async Task SaveAsync(AppSettings settings, CancellationToken cancellationToken = default)
    {
        var directory = System.IO.Path.GetDirectoryName(settingsPath);
        if (!string.IsNullOrEmpty(directory))
        {
            Directory.CreateDirectory(directory);
        }

        var temporaryPath = settingsPath + ".tmp";
        await using (var stream = File.Create(temporaryPath))
        {
            await JsonSerializer.SerializeAsync(stream, Normalize(settings), JsonOptions, cancellationToken);
        }

        File.Move(temporaryPath, settingsPath, overwrite: true);
    }

    public static AppSettings CreateDefault() => Normalize(new AppSettings());

    private static AppSettings Normalize(AppSettings settings)
    {
        settings.Profiles ??= new List<Profile>();
        settings.Profiles.RemoveAll(profile => profile is null);
        foreach (var profile in settings.Profiles)
        {
            profile.Video ??= VideoSettings.Defaults();
            profile.Performance ??= PerformanceSettings.Defaults();
            profile.Games ??= new Dictionary<string, GameOverrides>();
            profile.RecentlyPlayed ??= new List<string>();
        }

        if (settings.Profiles.Count == 0)
        {
            settings.Profiles.Add(new Profile());
        }

        if (settings.Profiles.Count > AppSettings.MaxProfiles)
        {
            settings.Profiles.RemoveRange(AppSettings.MaxProfiles, settings.Profiles.Count - AppSettings.MaxProfiles);
        }

        if (settings.Profiles.All(profile => profile.Id != settings.ActiveProfileId))
        {
            settings.ActiveProfileId = settings.Profiles[0].Id;
        }

        return settings;
    }
}
