namespace MegabonkLevels.Tests;

public class Kf1LightTests
{
    static Kf1MaterialFacts Facts(
        string shader = Kf1Light.ShaderName,
        bool ambient = true,
        bool sun = true,
        bool fill = true,
        bool lighting = true,
        bool sky = false,
        float sunStrength = 0.251f) =>
        new(shader, ambient, sun, fill, lighting, sky, sunStrength);

    [Fact]
    public void WritesTo_ThePacksOwnLitSurface()
    {
        Assert.True(Kf1Light.WritesTo(Facts()));
    }

    [Theory]
    [InlineData(false, true, true, true, false, 0.251f)]
    [InlineData(true, false, true, true, false, 0.251f)]
    [InlineData(true, true, false, true, false, 0.251f)]
    [InlineData(true, true, true, false, false, 0.251f)]
    [InlineData(true, true, true, true, true, 0.251f)]
    [InlineData(true, true, true, true, false, 0f)]
    [InlineData(true, true, true, true, true, 0f)]
    public void WritesTo_RefusesAnythingTheKeyLightDoesNotShape(bool ambient, bool sun, bool fill, bool lighting, bool sky, float sunStrength)
    {
        Assert.False(Kf1Light.WritesTo(Facts(ambient: ambient, sun: sun, fill: fill, lighting: lighting, sky: sky, sunStrength: sunStrength)));
    }

    [Theory]
    [InlineData("Standard")]
    [InlineData("MegabonkLevels/THPS Surface")]
    [InlineData("Hidden/Universal Render Pipeline/Lit")]
    [InlineData(null)]
    public void WritesTo_RefusesAnotherShadersMaterialsEvenWhenTheyCarryTheProperties(string shader)
    {
        Assert.False(Kf1Light.WritesTo(Facts(shader: shader)));
    }

    [Fact]
    public void WritesTo_RefusesTheDomeBecauseTheSkyIsMeasuredApart()
    {
        Assert.False(Kf1Light.WritesTo(Facts(sky: true)));
    }

    // The probe's bounds come from the shader: the sun is a Float, the other two are Range(0,1).
    [Theory]
    [InlineData(Kf1Light.AmbientProperty, 0f, true)]
    [InlineData(Kf1Light.AmbientProperty, 1f, true)]
    [InlineData(Kf1Light.AmbientProperty, 1.4f, false)]
    [InlineData(Kf1Light.AmbientProperty, -0.1f, false)]
    [InlineData(Kf1Light.SunFillProperty, 0f, true)]
    [InlineData(Kf1Light.SunFillProperty, 1f, true)]
    [InlineData(Kf1Light.SunFillProperty, 1.2f, false)]
    [InlineData(Kf1Light.SunStrengthProperty, 0f, true)]
    [InlineData(Kf1Light.SunStrengthProperty, 1f, true)]
    [InlineData(Kf1Light.SunStrengthProperty, 2.5f, true)]
    [InlineData(Kf1Light.SunStrengthProperty, 4f, true)]
    [InlineData(Kf1Light.SunStrengthProperty, 4.5f, false)]
    [InlineData(Kf1Light.SunStrengthProperty, -0.5f, false)]
    [InlineData(Kf1Light.LightingProperty, 0.5f, false)]
    public void Accepts_OnlyTheValuesTheShaderDeclares(string property, float value, bool expected)
    {
        Assert.Equal(expected, Kf1Light.Accepts(property, value));
    }

    [Fact]
    public void The_KeyLightProperties_AreTheOnesTheBuilderBinds()
    {
        Assert.Equal("_Kf1Ambient", Kf1Light.AmbientProperty);
        Assert.Equal("_Kf1SunStrength", Kf1Light.SunStrengthProperty);
        Assert.Equal("_Kf1Fill", Kf1Light.SunFillProperty);
        Assert.Equal("_Kf1Lighting", Kf1Light.LightingProperty);
        Assert.Equal("MegabonkLevels/KF1 Surface", Kf1Light.ShaderName);
    }
}
