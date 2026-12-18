using PlaySwitch2.Interop;
using PlaySwitch2.Models;

namespace PlaySwitch2.Services;

public sealed class EmulatorSessionService : IDisposable
{
    private readonly SessionHandle _handle;

    private EmulatorSessionService(SessionHandle handle) => _handle = handle;

    public static EmulatorSessionService Start(
        string coreExecutable,
        string gameFile,
        string? configFile = null,
        bool fullscreen = false,
        int? userIndex = null)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(coreExecutable);
        ArgumentException.ThrowIfNullOrWhiteSpace(gameFile);
        if (userIndex is < 0 or > 7)
        {
            throw new ArgumentOutOfRangeException(nameof(userIndex), "User index must be between 0 and 7.");
        }

        var handle = NativeMethods.SessionStart(
            coreExecutable, gameFile, configFile, fullscreen ? 1 : 0, userIndex ?? -1);
        if (handle.IsInvalid)
        {
            handle.Dispose();
            throw new NativeException($"Cannot start emulator: {NativeMethods.ReadLastError()}");
        }

        return new EmulatorSessionService(handle);
    }

    public SessionStatus Poll()
    {
        Check(NativeMethods.SessionPoll(_handle, out var status), "Poll failed");
        return Convert(status);
    }

    public Task<SessionStatus> WaitForExitAsync(CancellationToken cancellationToken = default) =>
        Task.Run(async () =>
        {
            while (true)
            {
                cancellationToken.ThrowIfCancellationRequested();
                var status = Poll();
                if (!status.IsRunning)
                {
                    return status;
                }

                await Task.Delay(100, cancellationToken);
            }
        }, cancellationToken);

    public SessionStatus Stop(TimeSpan gracePeriod)
    {
        var milliseconds = (uint)Math.Clamp(gracePeriod.TotalMilliseconds, 0, uint.MaxValue);
        Check(NativeMethods.SessionStop(_handle, milliseconds, out var status), "Stop failed");
        return Convert(status);
    }

    public void Dispose() => _handle.Dispose();

    private static void Check(int status, string context)
    {
        if (status != NativeMethods.StatusOk)
        {
            throw new NativeException($"{context}: {NativeMethods.ReadLastError()}");
        }
    }

    private static SessionStatus Convert(NativeMethods.SessionStatusInfo info) =>
        new((SessionState)info.State, info.ExitCode, info.SignalNumber);
}
