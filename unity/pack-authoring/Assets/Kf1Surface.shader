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
                UNITY_FOG_COORDS(1)
            };

            sampler2D _MainTex, _OpacityTex, _EmissionTex, _EmissionMask;
            float4 _UvPanU, _UvPanV;
            half _Cutoff, _UseAlpha, _SeparateOpacity, _HasEmission, _MaskedEmission, _CustomFog;
            fixed4 _BlendFog;

            Varyings vert(appdata_full v)
            {
                Varyings o;
                o.pos = UnityObjectToClipPos(v.vertex);
                float2 phase = frac(_Time.y * float2(_UvPanU.x, _UvPanV.x)) + float2(_UvPanU.y, _UvPanV.y);
                float2 offset = sin(phase * UNITY_TWO_PI) * float2(_UvPanU.z, _UvPanV.z);
                o.uv = float4(v.texcoord.xy, v.texcoord.xy + offset);
                o.color = v.color;
                UNITY_TRANSFER_FOG(o, o.pos);
                return o;
            }

            fixed4 frag(Varyings i) : SV_Target
            {
                fixed4 diffuse = tex2D(_MainTex, i.uv.zw);
                half opacity = diffuse.a;
                if (_SeparateOpacity)
                    opacity = tex2D(_OpacityTex, i.uv.xy).a;
                fixed4 result = fixed4(diffuse.rgb * i.color.rgb, lerp(1, opacity * i.color.a, _UseAlpha));
                clip(result.a - _Cutoff);
                if (_HasEmission)
                {
                    half mask = _MaskedEmission ? tex2D(_EmissionMask, i.uv.xy).a : 1;
                    result.rgb = lerp(result.rgb, tex2D(_EmissionTex, i.uv.xy).rgb, mask);
                }
                UNITY_APPLY_FOG_COLOR(i.fogCoord, result, lerp(unity_FogColor, _BlendFog, _CustomFog));
                return result;
            }
            ENDCG
        }
    }
}
