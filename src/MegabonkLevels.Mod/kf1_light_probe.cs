using System;
using System.Text.Json.Nodes;
using UnityEngine;

namespace MegabonkLevels;

// The Unity side of the key-light probe: walks the loaded materials and writes the three properties
// the pack's own builder binds, so a probe can vary the key light without rebuilding the bundle.
static class Kf1LightProbe
{
    public static JsonObject Apply(Kf1LightArgs args, Action<string> log)
    {
        var written = 0;
        Material sample = null;

        foreach (var material in Resources.FindObjectsOfTypeAll<Material>())
        {
            if (material == null || material.shader == null)
            {
                continue;
            }

            if (!Kf1Light.WritesTo(Facts(material)))
            {
                continue;
            }

            sample ??= material;
            if (args.Ambient.HasValue)
            {
                material.SetFloat(Kf1Light.AmbientProperty, args.Ambient.Value);
            }

            if (args.SunStrength.HasValue)
            {
                material.SetFloat(Kf1Light.SunStrengthProperty, args.SunStrength.Value);
            }

            if (args.SunFill.HasValue)
            {
                material.SetFloat(Kf1Light.SunFillProperty, args.SunFill.Value);
            }

            written++;
        }

        var result = new JsonObject { ["ok"] = true, ["materials"] = written };
        if (sample != null)
        {
            result["ambient"] = Round(sample.GetFloat(Kf1Light.AmbientProperty));
            result["sunStrength"] = Round(sample.GetFloat(Kf1Light.SunStrengthProperty));
            result["sunFill"] = Round(sample.GetFloat(Kf1Light.SunFillProperty));
        }

        log($"DevHarness: kf1-light touched {written} material(s): ambient={Shown(args.Ambient)} sunStrength={Shown(args.SunStrength)} sunFill={Shown(args.SunFill)}.");
        return result;
    }

    static string Shown(float? value) => value?.ToString() ?? "read";

    static Kf1MaterialFacts Facts(Material material)
    {
        var hasSun = material.HasProperty(Kf1Light.SunStrengthProperty);
        return new Kf1MaterialFacts(
            material.shader.name,
            material.HasProperty(Kf1Light.AmbientProperty),
            hasSun,
            material.HasProperty(Kf1Light.SunFillProperty),
            material.HasProperty(Kf1Light.LightingProperty),
            material.HasProperty(Kf1Light.SkyProperty) && material.GetFloat(Kf1Light.SkyProperty) > 0f,
            hasSun ? material.GetFloat(Kf1Light.SunStrengthProperty) : 0f);
    }

    static double Round(float value) => Math.Round(value, 4, MidpointRounding.AwayFromZero);
}
