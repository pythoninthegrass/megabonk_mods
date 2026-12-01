using System;
using System.Collections.Generic;
using System.Linq;

namespace MegabonkLevels;

// The stock arena's horizon skirt: fogged wall meshes around the stock map. The game's built-in fog saturates them at
// distance, so they read as a flat colored band wherever a pack-authored level leaves the horizon uncovered.
public static class StockHorizon
{
    private static readonly IReadOnlyList<string> ObjectNames = new[] { "WorldEdgeTop", "WorldEdgeBot" };

    public static bool IsHorizonObject(string name)
    {
        if (string.IsNullOrWhiteSpace(name))
        {
            return false;
        }

        var bare = name.Trim();
        var clone = bare.IndexOf(" (", StringComparison.Ordinal);
        if (clone > 0)
        {
            bare = bare.Substring(0, clone);
        }

        return ObjectNames.Any(candidate => string.Equals(candidate, bare, StringComparison.OrdinalIgnoreCase));
    }

    public static bool RequestsHiding(IEnumerable<PackManifest?> manifests) =>
        manifests.Any(manifest => manifest is { } found && found.HideStockHorizon);
}
