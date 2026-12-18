using PlaySwitch2.Interop;
using PlaySwitch2.Models;

namespace PlaySwitch2.Services;

public sealed class NativeException(string message) : Exception(message);

public sealed class NativeGameLibrary : IDisposable
{
    private IntPtr _handle;
    private readonly string _root;

    public NativeGameLibrary(string gameFilesRoot)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(gameFilesRoot);
        _root = gameFilesRoot;
        _handle = NativeMethods.LibraryOpen(gameFilesRoot);
        if (_handle == IntPtr.Zero)
        {
            throw new NativeException($"Cannot open library: {NativeMethods.ReadLastError()}");
        }
    }

    public string Root => _root;

    public void Rescan()
    {
        ThrowIfDisposed();
        if (NativeMethods.LibraryRescan(_handle) != NativeMethods.StatusOk)
        {
            throw new NativeException($"Rescan failed: {NativeMethods.ReadLastError()}");
        }
    }

    public IReadOnlyList<GameRecord> GetGames()
    {
        ThrowIfDisposed();
        var count = NativeMethods.LibraryCount(_handle);
        var games = new List<GameRecord>((int)count);
        for (uint index = 0; index < count; index++)
        {
            if (NativeMethods.LibraryGet(_handle, index, out var info) != NativeMethods.StatusOk)
            {
                throw new NativeException($"Cannot read game {index}: {NativeMethods.ReadLastError()}");
            }

            games.Add(new GameRecord(
                NativeMethods.ReadString(info.TitleId),
                NativeMethods.ReadString(info.DisplayName),
                NativeMethods.ReadString(info.FilePath),
                (GameFormat)info.Format,
                info.SizeBytes,
                (int)info.UpdateCount,
                (int)info.DlcCount));
        }

        return games;
    }

    public SetupReport InspectSetup()
    {
        ThrowIfDisposed();
        if (NativeMethods.LibrarySetup(_handle, out var info) != NativeMethods.StatusOk)
        {
            throw new NativeException($"Setup check failed: {NativeMethods.ReadLastError()}");
        }

        return new SetupReport((int)info.KeyFiles, (int)info.FirmwareFiles, (int)info.GameFiles);
    }

    public IReadOnlyList<ModRecord> GetMods(string titleId)
    {
        ThrowIfDisposed();
        var mods = NativeMethods.ModsOpen(_root, titleId);
        if (mods == IntPtr.Zero)
        {
            throw new NativeException($"Cannot list mods: {NativeMethods.ReadLastError()}");
        }

        try
        {
            var count = NativeMethods.ModsCount(mods);
            var records = new List<ModRecord>((int)count);
            for (uint index = 0; index < count; index++)
            {
                if (NativeMethods.ModsGet(mods, index, out var info) != NativeMethods.StatusOk)
                {
                    throw new NativeException($"Cannot read mod {index}: {NativeMethods.ReadLastError()}");
                }

                records.Add(new ModRecord(
                    NativeMethods.ReadString(info.Name),
                    NativeMethods.ReadString(info.Directory),
                    info.HasExefs != 0,
                    info.HasRomfs != 0,
                    info.HasCheats != 0));
            }

            return records;
        }
        finally
        {
            NativeMethods.ModsClose(mods);
        }
    }

    public void Dispose()
    {
        if (_handle != IntPtr.Zero)
        {
            NativeMethods.LibraryClose(_handle);
            _handle = IntPtr.Zero;
        }
    }

    private void ThrowIfDisposed() => ObjectDisposedException.ThrowIf(_handle == IntPtr.Zero, this);
}
