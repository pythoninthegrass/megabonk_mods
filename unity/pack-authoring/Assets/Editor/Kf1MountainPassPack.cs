using System;
using System.Collections.Generic;
using System.IO;
using UnityEditor;
using UnityEngine;
using UnityEngine.Rendering;

public static class Kf1MountainPassPack
{
    const string PackDirectory = "Assets/Kf1MountainPass";
    const string BundleName = "kf1";
    const string AssetName = "MountainPass";
    const int GroundLayer = 8;

    public static void Build()
    {
        var output = PackBuilder.ArgValue("-packOutput");
        var source = Path.GetFullPath(Path.Combine(Application.dataPath, "../../../.tools/kf1"));
        var data = JsonUtility.FromJson<PackData>(File.ReadAllText(Path.Combine(source, "mesh.json")));
        var lighting = LoadLighting(source);
        Debug.Log(lighting == null
            ? "Kf1MountainPassPack: no lighting.json, materials keep unlit shading"
            : $"Kf1MountainPassPack: zone lighting ambient {lighting.ambient:F3} sun {lighting.sunStrength:F3} " +
              $"fill {lighting.sunFill:F3} fog end {lighting.fogEnd:F1} m");
        AssetDatabase.DeleteAsset(PackDirectory);
        Directory.CreateDirectory(PackDirectory);
        AssetDatabase.Refresh();

        var shader = Shader.Find("MegabonkLevels/KF1 Surface");
        if (shader == null)
            throw new InvalidOperationException("KF1 surface shader is missing");
        var materials = new List<Material>();
        var textures = new Dictionary<(string, int, int, int, bool, bool), Texture2D>();
        var added = 0;
        foreach (var spec in data.materials)
        {
            var material = new Material(shader) { name = spec.name ?? $"Material{materials.Count}" };
            Bind("_MainTex", spec.texture);
            Bind("_OpacityTex", spec.opacityTexture);
            Bind("_EmissionTex", spec.emissionTexture);
            Bind("_EmissionMask", spec.emissionMaskTexture);
            material.SetFloat("_SeparateOpacity", string.IsNullOrEmpty(spec.opacityTexture) ? 0 : 1);
            material.SetFloat("_HasEmission", string.IsNullOrEmpty(spec.emissionTexture) ? 0 : 1);
            material.SetFloat("_MaskedEmission", string.IsNullOrEmpty(spec.emissionMaskTexture) ? 0 : 1);
            material.SetFloat("_Kf1AmbientGlow", spec.ambientGlow / 255f);
            // Measured in native captures with the sky ring isolated: its texture's 49/48/46 lands on the veil's
            // 97/95/91. The two world fog sheets move no pixel by more than 16 when hidden, so they take no gain.
            material.SetFloat("_Kf1DiffuseGain", spec.skyFogRing ? 4f : 1f);
            if (spec.uvPan?.Length == 6)
            {
                material.SetVector("_UvPanU", new Vector4(spec.uvPan[0], spec.uvPan[2], spec.uvPan[4], 0));
                material.SetVector("_UvPanV", new Vector4(spec.uvPan[1], spec.uvPan[3], spec.uvPan[5], 0));
            }
            // The pitched ring copy veils the valley floor from the inside, so the veil is never back-face culled.
            material.SetFloat("_Cull", (float)(spec.doubleSided || spec.skyFogRing ? CullMode.Off : CullMode.Back));
            material.SetFloat("_Cutoff", spec.alphaCutoff);
            material.SetFloat("_UseAlpha", UsesAlpha(spec) ? 1 : 0);
            if (spec.alphaCoverage && spec.alphaMode is not ("MASK" or "BLEND"))
                material.SetFloat("_Cutoff", 0.5f);
            if (spec.alphaMode == "MASK")
                material.renderQueue = (int)RenderQueue.AlphaTest;
            var blend = spec.alphaMode switch
            {
                "BLEND" => (BlendMode.SrcAlpha, BlendMode.OneMinusSrcAlpha, Color.clear),
                "TRANSLUCENT" => (BlendMode.One, BlendMode.OneMinusSrcColor, Color.clear),
                "MODULATE" => (BlendMode.DstColor, BlendMode.SrcColor, Color.gray),
                "BRIGHTEN" => (BlendMode.One, BlendMode.One, Color.clear),
                "DARKEN" => (BlendMode.Zero, BlendMode.OneMinusSrcColor, Color.clear),
                "INVISIBLE" => (BlendMode.Zero, BlendMode.One, Color.clear),
                _ => ((BlendMode, BlendMode, Color)?)null,
            };
            if (blend is { } transparent)
            {
                material.SetFloat("_SrcBlend", (float)transparent.Item1);
                material.SetFloat("_DstBlend", (float)transparent.Item2);
                material.SetFloat("_DepthWrite", 0);
                material.SetColor("_BlendFog", transparent.Item3);
                if (spec.alphaMode != "BLEND")
                    material.SetFloat("_CustomFog", 1);
                material.renderQueue = (int)RenderQueue.Transparent;
            }
            if (spec.alphaMode == "ADD")
            {
                // A terrain layer over the base one. Addition does not care about order, so each layer only has to
                // pass the base's depth, which equal-depth LEqual does. ZWrite stays on to keep the surface solid.
                material.SetFloat("_SrcBlend", (float)BlendMode.One);
                material.SetFloat("_DstBlend", (float)BlendMode.One);
                material.renderQueue = (int)RenderQueue.Geometry + ++added;
            }
            if (spec.depthWrite is "On" or "Off")
                material.SetFloat("_DepthWrite", spec.depthWrite == "On" ? 1 : 0);
            if (spec.sky)
            {
                // Never writes depth and pinned to the far plane in the shader, so every opaque world surface wins the
                // depth test the way the native sky zone sits behind the map. Past the opaque range, because the game's
                // own skybox draws after it and would paint over a sky queued before. The ring goes last so the veil
                // covers the dome and the backdrop.
                material.SetFloat("_Kf1Sky", 1);
                material.SetFloat("_DepthWrite", 0);
                material.renderQueue = (int)RenderQueue.GeometryLast + 1
                    + (spec.alphaMode == "OPAQUE" ? 0 : spec.alphaMode == "MASK" ? 1 : 2)
                    + (spec.skyFogRing ? 1 : 0);
                if (lighting != null)
                    BindFog(material, lighting.skyFogColor, lighting.skyFogStart, lighting.skyFogEnd);
                if (!spec.skyFogRing && lighting?.skyTint?.Length == 3)
                    material.SetColor("_Kf1SkyTint", new Color(lighting.skyTint[0], lighting.skyTint[1], lighting.skyTint[2]));
                if (!spec.skyFogRing && lighting?.sunGlowColor?.Length == 3 && lighting.sunGlowDirection?.Length == 3 && lighting.sunGlowShape?.Length == 2
                    && lighting.sunGlowBand?.Length == 2)
                {
                    material.SetColor("_Kf1SunGlow", new Color(lighting.sunGlowColor[0], lighting.sunGlowColor[1], lighting.sunGlowColor[2]));
                    material.SetVector("_Kf1SunGlowShape", new Vector4(lighting.sunGlowShape[0], lighting.sunGlowShape[1], 0, 0));
                    material.SetVector("_Kf1SunGlowBand", new Vector4(lighting.sunGlowBand[0], lighting.sunGlowBand[1], 0, 0));
                    material.SetVector("_Kf1SunGlowDirection", new Vector4(lighting.sunGlowDirection[0], lighting.sunGlowDirection[1], lighting.sunGlowDirection[2], 0));
                }
            }
            // Overlays, water and the fog sheets draw what their texture says; only world surfaces take the zone's light.
            // The terrain's additive layers are the exception: their weights sum to one, so one scalar on every pass is
            // that scalar applied once, and skipping them left the ground unlit and unfogged wherever a layer paints.
            if (lighting != null && !spec.sky && !spec.selfLit && (string.IsNullOrEmpty(spec.alphaMode) || spec.alphaMode is "OPAQUE" or "MASK" or "ADD"))
                BindLighting(material, lighting);
            if (lighting != null && spec.selfLit)
                BindFog(material, lighting.fogColor, lighting.fogStart, lighting.fogEnd);
            material.SetFloat("_Kf1FogWeighted", spec.weightedFog ? 1 : 0);
            AssetDatabase.CreateAsset(material, $"{PackDirectory}/Material{materials.Count}.mat");
            materials.Add(material);

            void Bind(string property, string file)
            {
                if (!string.IsNullOrEmpty(file))
                    material.SetTexture(property, LoadTexture(source, spec, file, textures));
            }
        }

        var root = new GameObject(AssetName) { layer = GroundLayer };
        var prefab = $"{PackDirectory}/{AssetName}.prefab";
        try
        {
            var collider = root.AddComponent<MeshCollider>();
            collider.sharedMesh = SaveMesh(data.collision, "Collision");
            foreach (var wall in data.perimeter)
            {
                var part = new GameObject("ArenaBoundary") { layer = GroundLayer };
                part.transform.SetParent(root.transform, false);
                part.transform.localPosition = new Vector3(wall.center[0], wall.center[1], wall.center[2]);
                part.transform.localRotation = Quaternion.Euler(0, wall.yaw, 0);
                part.AddComponent<BoxCollider>().size = new Vector3(wall.size[0], wall.size[1], wall.size[2]);
            }
            var meshId = 0;
            foreach (var node in data.meshes)
            {
                var group = new GameObject(node.name);
                group.transform.SetParent(root.transform, false);
                foreach (var primitive in node.primitives)
                {
                    var part = new GameObject($"Material{primitive.material}");
                    part.transform.SetParent(group.transform, false);
                    part.AddComponent<MeshFilter>().sharedMesh = SaveMesh(primitive, $"Mesh{meshId++}", lit: true, sky: node.sky);
                    part.AddComponent<MeshRenderer>().sharedMaterial = materials[primitive.material];
                }
            }
            PrefabUtility.SaveAsPrefabAsset(root, prefab, out var success);
            if (!success)
                throw new InvalidOperationException($"Failed to save the {AssetName} prefab");
        }
        finally
        {
            UnityEngine.Object.DestroyImmediate(root);
        }

        AssetDatabase.SaveAssets();
        var assets = new List<string> { prefab };
        PackBuilder.BuildNamedBundle(BundleName, assets, BuildTarget.StandaloneWindows64, Path.Combine(output, "windows"));
        PackBuilder.BuildNamedBundle(BundleName, assets, BuildTarget.StandaloneLinux64, Path.Combine(output, "linux"));
    }

    static ZoneLighting LoadLighting(string source)
    {
        var file = Path.Combine(source, "lighting.json");
        return File.Exists(file) ? JsonUtility.FromJson<ZoneLighting>(File.ReadAllText(file)) : null;
    }

    // UE2 bakes its sun and ambient into a lightmap the port cannot read, so the zone's settings come back as one
    // Lambert term over an ambient floor, a share of it on shadowed faces, plus the zone's own linear fog band.
    static void BindLighting(Material material, ZoneLighting lighting)
    {
        SetFog(material, lighting.fogColor, lighting.fogStart, lighting.fogEnd);
        if (lighting.sunDirection?.Length == 3 && lighting.sunColor?.Length == 3 && lighting.sunStrength > 0)
        {
            material.SetVector("_Kf1SunDir", new Vector4(lighting.sunDirection[0], lighting.sunDirection[1], lighting.sunDirection[2], 0));
            material.SetColor("_Kf1SunColor", new Color(lighting.sunColor[0], lighting.sunColor[1], lighting.sunColor[2]));
            material.SetFloat("_Kf1SunStrength", lighting.sunStrength);
        }
        material.SetFloat("_Kf1Ambient", lighting.ambient > 0 ? lighting.ambient : 1);
        material.SetFloat("_Kf1Fill", lighting.sunFill > 0 ? lighting.sunFill : 0.5f);
        material.SetFloat("_Kf1Lighting", 1);
    }

    static void SetFog(Material material, float[] color, float start, float end)
    {
        if (color?.Length != 3 || end <= start)
            return;
        material.SetColor("_Kf1FogColor", new Color(color[0], color[1], color[2]));
        material.SetVector("_Kf1FogRange", new Vector4(start, end, 0, 0));
    }

    // Fog with no sun term: the lighting multiplier is one, so the surface keeps the color its texture asks for.
    static void BindFog(Material material, float[] color, float start, float end)
    {
        SetFog(material, color, start, end);
        material.SetFloat("_Kf1Ambient", 1);
        material.SetFloat("_Kf1Lighting", 1);
    }

    static bool UsesAlpha(MaterialData spec) =>
        spec.alphaCutoff > 0
        || spec.alphaCoverage
        || spec.alphaMode is "MASK" or "BLEND" or "TRANSLUCENT" or "MODULATE" or "BRIGHTEN" or "DARKEN";

    static Texture2D LoadTexture(string source, MaterialData spec, string texturePath, Dictionary<(string, int, int, int, bool, bool), Texture2D> textures)
    {
        // A cutout keeps its keyed background in the texture's own alpha, whether umodel wrote it (masked props) or
        // the converter did (keyed PNGs, coverage sheets). Unity drops the channel of an import that does not ask.
        var alpha = spec.colorKey?.Length == 3 || UsesAlpha(spec);
        var key = (texturePath, spec.wrapS, spec.wrapT, spec.magFilter, spec.tiled, alpha);
        if (textures.TryGetValue(key, out var texture))
            return texture;
        var file = Path.Combine(source, texturePath);
        if (!File.Exists(file))
            throw new FileNotFoundException($"Material '{spec.name}' needs texture '{texturePath}', which is not under {source}", file);
        var path = $"{PackDirectory}/Texture{textures.Count}{Path.GetExtension(file)}";
        File.Copy(file, path, true);
        AssetDatabase.ImportAsset(path);
        var importer = (TextureImporter)AssetImporter.GetAtPath(path);
        importer.mipmapEnabled = spec.tiled;
        importer.textureCompression = TextureImporterCompression.Uncompressed;
        importer.npotScale = TextureImporterNPOTScale.None;
        importer.filterMode = spec.magFilter == 9728 ? FilterMode.Point : FilterMode.Bilinear;
        importer.wrapModeU = Wrap(spec.wrapS);
        importer.wrapModeV = Wrap(spec.wrapT);
        if (alpha)
        {
            importer.alphaSource = TextureImporterAlphaSource.FromInput;
            importer.alphaIsTransparency = true;
        }
        importer.SaveAndReimport();
        texture = AssetDatabase.LoadAssetAtPath<Texture2D>(path);
        textures.Add(key, texture);
        return texture;
    }

    static TextureWrapMode Wrap(int mode) => mode switch
    {
        33071 => TextureWrapMode.Clamp,
        33648 => TextureWrapMode.Mirror,
        _ => TextureWrapMode.Repeat,
    };

    static Mesh SaveMesh(Geometry data, string name, bool lit = false, bool sky = false)
    {
        var vertices = new Vector3[data.positions.Length / 3];
        for (var i = 0; i < vertices.Length; i++)
            vertices[i] = new Vector3(data.positions[3 * i], data.positions[3 * i + 1], data.positions[3 * i + 2]);
        var mesh = new Mesh { name = name, indexFormat = vertices.Length > 65535 ? IndexFormat.UInt32 : IndexFormat.UInt16 };
        mesh.vertices = vertices;
        mesh.triangles = data.indices;
        if (data.uv?.Length > 0)
        {
            var uv = new Vector2[vertices.Length];
            for (var i = 0; i < uv.Length; i++)
                uv[i] = new Vector2(data.uv[2 * i], data.uv[2 * i + 1]);
            mesh.uv = uv;
        }
        if (data.rgba?.Length > 0)
        {
            var colors = new Color32[vertices.Length];
            for (var i = 0; i < colors.Length; i++)
                colors[i] = new Color32((byte)data.rgba[4 * i], (byte)data.rgba[4 * i + 1], (byte)data.rgba[4 * i + 2], (byte)data.rgba[4 * i + 3]);
            mesh.colors32 = colors;
        }
        if (sky)
            mesh.bounds = new Bounds(Vector3.zero, Vector3.one * 100000f);  // Drawn at the camera, so culling by baked position would drop it.
        if (lit)
            mesh.RecalculateNormals();  // The export carries UE2's lighting coords, not normals, and the sun term needs normals.
        AssetDatabase.CreateAsset(mesh, $"{PackDirectory}/{name}.asset");
        return mesh;
    }

    [Serializable]
    class PackData
    {
        public Node[] meshes;
        public MaterialData[] materials;
        public Geometry collision;
        public Barrier[] perimeter;
    }

    [Serializable]
    class Barrier
    {
        public float[] center;
        public float[] size;
        public float yaw;
    }

    [Serializable]
    class Node
    {
        public string name;
        public bool sky;
        public Geometry[] primitives;
    }

    [Serializable]
    class Geometry
    {
        public float[] positions;
        public int[] indices;
        public float[] uv;
        public int[] rgba;
        public int material;
    }

    [Serializable]
    class ZoneLighting
    {
        public float[] fogColor;
        public float fogStart;
        public float fogEnd;
        public float[] sunDirection;
        public float[] sunColor;
        public float sunStrength;
        public float ambient;
        public float sunFill;
        public float[] skyFogColor;
        public float skyFogStart;
        public float skyFogEnd;
        public float[] skyTint;
        public float[] sunGlowColor;
        public float[] sunGlowDirection;
        public float[] sunGlowShape;
        public float[] sunGlowBand;
    }

    [Serializable]
    class MaterialData
    {
        public string name;
        public string texture;
        public string opacityTexture;
        public string emissionTexture;
        public string emissionMaskTexture;
        public string alphaMode;
        public string depthWrite;
        public float alphaCutoff;
        public int[] colorKey;
        public bool alphaCoverage;
        public bool weightedFog;
        public bool sky;
        public bool skyFogRing;
        public bool selfLit;
        public int ambientGlow;
        public float[] uvPan;
        public bool doubleSided;
        public bool tiled;
        public int wrapS;
        public int wrapT;
        public int magFilter;
    }
}
