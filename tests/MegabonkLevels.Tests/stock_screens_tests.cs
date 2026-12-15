using MegabonkLevels;
using Xunit;

namespace MegabonkLevels.Tests;

public class StockScreensTests
{
    private static readonly StockScreenSignals Menu = new() { InMainMenuScene = true, MenuRoot = true };
    private static readonly StockScreenSignals Run = new() { PlayerPresent = true };

    [Fact]
    public void MainMenuWithNoWindowIsMainMenu()
    {
        var screen = StockScreens.Classify(Menu);

        Assert.Equal("main-menu", screen.Screen);
        Assert.Null(screen.Window);
        Assert.False(screen.Transitioning);
    }

    [Theory]
    [InlineData("shop")]
    [InlineData("unlocks")]
    [InlineData("quests")]
    [InlineData("settings")]
    [InlineData("credits")]
    [InlineData("leaderboards")]
    [InlineData("logs")]
    public void OneOpenMenuWindowIsNamedOverTheMainMenu(string window)
    {
        var signals = window switch
        {
            "shop" => Menu with { ShopRoot = true },
            "unlocks" => Menu with { UnlocksRoot = true },
            "quests" => Menu with { QuestsRoot = true },
            "settings" => Menu with { SettingsRoot = true },
            "credits" => Menu with { CreditsRoot = true },
            "leaderboards" => Menu with { LeaderboardsRoot = true },
            _ => Menu with { LogsRoot = true },
        };

        var screen = StockScreens.Classify(signals);

        Assert.Equal("main-menu", screen.Screen);
        Assert.Equal(window, screen.Window);
    }

    [Fact]
    public void AWindowRootAloneStillMeansMainMenuBehindIt()
    {
        var screen = StockScreens.Classify(new StockScreenSignals { InMainMenuScene = true, ShopRoot = true });

        Assert.Equal("main-menu", screen.Screen);
        Assert.Equal("shop", screen.Window);
    }

    [Fact]
    public void PurchasePopupOverUnlocksIsTheTopWindow()
    {
        var screen = StockScreens.Classify(Menu with { UnlocksRoot = true, PurchasePopup = true });

        Assert.Equal("main-menu", screen.Screen);
        Assert.Equal("item-purchased", screen.Window);
    }

    [Fact]
    public void TwoMenuWindowsAtOnceAreUnknown()
    {
        var screen = StockScreens.Classify(Menu with { ShopRoot = true, UnlocksRoot = true });

        Assert.Equal("main-menu", screen.Screen);
        Assert.Equal("unknown", screen.Window);
    }

    [Fact]
    public void CharacterAndMapSelectionAreTopLevelScreens()
    {
        Assert.Equal("character-select", StockScreens.Classify(new StockScreenSignals { InMainMenuScene = true, CharactersRoot = true }).Screen);
        Assert.Equal("map-select", StockScreens.Classify(new StockScreenSignals { InMainMenuScene = true, MapsRoot = true }).Screen);
    }

    [Fact]
    public void CharacterAndMapRootsTogetherAreUnknown()
    {
        var screen = StockScreens.Classify(new StockScreenSignals { InMainMenuScene = true, CharactersRoot = true, MapsRoot = true });

        Assert.Equal("unknown", screen.Screen);
    }

    [Fact]
    public void MenuSceneWithNoRecognizedRootIsUnknown()
    {
        var screen = StockScreens.Classify(new StockScreenSignals { InMainMenuScene = true });

        Assert.Equal("unknown", screen.Screen);
        Assert.Null(screen.Window);
    }

    [Fact]
    public void NeitherMenuSceneNorRunIsUnknown()
    {
        var screen = StockScreens.Classify(new StockScreenSignals());

        Assert.Equal("unknown", screen.Screen);
    }

    [Fact]
    public void RunWithNoWindowIsInRun()
    {
        var screen = StockScreens.Classify(Run);

        Assert.Equal("in-run", screen.Screen);
        Assert.Null(screen.Window);
    }

    [Fact]
    public void RunWindowsAreNamedOverTheRun()
    {
        Assert.Equal("level-up", StockScreens.Classify(Run with { LevelupOpen = true }).Window);
        Assert.Equal("encounter", StockScreens.Classify(Run with { EncounterOpen = true }).Window);
        Assert.Equal("pause", StockScreens.Classify(Run with { PauseOpen = true }).Window);
    }

    [Fact]
    public void LevelupAlsoCountingAsAnEncounterIsStillLevelUp()
    {
        var screen = StockScreens.Classify(Run with { LevelupOpen = true, EncounterOpen = true });

        Assert.Equal("level-up", screen.Window);
    }

    [Fact]
    public void LevelupAndPauseTogetherAreUnknown()
    {
        var screen = StockScreens.Classify(Run with { LevelupOpen = true, PauseOpen = true });

        Assert.Equal("in-run", screen.Screen);
        Assert.Equal("unknown", screen.Window);
    }

    [Fact]
    public void DeathWindowIsDeathScreen()
    {
        var screen = StockScreens.Classify(Run with { DeathWindow = true });

        Assert.Equal("death-screen", screen.Screen);
        Assert.Null(screen.Window);
    }

    [Fact]
    public void StatsWindowIsRunSummary()
    {
        Assert.Equal("run-summary", StockScreens.Classify(Run with { StatsWindow = true }).Screen);
    }

    [Fact]
    public void VictoryWithoutStatsIsRunSummary()
    {
        Assert.Equal("run-summary", StockScreens.Classify(Run with { VictoryOpen = true }).Screen);
    }

    [Fact]
    public void SummaryWinsOverTheDeathWindowAfterItAppears()
    {
        var screen = StockScreens.Classify(Run with { DeathWindow = true, StatsWindow = true });

        Assert.Equal("run-summary", screen.Screen);
    }

    [Fact]
    public void RunSceneWithoutAPlayerOrDeathScreenIsUnknown()
    {
        var screen = StockScreens.Classify(new StockScreenSignals { PauseOpen = true });

        Assert.Equal("unknown", screen.Screen);
    }

    [Fact]
    public void LoadingIsItsOwnScreenAndInProgress()
    {
        var screen = StockScreens.Classify(Menu with { Loading = true });

        Assert.Equal("loading", screen.Screen);
        Assert.Null(screen.Window);
        Assert.True(screen.Transitioning);
    }

    [Fact]
    public void AFadeKeepsTheScreenNameButMarksItInProgress()
    {
        var screen = StockScreens.Classify(Menu with { FadeTransition = true });

        Assert.Equal("main-menu", screen.Screen);
        Assert.True(screen.Transitioning);
    }

    [Fact]
    public void AMenuAnimationMarksItInProgress()
    {
        var screen = StockScreens.Classify(Menu with { MenuAnimating = true });

        Assert.True(screen.Transitioning);
    }

    [Fact]
    public void ASettledScreenIsNotInProgress()
    {
        Assert.False(StockScreens.Classify(Run).Transitioning);
    }
}
