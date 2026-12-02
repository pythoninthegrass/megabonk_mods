Shader "MegabonkLevels/KF1 Surface"
{
    Properties
    {
        _MainTex ("Diffuse", 2D) = "white" {}
        _OpacityTex ("Opacity", 2D) = "white" {}
        _EmissionTex ("Self illumination", 2D) = "black" {}
        _EmissionMask ("Self illumination mask", 2D) = "white" {}
        _SeparateOpacity ("Separate opacity", Float) = 0
        _HasEmission ("Has emission", Float) = 0
        _MaskedEmission ("Masked emission", Float) = 0
        _UvPanU ("U pan (rate, phase, amplitude)", Vector) = (0, 0, 0, 0)
        _UvPanV ("V pan (rate, phase, amplitude)", Vector) = (0, 0, 0, 0)
        _Cutoff ("Alpha cutoff", Float) = 0
        _UseAlpha ("Use alpha", Float) = 0
        _Cull ("Cull", Float) = 2
        _DepthWrite ("Depth write", Float) = 1
        _DstBlend ("Destination blend", Float) = 0
        _SrcBlend ("Source blend", Float) = 1
        _BlendFog ("Blend neutral fog", Color) = (0, 0, 0, 0)
        _CustomFog ("Use blend neutral fog", Float) = 0
        _Kf1FogColor ("Zone fog color", Color) = (0, 0, 0, 1)
        _Kf1FogRange ("Zone fog start, end (m)", Vector) = (0, 1, 0, 0)
        _Kf1SunDir ("Sun direction", Vector) = (0, 1, 0, 0)
        _Kf1SunColor ("Sun color", Color) = (1, 1, 1, 1)
        _Kf1SunStrength ("Sun strength", Float) = 0
        _Kf1Ambient ("Ambient floor", Range(0, 1)) = 1
        _Kf1AmbientGlow ("Actor ambient glow", Range(0, 1)) = 0
        _Kf1Fill ("Shadowed sun share", Range(0, 1)) = 0.5
        _Kf1Lighting ("Zone lighting", Float) = 0
        _Kf1FogWeighted ("Scale fog by vertex weight", Float) = 0
        _Kf1Sky ("Camera-relative sky piece", Float) = 0
        _Kf1DiffuseGain ("Linear diffuse gain", Float) = 1
        _Kf1FogGain ("Linear fog color gain", Float) = 1
        _Kf1SkyTint ("Sky zone light", Color) = (1, 1, 1, 1)
        _Kf1SunGlow ("Sun glow color at full weight", Color) = (1, 1, 1, 0)
        _Kf1SunGlowShape ("Sun glow azimuth power, amplitude", Vector) = (1, 1, 0, 0)
        _Kf1SunGlowBand ("Sun glow band center, width in sine of elevation", Vector) = (0, 1, 0, 0)
        _Kf1SunGlowDirection ("Sun glow azimuth", Vector) = (0, 0, 0, 0)
    }
    SubShader
    {
        Tags { "RenderType"="Opaque" }
        Pass
        {
            Cull [_Cull]
            ZWrite [_DepthWrite]
            Blend [_SrcBlend] [_DstBlend]

            CGPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_fog
            #include "UnityCG.cginc"

            struct Varyings
            {
                float4 pos : SV_POSITION;
                float4 uv : TEXCOORD0;
                fixed4 color : COLOR;
                float3 worldPos : TEXCOORD2;
                float3 worldNormal : TEXCOORD3;
                UNITY_FOG_COORDS(4)
            };

            sampler2D _MainTex, _OpacityTex, _EmissionTex, _EmissionMask;
            float4 _UvPanU, _UvPanV;
            half _Cutoff, _UseAlpha, _SeparateOpacity, _HasEmission, _MaskedEmission, _CustomFog;
            fixed4 _BlendFog;
            fixed4 _Kf1FogColor, _Kf1SunColor, _Kf1SkyTint;
            fixed4 _Kf1SunGlow;
            float4 _Kf1FogRange, _Kf1SunDir, _Kf1SunGlowShape, _Kf1SunGlowBand, _Kf1SunGlowDirection;
            half _Kf1SunStrength, _Kf1Ambient, _Kf1Lighting, _Kf1Fill, _Kf1FogWeighted, _Kf1Sky;
            half _Kf1DiffuseGain, _Kf1FogGain;

            Varyings vert(appdata_full v)
            {
                Varyings o;
                float3 world = mul(unity_ObjectToWorld, v.vertex).xyz;
                if (_Kf1Sky)
                {
                    // UE2 draws the sky zone with the viewer at its origin and only the view rotation applied, so the
                    // baked offsets ride on the camera. Sitting on the far plane keeps every world surface in front.
                    world = mul((float3x3)unity_ObjectToWorld, v.vertex.xyz) + _WorldSpaceCameraPos;
                }
                o.pos = mul(UNITY_MATRIX_VP, float4(world, 1));
                if (_Kf1Sky)
                {
#if defined(UNITY_REVERSED_Z)
                    o.pos.z = 0;
#else
                    o.pos.z = o.pos.w;
#endif
                }
                float2 phase = frac(_Time.y * float2(_UvPanU.x, _UvPanV.x)) + float2(_UvPanU.y, _UvPanV.y);
                float2 offset = sin(phase * UNITY_TWO_PI) * float2(_UvPanU.z, _UvPanV.z);
                o.uv = float4(v.texcoord.xy, v.texcoord.xy + offset);
                o.color = v.color;
                o.worldPos = world;
                o.worldNormal = UnityObjectToWorldNormal(v.normal);
                UNITY_TRANSFER_FOG(o, o.pos);
                return o;
            }

            fixed4 frag(Varyings i) : SV_Target
            {
                fixed4 diffuse = tex2D(_MainTex, i.uv.zw);
                half opacity = diffuse.a;
                if (_SeparateOpacity)
                    opacity = tex2D(_OpacityTex, i.uv.xy).a;
                fixed4 result = fixed4(diffuse.rgb * i.color.rgb * _Kf1DiffuseGain, lerp(1, opacity * i.color.a, _UseAlpha));
                clip(result.a - _Cutoff);
                if (_Kf1Lighting)
                {
                    // UE2 bakes the sun into a lightmap the port cannot read: one Lambert term over an ambient floor,
                    // with a share of it left on faces turned away so card foliage does not go black.
                    half facing = dot(normalize(i.worldNormal), _Kf1SunDir.xyz);
                    half sun = (saturate(facing) + saturate(-facing) * _Kf1Fill) * _Kf1SunStrength;
                    result.rgb *= _Kf1Ambient + _Kf1SunColor.rgb * sun;
                }
                if (_Kf1Sky)
                {
                    result.rgb *= _Kf1SkyTint.rgb;
                    // UE2 paints the sun's warmth in a band of sky just above the terrain line, in the Sunlight beam's
                    // bearing rather than along the beam, and multiplies it into the dome in linear light.
                    float3 ray = normalize(i.worldPos - _WorldSpaceCameraPos);
                    float planar = sqrt(max(dot(ray.xz, ray.xz), 1e-6));
                    half facing = saturate(dot(ray.xz / planar, _Kf1SunGlowDirection.xz));
                    float reach = (abs(ray.y) - _Kf1SunGlowBand.x) / max(_Kf1SunGlowBand.y, 1e-2);
                    half band = exp(-0.5 * min(reach * reach, 40.0));
                    half glow = band * pow((float)facing, _Kf1SunGlowShape.x) * _Kf1SunGlowShape.y;
                    result.rgb *= 1 + glow * (_Kf1SunGlow.rgb - 1);
                }
                if (_HasEmission)
                {
                    half mask = _MaskedEmission ? tex2D(_EmissionMask, i.uv.xy).a : 1;
                    result.rgb = lerp(result.rgb, tex2D(_EmissionTex, i.uv.xy).rgb, mask);
                }
                if (_Kf1Lighting)
                {
                    // Every zone in Mountain Pass fogs from a negative start, so no surface is ever free of fog.
                    // A band with no span means the level asked for none.
                    if (_Kf1FogRange.y > _Kf1FogRange.x)
                    {
                        half fog = saturate((distance(i.worldPos, _WorldSpaceCameraPos) - _Kf1FogRange.x) / (_Kf1FogRange.y - _Kf1FogRange.x));
                        // Terrain passes sum and carry their splat weight in the vertex color, so the fog scales by it too.
                        half fogWeight = lerp(1, i.color.r, _Kf1FogWeighted) * _Kf1FogGain;
                        result.rgb = lerp(result.rgb, _Kf1FogColor.rgb * fogWeight, fog);
                    }
                }
                UNITY_APPLY_FOG_COLOR(i.fogCoord, result, lerp(unity_FogColor, _BlendFog, _CustomFog));
                return result;
            }
            ENDCG
        }
    }
}
