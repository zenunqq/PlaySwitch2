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
        default:
            Console.Error.WriteLine("usage: PlaySwitch2 [list | setup | mods <titleId> | export <titleId> <saveDir> | import <titleId> <saveDir>]");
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
