using System;
using System.Collections.Generic;
using System.Linq;
using System.Text.Json.Nodes;
using Il2CppInterop.Runtime;
using TMPro;
using UnityEngine;
using UnityEngine.UI;

namespace MegabonkLevels;

// Lists the game's own active Button and Toggle objects with their screen rects; naming rules live in StockUiNaming.
public static class StockUiReader
{
    private const int OverlayBase = 1_000_000;

    private sealed class Entry
    {
        public string Path;
        public string Label;
        public string Kind;
        public UiWidget Rect;
        public bool Interactable;
        public int SortingOrder;
        public List<int> Order;
        public Selectable Control;
    }

    private static ModLogger _logger;

    public static void Install(ModLogger logger)
    {
        _logger = logger;
    }

    // Topmost-first listing with final names; Read and Press both use it so a listed name always resolves.
    private static (List<Entry> TopFirst, List<string> Names) Listing()
    {
        var entries = Collect();
        var draws = entries.Select((entry, i) => (entry, i)).ToList();
        draws.Sort((a, b) => CompareOrder(a.entry.Order, b.entry.Order));
        var drawIndex = new Dictionary<int, int>();
        for (var i = 0; i < draws.Count; i++)
        {
            drawIndex[draws[i].i] = i;
        }

        var topFirst = StockUiOrder.TopFirst(entries.Select((entry, i) => new StockUiDraw(i.ToString(), entry.SortingOrder, drawIndex[i])))
            .Select(draw => entries[int.Parse(draw.Name)])
            .ToList();
        return (topFirst, StockUiNaming.Disambiguate(topFirst.Select(entry => entry.Path).ToList()));
    }

    // Takes a fresh listing, so a #n name resolves against the screen as it is now; a Button runs its onClick, a Toggle flips isOn as its own click does.
    public static JsonObject Press(string name)
    {
        var (topFirst, names) = Listing();
        var choice = StockUiPress.Resolve(
            topFirst.Select((entry, i) => new StockUiCandidate(names[i], entry.Interactable)).ToList(),
            name);
        if (choice.Error != null)
        {
            _logger?.Msg($"StockUiReader: press refused: {choice.Error}.");
            throw new InvalidOperationException(choice.Error);
        }

        var entry = topFirst[choice.Index];
        var button = entry.Control.TryCast<Button>();
        var toggle = entry.Control.TryCast<Toggle>();
        var result = new JsonObject { ["name"] = names[choice.Index], ["label"] = entry.Label, ["kind"] = entry.Kind };
        SelectLikeAPointerDown(entry.Control);
        if (button != null)
        {
            button.onClick.Invoke();
        }
        else
        {
            toggle.isOn = !toggle.isOn;
            result["isOn"] = toggle.isOn;
        }

        _logger?.Msg($"StockUiReader: pressed '{names[choice.Index]}' (label '{entry.Label}').");
        return result;
    }

    // Selectable.OnPointerDown selects the control before the click lands; entries such as Shop items react to that selection, not to onClick.
    private static void SelectLikeAPointerDown(Selectable control)
    {
        var events = UnityEngine.EventSystems.EventSystem.current;
        if (events != null && control.navigation.mode != Navigation.Mode.None)
        {
            events.SetSelectedGameObject(control.gameObject);
        }
    }

    public static JsonObject Read(float? x, float? y)
    {
        var (topFirst, names) = Listing();

        var buttons = new JsonArray();
        UiWidget? hit = null;
        string hitName = null;
        for (var i = 0; i < topFirst.Count; i++)
        {
            var entry = topFirst[i];
            var rect = entry.Rect;
            buttons.Add(new JsonObject
            {
                ["name"] = names[i],
                ["label"] = entry.Label,
                ["kind"] = entry.Kind,
                ["x"] = rect.X,
                ["y"] = rect.Y,
                ["width"] = rect.Width,
                ["height"] = rect.Height,
                ["interactable"] = entry.Interactable,
            });
            if (hit == null && x is float px && y is float py && rect.Contains(px, py))
            {
                hit = rect;
                hitName = names[i];
            }
        }

        var result = new JsonObject { ["buttons"] = buttons };
        if (x.HasValue && y.HasValue)
        {
            result["at"] = hitName;
        }

        return result;
    }

    private static int CompareOrder(List<int> a, List<int> b)
    {
        for (var i = 0; i < Math.Min(a.Count, b.Count); i++)
        {
            if (a[i] != b[i])
            {
                return a[i].CompareTo(b[i]);
            }
        }

        return a.Count.CompareTo(b.Count);
    }

    private static List<Entry> Collect()
    {
        var entries = new List<Entry>();
        foreach (var found in Resources.FindObjectsOfTypeAll(Il2CppType.From(typeof(Selectable))))
        {
            var selectable = found?.TryCast<Selectable>();
            if (selectable == null)
            {
                continue;
            }

            var kind = selectable.TryCast<Button>() != null ? "Button" : selectable.TryCast<Toggle>() != null ? "Toggle" : null;
            if (kind == null || !selectable.gameObject.scene.IsValid() || !selectable.isActiveAndEnabled)
            {
                continue;
            }

            var entry = Describe(selectable, kind);
            if (entry != null)
            {
                entries.Add(entry);
            }
        }

        return entries;
    }

    private static Entry Describe(Selectable selectable, string kind)
    {
        var groups = selectable.GetComponentsInParent<CanvasGroup>(false)
            .Select(group => new StockUiGroup(group.alpha, group.interactable, group.blocksRaycasts, group.ignoreParentGroups));
        var state = StockUiGroups.Resolve(groups);
        if (!state.Visible)
        {
            return null;
        }

        var rect = ScreenRect(selectable.transform.TryCast<RectTransform>(), selectable.name);
        if (rect == null || !StockUiGroups.OnScreen(rect.Value.X, rect.Value.Y, rect.Value.Width, rect.Value.Height, Screen.width, Screen.height))
        {
            return null;
        }

        var canvas = selectable.GetComponentInParent<Canvas>();
        var root = canvas == null ? null : canvas.rootCanvas;
        var sorting = root == null ? 0 : root.sortingOrder + (root.renderMode == RenderMode.ScreenSpaceOverlay ? OverlayBase : 0);
        var label = string.Join(" ", selectable.GetComponentsInChildren<TextMeshProUGUI>(false).Select(text => text.text));
        return new Entry
        {
            Path = HierarchyPath(selectable.transform),
            Label = label,
            Kind = kind,
            Rect = rect.Value,
            Interactable = selectable.interactable && state.Interactable,
            SortingOrder = sorting,
            Order = SiblingPath(selectable.transform),
            Control = selectable,
        };
    }

    // Corners go through the root canvas camera (none for an overlay), so overlay and camera-space menus both land in screen pixels.
    private static UiWidget? ScreenRect(RectTransform rect, string name)
    {
        if (rect == null)
        {
            return null;
        }

        var canvas = rect.GetComponentInParent<Canvas>();
        var root = canvas == null ? null : canvas.rootCanvas;
        Camera camera = null;
        if (root != null && root.renderMode != RenderMode.ScreenSpaceOverlay)
        {
            camera = root.worldCamera != null ? root.worldCamera : Camera.main;
        }

        var bounds = rect.rect;
        var corners = new[]
        {
            new Vector3(bounds.xMin, bounds.yMin, 0f),
            new Vector3(bounds.xMin, bounds.yMax, 0f),
            new Vector3(bounds.xMax, bounds.yMin, 0f),
            new Vector3(bounds.xMax, bounds.yMax, 0f),
        };
        float minX = float.MaxValue, minY = float.MaxValue, maxX = float.MinValue, maxY = float.MinValue;
        foreach (var corner in corners)
        {
            var world = rect.TransformPoint(corner);
            var screen = RectTransformUtility.WorldToScreenPoint(camera, world);
            minX = Math.Min(minX, screen.x);
            maxX = Math.Max(maxX, screen.x);
            minY = Math.Min(minY, screen.y);
            maxY = Math.Max(maxY, screen.y);
        }

        return UiWidgets.FromScreenRect(name, minX, minY, maxX, maxY, Screen.height);
    }

    private static string HierarchyPath(Transform leaf)
    {
        var steps = new List<StockUiStep>();
        for (var current = leaf; current != null; current = current.parent)
        {
            var (index, count) = SiblingIndex(current);
            steps.Add(new StockUiStep(current.name, index, count));
        }

        steps.Reverse();
        return StockUiNaming.Path(steps);
    }

    private static (int Index, int Count) SiblingIndex(Transform node)
    {
        var index = 0;
        var count = 0;
        var parent = node.parent;
        if (parent == null)
        {
            foreach (var root in node.gameObject.scene.GetRootGameObjects())
            {
                Tally(root.transform, node, ref index, ref count);
            }
        }
        else
        {
            for (var i = 0; i < parent.childCount; i++)
            {
                Tally(parent.GetChild(i), node, ref index, ref count);
            }
        }

        return (index, count);
    }

    private static void Tally(Transform sibling, Transform node, ref int index, ref int count)
    {
        if (sibling.name != node.name)
        {
            return;
        }

        if (sibling.Pointer == node.Pointer)
        {
            index = count;
        }

        count++;
    }

    private static List<int> SiblingPath(Transform leaf)
    {
        var path = new List<int>();
        for (var current = leaf; current != null; current = current.parent)
        {
            path.Add(current.GetSiblingIndex());
        }

        path.Reverse();
        return path;
    }
}
