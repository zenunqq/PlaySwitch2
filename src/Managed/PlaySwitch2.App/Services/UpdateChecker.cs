using System.Net.Http.Json;
using System.Text.Json.Serialization;
using PlaySwitch2.Interop;
using PlaySwitch2.Models;

namespace PlaySwitch2.Services;

public sealed class UpdateChecker(HttpClient client, string feedUrl, string installedVersion)
{
    private sealed class Feed
    {
        [JsonPropertyName("content_version")] public string? ContentVersion { get; set; }
        [JsonPropertyName("version")] public string? Version { get; set; }
        [JsonPropertyName("page")] public string? Page { get; set; }
    }

    public async Task<UpdateReport> CheckAsync(CancellationToken cancellationToken = default)
    {
        if (string.IsNullOrWhiteSpace(feedUrl))
        {
            return new UpdateReport(UpdateState.Disabled, null, null, null);
        }

        if (!Uri.TryCreate(feedUrl, UriKind.Absolute, out var uri) || uri.Scheme != Uri.UriSchemeHttps)
        {
            throw new ArgumentException("The update feed must be an absolute https URL.", nameof(feedUrl));
        }

        Feed? feed;
        try
        {
            feed = await client.GetFromJsonAsync<Feed>(uri, cancellationToken);
        }
        catch (Exception error) when (error is HttpRequestException or System.Text.Json.JsonException)
        {
            return new UpdateReport(UpdateState.Unknown, null, null, null);
        }

        if (feed?.ContentVersion is null)
        {
            return new UpdateReport(UpdateState.Unknown, null, null, null);
        }

        var state = NativeMethods.UpdateDecide(installedVersion, feed.ContentVersion) switch
        {
            NativeMethods.UpdateAvailable => UpdateState.Available,
            NativeMethods.UpdateUpToDate => UpdateState.UpToDate,
            _ => UpdateState.Unknown
        };

        return new UpdateReport(state, feed.ContentVersion, feed.Version, feed.Page);
    }
}
