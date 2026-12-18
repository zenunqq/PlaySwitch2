using System.Text;
using PlaySwitch2.Interop;

namespace PlaySwitch2.Services;

public sealed class SaveService(string gameFilesRoot, string appDataRoot)
{
    private const int PathBufferSize = 4096;

    public string Export(string titleId, string liveSaveDirectory)
    {
        var buffer = new byte[PathBufferSize];
        var status = NativeMethods.SaveExport(
            gameFilesRoot, appDataRoot, titleId, liveSaveDirectory, buffer, (nuint)buffer.Length);
        if (status != NativeMethods.StatusOk)
        {
            throw new NativeException($"Save export failed: {NativeMethods.ReadLastError()}");
        }

        return DecodeUtf8(buffer);
    }

    public string? Import(string titleId, string liveSaveDirectory)
    {
        var buffer = new byte[PathBufferSize];
        var status = NativeMethods.SaveImport(
            gameFilesRoot, appDataRoot, titleId, liveSaveDirectory, buffer, (nuint)buffer.Length);
        if (status != NativeMethods.StatusOk)
        {
            throw new NativeException($"Save import failed: {NativeMethods.ReadLastError()}");
        }

        var backup = DecodeUtf8(buffer);
        return backup.Length == 0 ? null : backup;
    }

    private static string DecodeUtf8(byte[] buffer)
    {
        var length = Array.IndexOf(buffer, (byte)0);
        return Encoding.UTF8.GetString(buffer, 0, length < 0 ? buffer.Length : length);
    }
}
