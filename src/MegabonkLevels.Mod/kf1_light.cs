namespace MegabonkLevels;

// What the probe can see of a material, read without touching UnityEngine so the rule is testable.
// SunStrength is zero on the pack's self-lit and fog-only surfaces, whose ambient is deliberately one.
public readonly record struct Kf1MaterialFacts(
    string Shader,
    bool HasAmbient,
    bool HasSunStrength,
    bool HasFill,
    bool HasLighting,
    bool Sky,
    float SunStrength);

public static class Kf1Light
{
    public const string ShaderName = "MegabonkLevels/KF1 Surface";

    public const string AmbientProperty = "_Kf1Ambient";

    public const string SunStrengthProperty = "_Kf1SunStrength";

    public const string SunFillProperty = "_Kf1Fill";

    public const string LightingProperty = "_Kf1Lighting";

    public const string SkyProperty = "_Kf1Sky";

    // The ambient floor and the shadowed share are shader Range(0,1); the sun is a plain float, so a probe can push a lit face past white.
    public const float AmbientMax = 1f;

    public const float SunFillMax = 1f;

    public const float SunStrengthMax = 4f;

    public static float MaximumFor(string property) => property switch
    {
        AmbientProperty => AmbientMax,
        SunFillProperty => SunFillMax,
        SunStrengthProperty => SunStrengthMax,
        _ => 0f,
    };

    public static bool Accepts(string property, float value)
    {
        float maximum = MaximumFor(property);

        return maximum > 0f && value >= 0f && value <= maximum;
    }

    // Surfaces the key light actually shapes: the pack's own shader, zone lighting on, a sun to shape, and not the dome.
    public static bool WritesTo(Kf1MaterialFacts facts) =>
        facts.Shader == ShaderName
        && facts.HasAmbient
        && facts.HasSunStrength
        && facts.HasFill
        && facts.HasLighting
        && !facts.Sky
        && facts.SunStrength > 0f;
}
