using System.Runtime.InteropServices;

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

    internal const int StatusOk = 0;

    [DllImport(Library, EntryPoint = "ps2_library_open", CallingConvention = CallingConvention.Cdecl)]
    internal static extern IntPtr LibraryOpen([MarshalAs(UnmanagedType.LPUTF8Str)] string gameFilesRoot);

    [DllImport(Library, EntryPoint = "ps2_library_close", CallingConvention = CallingConvention.Cdecl)]
    internal static extern void LibraryClose(IntPtr library);

    [DllImport(Library, EntryPoint = "ps2_library_rescan", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int LibraryRescan(IntPtr library);

    [DllImport(Library, EntryPoint = "ps2_library_count", CallingConvention = CallingConvention.Cdecl)]
    internal static extern uint LibraryCount(IntPtr library);

    [DllImport(Library, EntryPoint = "ps2_library_get", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int LibraryGet(IntPtr library, uint index, out GameInfo info);

    [DllImport(Library, EntryPoint = "ps2_library_setup", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int LibrarySetup(IntPtr library, out SetupInfo info);

    [DllImport(Library, EntryPoint = "ps2_mods_open", CallingConvention = CallingConvention.Cdecl)]
    internal static extern IntPtr ModsOpen(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string gameFilesRoot,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string titleId);

    [DllImport(Library, EntryPoint = "ps2_mods_close", CallingConvention = CallingConvention.Cdecl)]
    internal static extern void ModsClose(IntPtr mods);

    [DllImport(Library, EntryPoint = "ps2_mods_count", CallingConvention = CallingConvention.Cdecl)]
    internal static extern uint ModsCount(IntPtr mods);

    [DllImport(Library, EntryPoint = "ps2_mods_get", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int ModsGet(IntPtr mods, uint index, out ModInfo info);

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

    [DllImport(Library, EntryPoint = "ps2_last_error", CallingConvention = CallingConvention.Cdecl)]
    internal static extern IntPtr LastError();

    internal static string ReadString(IntPtr pointer) =>
        pointer == IntPtr.Zero ? string.Empty : Marshal.PtrToStringUTF8(pointer) ?? string.Empty;

    internal static string ReadLastError() => ReadString(LastError());
}
