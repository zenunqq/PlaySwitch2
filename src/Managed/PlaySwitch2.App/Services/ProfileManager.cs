using PlaySwitch2.Models;

namespace PlaySwitch2.Services;

public sealed class ProfileManager(AppSettings settings)
{
    private const int RecentLimit = 12;

    public Profile Active => settings.Profiles.First(profile => profile.Id == settings.ActiveProfileId);

    public Profile Create(string name)
    {
        if (settings.Profiles.Count >= AppSettings.MaxProfiles)
        {
            throw new InvalidOperationException($"At most {AppSettings.MaxProfiles} profiles are supported.");
        }

        ArgumentException.ThrowIfNullOrWhiteSpace(name);
        var source = Active;
        var profile = new Profile
        {
            Name = name.Trim(),
            Video = source.Video.MergedOver(VideoSettings.Defaults()),
            Performance = source.Performance.MergedOver(PerformanceSettings.Defaults())
        };
        settings.Profiles.Add(profile);
        return profile;
    }

    public void Select(string profileId)
    {
        if (settings.Profiles.All(profile => profile.Id != profileId))
        {
            throw new KeyNotFoundException($"No profile with id {profileId}.");
        }

        settings.ActiveProfileId = profileId;
    }

    public void Remove(string profileId)
    {
        if (settings.Profiles.Count == 1)
        {
            throw new InvalidOperationException("The last profile cannot be removed.");
        }

        settings.Profiles.RemoveAll(profile => profile.Id == profileId);
        if (settings.ActiveProfileId == profileId)
        {
            settings.ActiveProfileId = settings.Profiles[0].Id;
        }
    }

    public (VideoSettings Video, PerformanceSettings Performance) Effective(string titleId)
    {
        var profile = Active;
        var video = profile.Video.MergedOver(VideoSettings.Defaults());
        var performance = profile.Performance.MergedOver(PerformanceSettings.Defaults());
        if (profile.Games.TryGetValue(titleId, out var overrides))
        {
            video = overrides.Video.MergedOver(video);
            performance = overrides.Performance.MergedOver(performance);
        }

        return (video, performance);
    }

    public void RecordPlayed(string titleId)
    {
        var recent = Active.RecentlyPlayed;
        recent.RemoveAll(existing => string.Equals(existing, titleId, StringComparison.OrdinalIgnoreCase));
        recent.Insert(0, titleId);
        if (recent.Count > RecentLimit)
        {
            recent.RemoveRange(RecentLimit, recent.Count - RecentLimit);
        }
    }

    public bool IsModEnabled(string titleId, string modName) =>
        !Active.Games.TryGetValue(titleId, out var overrides) ||
        !overrides.DisabledMods.Contains(modName, StringComparer.OrdinalIgnoreCase);

    public void SetModEnabled(string titleId, string modName, bool enabled)
    {
        if (!Active.Games.TryGetValue(titleId, out var overrides))
        {
            overrides = new GameOverrides();
            Active.Games[titleId] = overrides;
        }

        overrides.DisabledMods.RemoveAll(existing => string.Equals(existing, modName, StringComparison.OrdinalIgnoreCase));
        if (!enabled)
        {
            overrides.DisabledMods.Add(modName);
        }
    }
}
