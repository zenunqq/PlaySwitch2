using PlaySwitch2.Interop;
using PlaySwitch2.Models;

namespace PlaySwitch2.Services;

public sealed class CacheService
{
    public CacheTrimReport Trim(string directory, ulong budgetBytes, string extension = ".bin")
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(directory);
        var status = NativeMethods.CacheTrim(directory, budgetBytes, extension, out var result);
        if (status != NativeMethods.StatusOk)
        {
            throw new NativeException($"Cache trim failed: {NativeMethods.ReadLastError()}");
        }

        return new CacheTrimReport(result.FilesRemoved, result.BytesRemoved, result.BytesRemaining);
    }
}
