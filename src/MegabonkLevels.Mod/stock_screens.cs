using System.Linq;
using System.Text.Json.Nodes;

namespace MegabonkLevels;

// What the game's own UI objects report at one moment; the reader fills it, StockScreens names it.
public readonly record struct StockScreenSignals
{
    public bool Loading { get; init; }
    public bool FadeTransition { get; init; }
    public bool MenuAnimating { get; init; }
    public bool InMainMenuScene { get; init; }
    public bool MenuRoot { get; init; }
    public bool CharactersRoot { get; init; }
    public bool MapsRoot { get; init; }
    public bool ShopRoot { get; init; }
    public bool UnlocksRoot { get; init; }
    public bool LogsRoot { get; init; }
    public bool SettingsRoot { get; init; }
    public bool CreditsRoot { get; init; }
    public bool QuestsRoot { get; init; }
    public bool LeaderboardsRoot { get; init; }
    public bool PurchasePopup { get; init; }
    public bool PlayerPresent { get; init; }
    public bool DeathWindow { get; init; }
    public bool StatsWindow { get; init; }
    public bool VictoryOpen { get; init; }
    public bool LevelupOpen { get; init; }
    public bool EncounterOpen { get; init; }
    public bool PauseOpen { get; init; }
}

// Screen and Window are "unknown" when the signals match no known combination; Window is null when nothing is open over the screen.
public readonly record struct StockScreen(string Screen, string Window, bool Transitioning)
{
    public JsonObject ToJson() => new()
    {
        ["name"] = Screen,
        ["window"] = Window,
        ["transitioning"] = Transitioning,
    };
}

// Names the stock screen and the window over it; see "Stock screens" in docs/development.md.
public static class StockScreens
{
    public const string Unknown = "unknown";

    public static StockScreen Classify(StockScreenSignals s)
    {
        var transitioning = s.Loading || s.FadeTransition || s.MenuAnimating;
        if (s.Loading)
        {
            return new StockScreen("loading", null, true);
        }

        if (s.InMainMenuScene)
        {
            var (screen, window) = MenuScreen(s);
            return new StockScreen(screen, window, transitioning);
        }

        if (s.PlayerPresent)
        {
            var (screen, window) = RunScreen(s);
            return new StockScreen(screen, window, transitioning);
        }

        return new StockScreen(Unknown, null, transitioning);
    }

    private static (string Screen, string Window) MenuScreen(StockScreenSignals s)
    {
        if (s.CharactersRoot || s.MapsRoot)
        {
            if (s.CharactersRoot && s.MapsRoot)
            {
                return (Unknown, null);
            }

            return (s.CharactersRoot ? "character-select" : "map-select", null);
        }

        var windows = new[]
        {
            (s.ShopRoot, "shop"),
            (s.UnlocksRoot, "unlocks"),
            (s.LogsRoot, "logs"),
            (s.SettingsRoot, "settings"),
            (s.CreditsRoot, "credits"),
            (s.QuestsRoot, "quests"),
            (s.LeaderboardsRoot, "leaderboards"),
        }.Where(w => w.Item1).Select(w => w.Item2).ToList();

        if (windows.Count > 1)
        {
            return ("main-menu", Unknown);
        }

        if (windows.Count == 1)
        {
            return ("main-menu", s.PurchasePopup ? "item-purchased" : windows[0]);
        }

        return s.MenuRoot ? ("main-menu", s.PurchasePopup ? "item-purchased" : null) : (Unknown, null);
    }

    private static (string Screen, string Window) RunScreen(StockScreenSignals s)
    {
        if (s.StatsWindow || s.VictoryOpen)
        {
            return ("run-summary", null);
        }

        if (s.DeathWindow)
        {
            return ("death-screen", null);
        }

        var windows = new[]
        {
            (s.LevelupOpen, "level-up"),
            (s.EncounterOpen && !s.LevelupOpen, "encounter"),
            (s.PauseOpen, "pause"),
        }.Where(w => w.Item1).Select(w => w.Item2).ToList();

        return windows.Count switch
        {
            0 => ("in-run", null),
            1 => ("in-run", windows[0]),
            _ => ("in-run", Unknown),
        };
    }
}
