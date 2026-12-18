using PlaySwitch2.Interop;
using PlaySwitch2.Models;

namespace PlaySwitch2.Services;

public sealed class NativeException(string message) : Exception(message);

public sealed class NativeGameLibrary : IDisposable
{
    private readonly LibraryHandle _handle;

    public NativeGameLibrary(string gameFilesRoot)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(gameFilesRoot);
        VerifyNativeVersion();
        Root = gameFilesRoot;
        _handle = NativeMethods.LibraryOpen(gameFilesRoot);
        if (_handle.IsInvalid)
        {
            _handle.Dispose();
            throw new NativeException($"Cannot open library: {NativeMethods.ReadLastError()}");
        }
    }

    public string Root { get; }

    public void Rescan()
    {
        ThrowIfDisposed();
        ThrowIfFailed(NativeMethods.LibraryRescan(_handle), "Rescan failed");
    }

    public IReadOnlyList<GameRecord> GetGames()
    {
        ThrowIfDisposed();
        var count = NativeMethods.LibraryCount(_handle);
        var games = new List<GameRecord>(checked((int)count));
        for (uint index = 0; index < count; index++)
        {
            ThrowIfFailed(NativeMethods.LibraryGet(_handle, index, out var info), $"Cannot read game {index}");
            games.Add(new GameRecord(
                NativeMethods.ReadString(info.TitleId),
                NativeMethods.ReadString(info.DisplayName),
                NativeMethods.ReadString(info.FilePath),
                (GameFormat)info.Format,
                info.SizeBytes,
                checked((int)info.UpdateCount),
                checked((int)info.DlcCount)));
        }

        return games;
    }

    public SetupReport InspectSetup()
    {
        ThrowIfDisposed();
        ThrowIfFailed(NativeMethods.LibrarySetup(_handle, out var info), "Setup check failed");
        return new SetupReport(
            checked((int)info.KeyFiles),
            checked((int)info.FirmwareFiles),
            checked((int)info.GameFiles));
    }

    public IReadOnlyList<ModRecord> GetMods(string titleId)
    {
        ThrowIfDisposed();
        ArgumentException.ThrowIfNullOrWhiteSpace(titleId);
        using var mods = NativeMethods.ModsOpen(Root, titleId);
        if (mods.IsInvalid)
        {
            throw new NativeException($"Cannot list mods: {NativeMethods.ReadLastError()}");
        }

        var count = NativeMethods.ModsCount(mods);
        var records = new List<ModRecord>(checked((int)count));
        for (uint index = 0; index < count; index++)
        {
            ThrowIfFailed(NativeMethods.ModsGet(mods, index, out var info), $"Cannot read mod {index}");
            records.Add(new ModRecord(
                NativeMethods.ReadString(info.Name),
                NativeMethods.ReadString(info.Directory),
                info.HasExefs != 0,
                info.HasRomfs != 0,
                info.HasCheats != 0));
        }

        return records;
    }

    public void Dispose() => _handle.Dispose();

    private static void VerifyNativeVersion()
    {
        var version = NativeMethods.NativeVersion();
        if (version != NativeMethods.ExpectedNativeVersion)
        {
            throw new NativeException(
                $"Native library version {version} does not match expected {NativeMethods.ExpectedNativeVersion}.");
        }
    }

    private static void ThrowIfFailed(int status, string context)
    {
        if (status != NativeMethods.StatusOk)
        {
            throw new NativeException($"{context}: {NativeMethods.ReadLastError()}");
        }
    }

    private void ThrowIfDisposed() => ObjectDisposedException.ThrowIf(_handle.IsClosed, this);
}
