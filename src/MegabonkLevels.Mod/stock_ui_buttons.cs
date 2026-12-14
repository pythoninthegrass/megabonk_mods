using System.Collections.Generic;
using System.Linq;

namespace MegabonkLevels;

// One hop of a button's hierarchy path: the object's name, its index among siblings with the same name, and how many such siblings there are.
public readonly record struct StockUiStep(string Name, int Index, int Count);

// Names a stock button by where it sits in the hierarchy; see "Stock UI buttons" in docs/development.md.
public static class StockUiNaming
{
    public static string Segment(string name, int index, int count) => count > 1 ? $"{name}[{index}]" : name;

    public static string Path(IEnumerable<StockUiStep> rootFirst) =>
        string.Join("/", rootFirst.Select(step => Segment(step.Name, step.Index, step.Count)));

    // A name used again within one listing keeps its first holder and numbers the rest from 2, in listing order.
    public static List<string> Disambiguate(IReadOnlyList<string> names)
    {
        var seen = new Dictionary<string, int>();
        var result = new List<string>(names.Count);
        foreach (var name in names)
        {
            seen.TryGetValue(name, out var count);
            seen[name] = ++count;
            result.Add(count == 1 ? name : $"{name}#{count}");
        }

        return result;
    }
}

public readonly record struct StockUiGroup(float Alpha, bool Interactable, bool BlocksRaycasts, bool IgnoreParentGroups);

public readonly record struct StockUiGroupState(float Alpha, bool Interactable)
{
    public bool Visible => Alpha > 0f;
}

public static class StockUiGroups
{
    // Groups run from the button's own object up to the root; a group that ignores its parents ends the walk, as in Unity.
    public static StockUiGroupState Resolve(IEnumerable<StockUiGroup> nearestFirst)
    {
        var alpha = 1f;
        var interactable = true;
        foreach (var group in nearestFirst)
        {
            alpha *= group.Alpha;
            interactable &= group.Interactable && group.BlocksRaycasts;
            if (group.IgnoreParentGroups)
            {
                break;
            }
        }

        return new StockUiGroupState(alpha, interactable);
    }

    public static bool OnScreen(float x, float y, float width, float height, int screenWidth, int screenHeight) =>
        width > 0f && height > 0f && x + width > 0f && y + height > 0f && x < screenWidth && y < screenHeight;
}

public readonly record struct StockUiDraw(string Name, int SortingOrder, int DrawIndex);

public static class StockUiOrder
{
    // Later sorting order draws on top, and within one order a later hierarchy position does.
    public static IReadOnlyList<StockUiDraw> TopFirst(IEnumerable<StockUiDraw> draws) =>
        draws.OrderByDescending(draw => draw.SortingOrder).ThenByDescending(draw => draw.DrawIndex).ToList();
}
