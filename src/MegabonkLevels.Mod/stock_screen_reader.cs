using Assets.Scripts.Actors.Player;
using Assets.Scripts.Managers;
using Assets.Scripts.UI.InGame.Levelup;
using Assets.Scripts.UI.InGame.Rewards;
using Il2CppInterop.Runtime;
using UnityEngine;

namespace MegabonkLevels;

// Reads the stock UI objects' own active state into StockScreenSignals; see "Stock screens" in docs/development.md.
public static class StockScreenReader
{
    public static StockScreenSignals Read()
    {
        var menu = First<MainMenu>();
        var menuActive = menu != null && menu.gameObject.activeInHierarchy;
        var death = First<DeathScreen>();
        var deathActive = death != null && death.gameObject.activeInHierarchy;
        var encounters = UiManager.Instance?.encounterWindows;
        var levelup = First<LevelupScreen>();
        var pause = UiManager.Instance?.pause;
        var purchased = First<ItemPurchasedUI>();
        var victory = First<VictoryScreen>();
        var transition = TransitionUI.Instance;

        return new StockScreenSignals
        {
            Loading = LoadingScreen.isLoading,
            FadeTransition = transition != null && transition.isTransitioning,
            MenuAnimating = menuActive && menu.isAnimating,
            InMainMenuScene = menuActive,
            MenuRoot = menuActive && Active(menu.tabMenu),
            CharactersRoot = menuActive && Active(menu.tabCharacters),
            MapsRoot = menuActive && Active(menu.tabMaps),
            ShopRoot = menuActive && Active(menu.tabShop),
            UnlocksRoot = menuActive && Active(menu.tabUnlocks),
            LogsRoot = menuActive && Active(menu.tabLogs),
            SettingsRoot = menuActive && Active(menu.settings),
            CreditsRoot = menuActive && Active(menu.credits),
            QuestsRoot = menuActive && Active(menu.quests),
            LeaderboardsRoot = menuActive && Active(menu.leaderboardsFull),
            PurchasePopup = purchased != null && Active(purchased.content),
            PlayerPresent = MyPlayer.Instance != null,
            DeathWindow = deathActive && Active(death.deadUiWindow),
            StatsWindow = deathActive && Active(death.statsWindow),
            VictoryOpen = victory != null && Active(victory.content),
            LevelupOpen = levelup != null && Active(levelup.window),
            EncounterOpen = encounters != null && encounters.encounterInProgress,
            PauseOpen = pause != null && Active(pause.main),
        };
    }

    public static StockScreen Classify() => StockScreens.Classify(Read());

    private static bool Active(GameObject root) => root != null && root.activeInHierarchy;

    private static T First<T>() where T : Il2CppSystem.Object
    {
        foreach (var found in Resources.FindObjectsOfTypeAll(Il2CppType.From(typeof(T))))
        {
            var typed = found?.TryCast<T>();
            if (typed != null)
            {
                return typed;
            }
        }

        return null;
    }
}
