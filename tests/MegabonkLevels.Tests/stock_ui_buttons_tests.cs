using MegabonkLevels;
using Xunit;

namespace MegabonkLevels.Tests;

public class StockUiButtonsTests
{
    [Fact]
    public void Segment_LeavesAUniqueNameAlone()
    {
        Assert.Equal("B_Play", StockUiNaming.Segment("B_Play", 0, 1));
    }

    [Fact]
    public void Segment_IndexesSiblingsThatShareAName()
    {
        Assert.Equal("Entry[0]", StockUiNaming.Segment("Entry", 0, 3));
        Assert.Equal("Entry[2]", StockUiNaming.Segment("Entry", 2, 3));
    }

    [Fact]
    public void Path_JoinsSegmentsRootFirst()
    {
        var path = StockUiNaming.Path(new[]
        {
            new StockUiStep("Canvas", 0, 1),
            new StockUiStep("Buttons", 0, 1),
            new StockUiStep("B_Continue", 1, 2),
        });

        Assert.Equal("Canvas/Buttons/B_Continue[1]", path);
    }

    [Fact]
    public void Path_DoesNotChangeWhenTheCountOfOtherNamesChanges()
    {
        var one = StockUiNaming.Path(new[] { new StockUiStep("Window", 0, 1), new StockUiStep("B_Close", 0, 1) });
        var again = StockUiNaming.Path(new[] { new StockUiStep("Window", 0, 1), new StockUiStep("B_Close", 0, 1) });

        Assert.Equal(one, again);
    }

    [Fact]
    public void Disambiguate_NumbersRepeatedNamesFromTheSecond()
    {
        var names = StockUiNaming.Disambiguate(new[] { "A/B", "A/C", "A/B", "A/B" });

        Assert.Equal(new[] { "A/B", "A/C", "A/B#2", "A/B#3" }, names);
    }

    [Fact]
    public void Disambiguate_KeepsUniqueNamesUntouched()
    {
        Assert.Equal(new[] { "x", "y" }, StockUiNaming.Disambiguate(new[] { "x", "y" }));
    }

    [Fact]
    public void Groups_MultiplyAlphaAndRequireEveryGroupInteractable()
    {
        var state = StockUiGroups.Resolve(new[]
        {
            new StockUiGroup(0.5f, true, true, false),
            new StockUiGroup(0.5f, true, true, false),
        });

        Assert.Equal(0.25f, state.Alpha);
        Assert.True(state.Interactable);
    }

    [Fact]
    public void Groups_ATransparentAncestorHidesTheButton()
    {
        var state = StockUiGroups.Resolve(new[]
        {
            new StockUiGroup(1f, true, true, false),
            new StockUiGroup(0f, true, true, false),
        });

        Assert.False(state.Visible);
    }

    [Fact]
    public void Groups_ANonInteractableAncestorMakesItNotClickable()
    {
        var state = StockUiGroups.Resolve(new[]
        {
            new StockUiGroup(1f, false, true, false),
        });

        Assert.True(state.Visible);
        Assert.False(state.Interactable);
    }

    [Fact]
    public void Groups_ABlocksRaycastsFalseGroupMakesItNotClickable()
    {
        var state = StockUiGroups.Resolve(new[] { new StockUiGroup(1f, true, false, false) });

        Assert.False(state.Interactable);
    }

    [Fact]
    public void Groups_IgnoreParentGroupsStopsTheWalk()
    {
        var state = StockUiGroups.Resolve(new[]
        {
            new StockUiGroup(1f, true, true, true),
            new StockUiGroup(0f, false, false, false),
        });

        Assert.True(state.Visible);
        Assert.True(state.Interactable);
    }

    [Fact]
    public void Groups_NoGroupsMeansVisibleAndInteractable()
    {
        var state = StockUiGroups.Resolve(System.Array.Empty<StockUiGroup>());

        Assert.True(state.Visible);
        Assert.True(state.Interactable);
    }

    [Theory]
    [InlineData(10, 10, 50, 20, true)]
    [InlineData(10, 10, 0, 20, false)]
    [InlineData(10, 10, 50, 0, false)]
    [InlineData(1900, 10, 50, 20, true)]
    [InlineData(1920, 10, 50, 20, false)]
    [InlineData(-60, 10, 50, 20, false)]
    [InlineData(10, -25, 50, 20, false)]
    [InlineData(10, 1080, 50, 20, false)]
    public void OnScreen_NeedsAPositiveAreaInsideTheScreen(float x, float y, float width, float height, bool expected)
    {
        Assert.Equal(expected, StockUiGroups.OnScreen(x, y, width, height, 1920, 1080));
    }

    [Fact]
    public void TopFirst_OrdersBySortingOrderThenLaterDrawIndex()
    {
        var ordered = StockUiOrder.TopFirst(new[]
        {
            new StockUiDraw("low", 0, 5),
            new StockUiDraw("high", 10, 1),
            new StockUiDraw("late", 0, 9),
        });

        Assert.Equal(new[] { "high", "late", "low" }, ordered.Select(d => d.Name));
    }

    private static readonly StockUiCandidate[] Listing =
    {
        new("UI/Shop/B_Buy", true),
        new("UI/Shop/B_Close", true),
        new("UI/Shop/B_Locked", false),
        new("UI/Tabs/Tab[0]", true),
        new("UI/Tabs/Tab[1]", true),
        new("UI/Tabs/Tab[1]#2", true),
    };

    [Fact]
    public void Resolve_FindsAnExactName()
    {
        var choice = StockUiPress.Resolve(Listing, "UI/Shop/B_Close");

        Assert.Null(choice.Error);
        Assert.Equal(1, choice.Index);
    }

    [Fact]
    public void Resolve_IsCaseSensitiveFirstAndFallsBackToAUniqueCaseInsensitiveMatch()
    {
        var choice = StockUiPress.Resolve(Listing, "ui/shop/b_close");

        Assert.Null(choice.Error);
        Assert.Equal(1, choice.Index);
    }

    [Fact]
    public void Resolve_PrefersTheExactMatchOverACaseVariant()
    {
        var listing = new StockUiCandidate[] { new("UI/b_buy", true), new("UI/B_Buy", true) };

        Assert.Equal(1, StockUiPress.Resolve(listing, "UI/B_Buy").Index);
        Assert.Equal(0, StockUiPress.Resolve(listing, "UI/b_buy").Index);
    }

    [Fact]
    public void Resolve_RefusesACaseInsensitiveMatchThatIsNotUnique()
    {
        var listing = new StockUiCandidate[] { new("UI/b_buy", true), new("UI/B_Buy", true) };

        var choice = StockUiPress.Resolve(listing, "UI/B_BUY");

        Assert.Equal(-1, choice.Index);
        Assert.Contains("several", choice.Error);
        Assert.Contains("UI/b_buy", choice.Error);
        Assert.Contains("UI/B_Buy", choice.Error);
    }

    [Fact]
    public void Resolve_UnknownNameListsTheAvailableNames()
    {
        var choice = StockUiPress.Resolve(Listing, "UI/Shop/B_Nope");

        Assert.Equal(-1, choice.Index);
        Assert.Contains("'UI/Shop/B_Nope'", choice.Error);
        Assert.Contains("UI/Shop/B_Buy, UI/Shop/B_Close", choice.Error);
    }

    [Fact]
    public void Resolve_UnknownNameOnAnEmptyListingSaysNothingIsVisible()
    {
        var choice = StockUiPress.Resolve(System.Array.Empty<StockUiCandidate>(), "X");

        Assert.Equal(-1, choice.Index);
        Assert.Contains("no visible buttons", choice.Error);
    }

    [Fact]
    public void Resolve_RefusesANonInteractableButton()
    {
        var choice = StockUiPress.Resolve(Listing, "UI/Shop/B_Locked");

        Assert.Equal(-1, choice.Index);
        Assert.Contains("not interactable", choice.Error);
        Assert.Contains("UI/Shop/B_Locked", choice.Error);
    }

    [Fact]
    public void Resolve_MatchesARepeatSuffixedName()
    {
        Assert.Equal(5, StockUiPress.Resolve(Listing, "UI/Tabs/Tab[1]#2").Index);
        Assert.Equal(4, StockUiPress.Resolve(Listing, "UI/Tabs/Tab[1]").Index);
    }

    [Fact]
    public void Resolve_DoesNotTrimTheName()
    {
        Assert.Equal(-1, StockUiPress.Resolve(Listing, " UI/Shop/B_Close").Index);
    }
}
