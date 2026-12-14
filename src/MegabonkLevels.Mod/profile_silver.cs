using System;
using System.Text.Json.Nodes;

namespace MegabonkLevels;

// Reads and sets the profile's silver balance; no run is needed. A set saves the profile, since only game over does otherwise.
public static class ProfileSilver
{
    public static JsonObject Apply(SilverArgs args)
    {
        var progression = SaveManager.Instance?.progression ?? throw new InvalidOperationException("no profile loaded");
        var before = progression.silver;
        if (args.Amount.HasValue)
        {
            var delta = args.Amount.Value - before;
            if (delta > 0)
            {
                progression.AddSilver(delta);
            }
            else if (delta < 0)
            {
                progression.RemoveSilver(-delta);
            }

            SaveManager.Instance.SaveProgression();
        }

        return new JsonObject
        {
            ["before"] = before,
            ["after"] = progression.silver,
        };
    }
}
