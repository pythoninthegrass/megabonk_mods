namespace MegabonkLevels.Tests;

public class StockHorizonTests
{
    private static PackManifest Manifest(string id = "kf1", string hideStockHorizon = null)
    {
        var flag = hideStockHorizon == null ? string.Empty : $", \"hideStockHorizon\": {hideStockHorizon}";
        return PackManifest.Parse(
            $"{{\"id\": \"{id}\", \"name\": \"KF1\", \"author\": \"tester\", \"version\": \"1.0.0\", \"assets\": [\"Rock\"]{flag}}}", id);
    }

    [Theory]
    [InlineData("WorldEdgeTop")]
    [InlineData("WorldEdgeBot")]
    [InlineData("WorldEdgeTop (1)")]
    [InlineData("worldedgetop")]
    public void IsHorizonObject_StockSkirtNames_True(string name)
    {
        Assert.True(StockHorizon.IsHorizonObject(name));
    }

    [Theory]
    [InlineData(null)]
    [InlineData("")]
    [InlineData("   ")]
    [InlineData("Water")]
    [InlineData("FloorIsLava")]
    [InlineData("MapEdge")]
    [InlineData("WorldEdgeTopWall")]
    [InlineData("TheWorldEdgeTop")]
    [InlineData("WorldEdge")]
    public void IsHorizonObject_OtherNames_False(string name)
    {
        Assert.False(StockHorizon.IsHorizonObject(name));
    }

    [Fact]
    public void RequestsHiding_NoManifests_False()
    {
        Assert.False(StockHorizon.RequestsHiding(Array.Empty<PackManifest?>()));
    }

    [Fact]
    public void RequestsHiding_ManifestWithoutFlag_False()
    {
        Assert.False(StockHorizon.RequestsHiding(new PackManifest?[] { Manifest() }));
    }

    [Fact]
    public void RequestsHiding_ManifestFlagFalse_False()
    {
        Assert.False(StockHorizon.RequestsHiding(new PackManifest?[] { Manifest(hideStockHorizon: "false") }));
    }

    [Fact]
    public void RequestsHiding_ManifestFlagTrue_True()
    {
        Assert.True(StockHorizon.RequestsHiding(new PackManifest?[] { Manifest(hideStockHorizon: "true") }));
    }

    [Fact]
    public void RequestsHiding_UninstalledPackAmongReferenced_UsesTheOneThatAsks()
    {
        var packs = new PackManifest?[] { null, Manifest("other", "false"), Manifest("kf1", "true") };

        Assert.True(StockHorizon.RequestsHiding(packs));
    }
}
