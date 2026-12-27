using System;
using System.Globalization;
using System.IO;
using HarmonyLib;
using Il2CppInterop.Runtime.InteropTypes;
using UnityEngine;

namespace MegabonkLevels;

// Opt-in development measurement of the terrain seed, noise call and mesh-input grid.
public static class TerrainSeedPatch
{
    private static ModLogger _logger;
    private static string _stage;
    private static int _seed;

    public static void Install(ModLogger logger)
    {
        _logger = logger;
        if (TerrainSeedMeasurement.IsEnabled)
        {
            _logger?.Msg("TerrainSeed: measurement enabled; a seeded harness load pins the terrain generation seed.");
        }
    }

    // Reissue with a value argument: ref-argument mutation corrupts this native interop call.
    [HarmonyPatch(typeof(MapGenerator), nameof(MapGenerator.GenerateMap), new[] { typeof(MapData), typeof(StageData), typeof(int) })]
    private static class GenerateMapSeedsTheTerrain
    {
        private static bool _pinnedCall;

        private static bool Prefix(MapData mapData, StageData stageData, int seed, MapGenerator __instance)
        {
            if (!TerrainSeedMeasurement.IsEnabled)
            {
                return true;
            }

            _stage = Stage(stageData);
            _seed = seed;
            if (_pinnedCall)
            {
                return true;
            }

            var pin = TerrainSeedMeasurement.TakePin();
            if (!pin.HasValue)
            {
                _logger?.Msg($"TerrainSeed: seed={seed} left to the game stage={Stage(stageData)}");
                return true;
            }

            _logger?.Msg($"TerrainSeed: pinned seed={pin.Value} (the game rolled {seed}) stage={Stage(stageData)}");
            _pinnedCall = true;
            try
            {
                __instance.GenerateMap(mapData, stageData, pin.Value);
            }
            finally
            {
                _pinnedCall = false;
            }

            return false;
        }
    }

    // Ground truth that the seed reached the noise function, which seeds System.Random per octave and reads no other
    // randomness source: the same seed and the same noise settings can only produce one grid.
    [HarmonyPatch(typeof(Noise), nameof(Noise.GenerateNoiseMap))]
    private static class NoiseUsesTheSeededGrid
    {
        private static void Prefix(
            int seed,
            float scale,
            int octaves,
            float persistance,
            float lacunarity,
            float blend,
            float blendStrength)
        {
            if (!TerrainSeedMeasurement.IsEnabled)
            {
                return;
            }

            _logger?.Msg($"TerrainSeed: noise seed={seed} scale={scale:0.####} octaves={octaves}"
                         + $" persistance={persistance:0.####} lacunarity={lacunarity:0.####}"
                         + $" blend={blend:0.####} blendStrength={blendStrength:0.####}");
        }
    }

    // Capture the actual mesh input; generator fields are only corroborating reads.
    [HarmonyPatch(typeof(global::MeshGenerator), nameof(global::MeshGenerator.GenerateTerrainMesh))]
    private static class HashesTheTerrainGrid
    {
        private static void Prefix(Il2CppObjectBase heightMap)
        {
            if (!TerrainSeedMeasurement.IsEnabled)
            {
                return;
            }

            var generator = MapGenerator.Instance ?? UnityEngine.Object.FindObjectOfType<MapGenerator>();
            _logger?.Msg($"TerrainSeed: mesh from generator={generator?.name ?? "<none>"} chunkSize={MapGenerator.mapChunkSize}");
            Dump("noise", Hash("meshArgument", heightMap));
            Hash("heightMap", generator?.heightMap);
            Hash("staticNoiseMap", MapGenerator.staticNoiseMap);
        }
    }

    // The mesh the game built from that grid, before its transform scale.
    [HarmonyPatch(typeof(global::MeshGenerator), nameof(global::MeshGenerator.GenerateTerrainMesh))]
    private static class DumpsTheTerrainMesh
    {
        private static void Postfix(MeshData __result)
        {
            if (!TerrainSeedMeasurement.IsEnabled || __result?.vertices == null)
            {
                return;
            }

            var vertices = __result.vertices;
            var values = new float[vertices.Length * 3];
            for (var i = 0; i < vertices.Length; i++)
            {
                var vertex = vertices[i];
                values[i * 3] = vertex.x;
                values[(i * 3) + 1] = vertex.y;
                values[(i * 3) + 2] = vertex.z;
            }

            Dump("vertices", values);

            var triangles = __result.triangles;
            var first = new string[Math.Min(6, triangles.Length)];
            for (var i = 0; i < first.Length; i++)
            {
                first[i] = triangles[i].ToString(CultureInfo.InvariantCulture);
            }

            _logger?.Msg($"TerrainSeed: mesh vertices={vertices.Length} triangles={triangles.Length / 3}"
                         + $" first={string.Join(",", first)}");
        }
    }

    static void Dump(string kind, float[] values)
    {
        if (values == null)
        {
            return;
        }

        try
        {
            var folder = Path.Combine(ModPaths.UserDataDirectory, TerrainCapture.Directory);
            System.IO.Directory.CreateDirectory(folder);
            var file = TerrainCapture.FileName(_stage, _seed, kind);
            File.WriteAllBytes(Path.Combine(folder, file), TerrainCapture.Bytes(values));
            _logger?.Msg($"TerrainSeed: wrote {file} values={values.Length}");
        }
        catch (Exception e)
        {
            _logger?.Warning($"TerrainSeed: capture {kind} failed: {e.Message}");
        }
    }

    static float[] Hash(string label, Il2CppInterop.Runtime.InteropTypes.Il2CppObjectBase grid)
    {
        var cells = TerrainGrid.Read(grid, expectedCells: 0, out var via);
        var hash = TerrainHash.Of(cells, out var cellCount);
        var pointer = grid == null || grid.Pointer == IntPtr.Zero ? "<null>" : $"0x{grid.Pointer.ToInt64():X}";
        var summary = TerrainGridLayout.Of(cells);
        var range = summary is not { } stats
            ? string.Empty
            : $" min={stats.Min.ToString("F4", CultureInfo.InvariantCulture)}"
              + $" max={stats.Max.ToString("F4", CultureInfo.InvariantCulture)}"
              + $" mean={stats.Mean.ToString("F4", CultureInfo.InvariantCulture)}";
        _logger?.Msg($"TerrainSeed: {label} hash={(hash ?? "<none>")} cells={cellCount} read={via} ptr={pointer}{range}");
        return cells;
    }

    static string Stage(StageData stageData)
    {
        return stageData == null ? "<none>" : stageData.name ?? "<unnamed>";
    }
}
