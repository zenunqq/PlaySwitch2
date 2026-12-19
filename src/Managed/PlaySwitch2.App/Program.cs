using PlaySwitch2.Services;

var appDataRoot = Environment.GetEnvironmentVariable("PLAYSWITCH2_DATA") ?? "/data/playswitch2";
var store = new SettingsStore(Path.Combine(appDataRoot, "config", "playswitch2.json"));
var settings = await store.LoadAsync();
var profiles = new ProfileManager(settings);

var gameFilesRoot = Environment.GetEnvironmentVariable("PLAYSWITCH2_GAMES") ?? settings.GameFilesRoot;
var command = args.Length > 0 ? args[0].ToLowerInvariant() : "list";

try
{
    using var library = new NativeGameLibrary(gameFilesRoot);

    switch (command)
    {
        case "setup":
        {
            var report = library.InspectSetup();
            Console.WriteLine($"keys={report.KeyFiles} firmware={report.FirmwareFiles} games={report.GameFiles} ready={report.IsReady}");
            break;
        }
        case "list":
        {
            foreach (var game in library.GetGames())
            {
                Console.WriteLine($"{game.TitleId,-16}  {game.Format,-3}  {game.DisplayName}  (updates {game.UpdateCount}, dlc {game.DlcCount})");
            }

            break;
        }
        case "mods" when args.Length > 1:
        {
            foreach (var mod in library.GetMods(args[1]))
            {
                var state = profiles.IsModEnabled(args[1], mod.Name) ? "on " : "off";
                Console.WriteLine($"{state}  {mod.Name}  exefs={mod.HasExefs} romfs={mod.HasRomfs} cheats={mod.HasCheats}");
            }

            break;
        }
        case "export" when args.Length > 2:
        {
            var saves = new SaveService(gameFilesRoot, appDataRoot);
            Console.WriteLine(saves.Export(args[1], args[2]));
            break;
        }
        case "import" when args.Length > 2:
        {
            var saves = new SaveService(gameFilesRoot, appDataRoot);
            var backup = saves.Import(args[1], args[2]);
            Console.WriteLine(backup is null ? "imported (nothing to back up)" : $"imported, previous save backed up to {backup}");
            break;
        }
        case "update":
        {
            using var http = new HttpClient { Timeout = TimeSpan.FromSeconds(10) };
            var report = await new UpdateChecker(http, settings.UpdateFeedUrl, settings.InstalledVersion).CheckAsync();
            Console.WriteLine(report.State == UpdateState.Available
                ? $"update available: {report.AvailableVersion} ({report.ReleaseName}) {report.Page}"
                : report.State.ToString());
            break;
        }
        case "trim-cache" when args.Length > 1:
        {
            var trimmed = new CacheService().Trim(args[1], settings.CacheBudgetBytes);
            Console.WriteLine($"removed {trimmed.FilesRemoved} files ({trimmed.BytesRemoved} bytes), {trimmed.BytesRemaining} bytes remain");
            break;
        }
        case "buttons":
        {
            var mapping = ButtonMappingService.ParseOrDefault(profiles.Active.ButtonMapping);
            if (args.Length == 3)
            {
                if (!Enum.TryParse<GameButton>(args[1], ignoreCase: true, out var gameButton) ||
                    !Enum.TryParse<PadButton>(args[2], ignoreCase: true, out var padButton))
                {
                    Console.Error.WriteLine("Unknown button name.");
                    return 2;
                }

                mapping = mapping.Assign(gameButton, padButton);
                profiles.Active.ButtonMapping = mapping.Serialize();
            }

            Console.WriteLine(mapping.Serialize().Replace(';', '\n'));
            break;
        }
        case "launch" when args.Length > 1:
        {
            var game = library.GetGames().FirstOrDefault(candidate =>
                string.Equals(candidate.TitleId, args[1], StringComparison.OrdinalIgnoreCase) ||
                string.Equals(candidate.FilePath, args[1], StringComparison.Ordinal));
            if (game is null)
            {
                Console.Error.WriteLine($"No game matches '{args[1]}'.");
                return 1;
            }

            var (video, performance) = profiles.Effective(game.TitleId);
            var configPath = new CoreConfigService(Path.Combine(appDataRoot, "config", "core"))
                .Write(game.TitleId, video, performance);

            using var session = EmulatorSessionService.Start(
                settings.CoreExecutable,
                game.FilePath,
                configPath,
                fullscreen: true,
                userIndex: 0);
            profiles.RecordPlayed(game.TitleId);
            await store.SaveAsync(settings);

            using var cancellation = new CancellationTokenSource();
            Console.CancelKeyPress += (_, eventArgs) =>
            {
                eventArgs.Cancel = true;
                cancellation.Cancel();
            };

            try
            {
                var final = await session.WaitForExitAsync(cancellation.Token);
                Console.WriteLine($"core finished: {final.State} exit={final.ExitCode} signal={final.SignalNumber}");
                return final.ExitCode;
            }
            catch (OperationCanceledException)
            {
                var final = session.Stop(TimeSpan.FromSeconds(5));
                Console.WriteLine($"core stopped: {final.State}");
                return 130;
            }
        }
        default:
            Console.Error.WriteLine("usage: PlaySwitch2 [list | setup | mods <titleId> | export <titleId> <saveDir> | import <titleId> <saveDir> | launch <titleId|file> | buttons [<gameButton> <padButton>] | update | trim-cache <dir>]");
            return 2;
    }

    await store.SaveAsync(settings);
    return 0;
}
catch (NativeException error)
{
    Console.Error.WriteLine(error.Message);
    return 1;
}
