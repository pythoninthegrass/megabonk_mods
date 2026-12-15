using Assets.Scripts.Actors.Player;

namespace MegabonkLevels.Tests;

public class PlayerGoldTests : IDisposable
{
    public void Dispose() => MyPlayer.Instance = null;

    [Fact]
    public void ApplyWithoutAnyPlayerRejectsARead()
    {
        MyPlayer.Instance = null;
        var error = Assert.Throws<InvalidOperationException>(() => PlayerGold.Apply(new GoldArgs()));
        Assert.Equal("no player: start a run first", error.Message);
    }

    [Fact]
    public void ApplyWithoutAnyPlayerRejectsASet()
    {
        MyPlayer.Instance = null;
        var error = Assert.Throws<InvalidOperationException>(() => PlayerGold.Apply(new GoldArgs { Amount = 500 }));
        Assert.Equal("no player: start a run first", error.Message);
    }

    [Fact]
    public void ApplyRejectsAReadOfADestroyedPlayer()
    {
        MyPlayer.Instance = DestroyedPlayerWithGold(477);
        var error = Assert.Throws<InvalidOperationException>(() => PlayerGold.Apply(new GoldArgs()));
        Assert.Equal("no player: start a run first", error.Message);
    }

    [Fact]
    public void ApplyRejectsASetOfADestroyedPlayersStaleInventory()
    {
        var player = DestroyedPlayerWithGold(477);
        MyPlayer.Instance = player;

        var error = Assert.Throws<InvalidOperationException>(() => PlayerGold.Apply(new GoldArgs { Amount = 500 }));

        Assert.Equal("no player: start a run first", error.Message);
        Assert.Equal(477, player.inventory!.goldInt);
    }

    [Fact]
    public void ApplyWithALivePlayerRejectsAMissingInventory()
    {
        MyPlayer.Instance = new MyPlayer();
        var error = Assert.Throws<InvalidOperationException>(() => PlayerGold.Apply(new GoldArgs { Amount = 500 }));
        Assert.Equal("no player: start a run first", error.Message);
    }

    [Fact]
    public void ReadWithALivePlayerReportsTheBalanceUnchanged()
    {
        var inventory = new PlayerInventory { goldInt = 42 };
        MyPlayer.Instance = new MyPlayer { inventory = inventory };

        var result = PlayerGold.Apply(new GoldArgs());

        Assert.Equal(42, result["before"]!.GetValue<int>());
        Assert.Equal(42, result["after"]!.GetValue<int>());
        Assert.Equal(42, inventory.goldInt);
    }

    [Fact]
    public void SetWithALivePlayerAppliesTheExactAmount()
    {
        var inventory = new PlayerInventory { goldInt = 477 };
        MyPlayer.Instance = new MyPlayer { inventory = inventory };

        var result = PlayerGold.Apply(new GoldArgs { Amount = 500 });

        Assert.Equal(477, result["before"]!.GetValue<int>());
        Assert.Equal(500, result["after"]!.GetValue<int>());
        Assert.Equal(500, inventory.goldInt);
    }

    [Fact]
    public void SetWithALivePlayerAppliesZero()
    {
        var inventory = new PlayerInventory { goldInt = 500 };
        MyPlayer.Instance = new MyPlayer { inventory = inventory };

        var result = PlayerGold.Apply(new GoldArgs { Amount = 0 });

        Assert.Equal(500, result["before"]!.GetValue<int>());
        Assert.Equal(0, result["after"]!.GetValue<int>());
        Assert.Equal(0, inventory.goldInt);
    }

    [Fact]
    public void MaxWithALivePlayerAppliesTheCap()
    {
        var inventory = new PlayerInventory { goldInt = 500 };
        MyPlayer.Instance = new MyPlayer { inventory = inventory };

        var result = PlayerGold.Apply(new GoldArgs { Max = true });

        Assert.Equal(500, result["before"]!.GetValue<int>());
        Assert.Equal(HarnessCommand.MaxGoldAmount, result["after"]!.GetValue<int>());
        Assert.Equal(HarnessCommand.MaxGoldAmount, inventory.goldInt);
    }

    private static MyPlayer DestroyedPlayerWithGold(int gold)
    {
        var player = new MyPlayer { inventory = new PlayerInventory { goldInt = gold } };
        player.DestroyedForTest = true;
        return player;
    }
}
