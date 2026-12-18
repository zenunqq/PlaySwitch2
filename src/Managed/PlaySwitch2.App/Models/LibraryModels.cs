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
