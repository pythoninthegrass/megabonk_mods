using System;
using System.Linq;

namespace MegabonkLevels;

// Raw float dumps of a measured terrain; the files hold game-derived data and stay local.
public static class TerrainCapture
{
    public const string Directory = "TerrainCapture";

    public static string FileName(string stage, int seed, string kind)
    {
        var safe = string.IsNullOrEmpty(stage)
            ? "unknown"
            : new string(stage.Select(c => char.IsLetterOrDigit(c) ? c : '_').ToArray());
        return $"{safe}-{seed}-{kind}.f32";
    }

    public static byte[] Bytes(float[] values)
    {
        var bytes = new byte[values.Length * sizeof(float)];
        Buffer.BlockCopy(values, 0, bytes, 0, bytes.Length);
        return bytes;
    }
}
