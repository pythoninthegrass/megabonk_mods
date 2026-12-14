using System;
using System.Text.Json.Nodes;
using Assets.Scripts.Actors.Player;

namespace MegabonkLevels;

// Reads and sets the live player's gold; ChangeGold takes a delta, so a set applies the difference.
public static class PlayerGold
{
    public static JsonObject Apply(GoldArgs args)
    {
        var inventory = MyPlayer.Instance?.inventory ?? throw new InvalidOperationException("no player: start a run first");
        var before = inventory.goldInt;
        if (args.Max || args.Amount.HasValue)
        {
            var target = args.Max ? HarnessCommand.MaxGoldAmount : args.Amount.Value;
            inventory.ChangeGold(checked((int)Math.Clamp((long)target - before, int.MinValue, int.MaxValue)));
        }

        return new JsonObject
        {
            ["before"] = before,
            ["after"] = inventory.goldInt,
        };
    }
}
