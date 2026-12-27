namespace MegabonkLevels.Tests;

public class TerrainCaptureTests
{
    [Fact]
    public void NamesAFileByStageSeedAndKind()
    {
        Assert.Equal("StageDesert2-424242-noise.f32", TerrainCapture.FileName("StageDesert2", 424242, "noise"));
    }

    [Theory]
    [InlineData(null)]
    [InlineData("")]
    public void NamesAnUnknownStage(string? stage)
    {
        Assert.Equal("unknown-7-vertices.f32", TerrainCapture.FileName(stage, 7, "vertices"));
    }

    [Fact]
    public void KeepsAStageNameInsideTheCaptureFolder()
    {
        Assert.Equal("___a-1-noise.f32", TerrainCapture.FileName("../a", 1, "noise"));
    }

    [Fact]
    public void SerializesFloatsAsLittleEndianBytes()
    {
        Assert.Equal(new byte[] { 0, 0, 0x80, 0x3F, 0, 0, 0, 0xC0 }, TerrainCapture.Bytes(new[] { 1f, -2f }));
    }
}
