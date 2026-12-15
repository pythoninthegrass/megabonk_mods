using System;
using System.Text.Json.Nodes;
using Assets.Scripts.Actors.Player;

namespace MegabonkLevels;

// Reads and sets the live player's gold; ChangeGold takes a delta, so a set applies the difference.
public static class PlayerGold
{
    public static JsonObject Apply(GoldArgs args)
    {
        // UnityEngine.Object's == treats a destroyed player as null; `?.` on Instance would bypass that and reach the last run's inventory.
        var player = MyPlayer.Instance;
        if (player == null)
        {
            throw new InvalidOperationException("no player: start a run first");
        }

        var inventory = player.inventory ?? throw new InvalidOperationException("no player: start a run first");
        var before = inventory.goldInt;
        if (args.Max || args.Amount.HasValue)
        {
            var target = args.Max ? HarnessCommand.MaxGoldAmount : args.Amount.Value;
            Set(inventory, target);
        }

        return new JsonObject
        {
            ["before"] = before,
            ["after"] = inventory.goldInt,
        };
    }

    // The game caps gold per frame; clearing the frame counter lets one command apply a large delta in chunks.
    private static void Set(PlayerInventory inventory, int target)
    {
        var chunk = Math.Max(1, PlayerInventory.maxGoldPerFrame);
        while (inventory.goldInt != target)
        {
            var previous = inventory.goldInt;
            var delta = Math.Clamp(target - inventory.goldInt, -chunk, chunk);
            PlayerInventory.goldThisFrame = 0;
            inventory.ChangeGold(delta);
            if (inventory.goldInt == previous)
            {
                throw new InvalidOperationException($"gold stuck at {previous}; the game refused a change of {delta}");
            }
        }
    }
}
