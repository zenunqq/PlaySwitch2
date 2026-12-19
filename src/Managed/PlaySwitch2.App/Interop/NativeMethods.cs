using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;

namespace PlaySwitch2.Interop;

internal static class NativeMethods
{
    private const string Library = "playswitch2native";

    [StructLayout(LayoutKind.Sequential)]
    internal struct GameInfo
    {
        public IntPtr TitleId;
        public IntPtr DisplayName;
        public IntPtr FilePath;
        public int Format;
        public ulong SizeBytes;
        public uint UpdateCount;
        public uint DlcCount;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct SetupInfo
    {
        public uint KeyFiles;
        public uint FirmwareFiles;
        public uint GameFiles;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct ModInfo
    {
        public IntPtr Name;
        public IntPtr Directory;
        public int HasExefs;
        public int HasRomfs;
        public int HasCheats;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct SessionStatusInfo
    {
        public int State;
        public int ExitCode;
        public int SignalNumber;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct CoreConfigInfo
    {
        public int Backend;
        public double ResolutionScale;
        public int Filter;
        public int AsyncShaders;
        public int GpuAccuracy;
        public int CpuAccuracy;
        public int DmaAccuracy;
        public int ReactiveFlushing;
        public int Docked;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct TrimResultInfo
    {
        public ulong FilesRemoved;
        public ulong BytesRemoved;
        public ulong BytesRemaining;
    }

    internal const int StatusOk = 0;
    internal const int UpdateUpToDate = 0;
    internal const int UpdateAvailable = 1;
    internal const int UpdateBadInstalled = 2;
    internal const int UpdateBadAvailable = 3;
    internal const uint ExpectedNativeVersion = 1;

    [DllImport(Library, EntryPoint = "ps2_native_version", CallingConvention = CallingConvention.Cdecl)]
    internal static extern uint NativeVersion();

    [DllImport(Library, EntryPoint = "ps2_library_open", CallingConvention = CallingConvention.Cdecl)]
    internal static extern LibraryHandle LibraryOpen([MarshalAs(UnmanagedType.LPUTF8Str)] string gameFilesRoot);

    [DllImport(Library, EntryPoint = "ps2_library_close", CallingConvention = CallingConvention.Cdecl)]
    internal static extern void LibraryClose(IntPtr library);

    [DllImport(Library, EntryPoint = "ps2_library_rescan", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int LibraryRescan(LibraryHandle library);

    [DllImport(Library, EntryPoint = "ps2_library_count", CallingConvention = CallingConvention.Cdecl)]
    internal static extern uint LibraryCount(LibraryHandle library);

    [DllImport(Library, EntryPoint = "ps2_library_get", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int LibraryGet(LibraryHandle library, uint index, out GameInfo info);

    [DllImport(Library, EntryPoint = "ps2_library_setup", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int LibrarySetup(LibraryHandle library, out SetupInfo info);

    [DllImport(Library, EntryPoint = "ps2_mods_open", CallingConvention = CallingConvention.Cdecl)]
    internal static extern ModsHandle ModsOpen(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string gameFilesRoot,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string titleId);

    [DllImport(Library, EntryPoint = "ps2_mods_close", CallingConvention = CallingConvention.Cdecl)]
    internal static extern void ModsClose(IntPtr mods);

    [DllImport(Library, EntryPoint = "ps2_mods_count", CallingConvention = CallingConvention.Cdecl)]
    internal static extern uint ModsCount(ModsHandle mods);

    [DllImport(Library, EntryPoint = "ps2_mods_get", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int ModsGet(ModsHandle mods, uint index, out ModInfo info);

    [DllImport(Library, EntryPoint = "ps2_save_export", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int SaveExport(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string gameFilesRoot,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string appDataRoot,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string titleId,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string liveSaveDirectory,
        byte[] outPath,
        nuint outCapacity);

    [DllImport(Library, EntryPoint = "ps2_save_import", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int SaveImport(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string gameFilesRoot,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string appDataRoot,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string titleId,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string liveSaveDirectory,
        byte[] outBackupPath,
        nuint outCapacity);

    [DllImport(Library, EntryPoint = "ps2_session_start", CallingConvention = CallingConvention.Cdecl)]
    internal static extern SessionHandle SessionStart(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string coreExecutable,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string gameFile,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string? configFile,
        int fullscreen,
        int userIndex);

    [DllImport(Library, EntryPoint = "ps2_session_poll", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int SessionPoll(SessionHandle session, out SessionStatusInfo status);

    [DllImport(Library, EntryPoint = "ps2_session_wait", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int SessionWait(SessionHandle session, uint timeoutMs, out SessionStatusInfo status);

    [DllImport(Library, EntryPoint = "ps2_session_stop", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int SessionStop(SessionHandle session, uint graceMs, out SessionStatusInfo status);

    [DllImport(Library, EntryPoint = "ps2_session_close", CallingConvention = CallingConvention.Cdecl)]
    internal static extern void SessionClose(IntPtr session);

    [DllImport(Library, EntryPoint = "ps2_config_write", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int ConfigWrite(
        in CoreConfigInfo config,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string destination);

    [DllImport(Library, EntryPoint = "ps2_mapping_default", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int MappingDefault([Out] int[] pads, nuint count);

    [DllImport(Library, EntryPoint = "ps2_mapping_assign", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int MappingAssign([In, Out] int[] pads, nuint count, int gameButton, int padButton);

    [DllImport(Library, EntryPoint = "ps2_mapping_validate", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int MappingValidate([In] int[] pads, nuint count);

    [DllImport(Library, EntryPoint = "ps2_mapping_serialize", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int MappingSerialize([In] int[] pads, nuint count, byte[] outText, nuint outCapacity);

    [DllImport(Library, EntryPoint = "ps2_mapping_parse", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int MappingParse(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string text,
        [Out] int[] pads,
        nuint count);

    [DllImport(Library, EntryPoint = "ps2_update_decide", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int UpdateDecide(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string installed,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string available);

    [DllImport(Library, EntryPoint = "ps2_cache_trim", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int CacheTrim(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string directory,
        ulong budgetBytes,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string? extension,
        out TrimResultInfo result);

    [DllImport(Library, EntryPoint = "ps2_last_error", CallingConvention = CallingConvention.Cdecl)]
    internal static extern IntPtr LastError();

    internal static string ReadString(IntPtr pointer) =>
        pointer == IntPtr.Zero ? string.Empty : Marshal.PtrToStringUTF8(pointer) ?? string.Empty;

    internal static string ReadLastError() => ReadString(LastError());
}

internal sealed class LibraryHandle : SafeHandleZeroOrMinusOneIsInvalid
{
    private LibraryHandle() : base(ownsHandle: true)
    {
    }

    protected override bool ReleaseHandle()
    {
        NativeMethods.LibraryClose(handle);
        return true;
    }
}

internal sealed class ModsHandle : SafeHandleZeroOrMinusOneIsInvalid
{
    private ModsHandle() : base(ownsHandle: true)
    {
    }

    protected override bool ReleaseHandle()
    {
        NativeMethods.ModsClose(handle);
        return true;
    }
}

internal sealed class SessionHandle : SafeHandleZeroOrMinusOneIsInvalid
{
    private SessionHandle() : base(ownsHandle: true)
    {
    }

    protected override bool ReleaseHandle()
    {
        NativeMethods.SessionClose(handle);
        return true;
    }
}
