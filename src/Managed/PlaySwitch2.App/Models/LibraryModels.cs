namespace PlaySwitch2.Models;

public enum GameFormat
{
    Nsp = 0,
    Xci = 1
}

public sealed record GameRecord(
    string TitleId,
    string DisplayName,
    string FilePath,
    GameFormat Format,
    ulong SizeBytes,
    int UpdateCount,
    int DlcCount);

public sealed record SetupReport(int KeyFiles, int FirmwareFiles, int GameFiles)
{
    public bool IsReady => KeyFiles > 0 && FirmwareFiles > 0 && GameFiles > 0;
}

public sealed record ModRecord(
    string Name,
    string Directory,
    bool HasExefs,
    bool HasRomfs,
    bool HasCheats);

public enum SessionState
{
    NotStarted = 0,
    Running = 1,
    Exited = 2,
    Signaled = 3
}

public sealed record SessionStatus(SessionState State, int ExitCode, int SignalNumber)
{
    public bool IsRunning => State == SessionState.Running;
}

public enum UpdateState
{
    Disabled,
    UpToDate,
    Available,
    Unknown
}

public sealed record UpdateReport(UpdateState State, string? AvailableVersion, string? ReleaseName, string? Page);

public sealed record CacheTrimReport(ulong FilesRemoved, ulong BytesRemoved, ulong BytesRemaining);
