cbuffer SpawnFogParam : register(b4)
{
    float progress;      // 0.0（霧に溶けている）～ 1.0（完全実体化）
    float time;          // 霧のゆらめき用経過時間
    float edgeWidth;     // 霧の境界の太さ
    float dummy;
    float4 fogColor;     // 黒紫のベース霧色
    float4 fogEdgeColor; // 境界の発光する紫
};

struct PS_INPUT
{
    float4 pos : SV_POSITION;
    float4 dif : COLOR0;
    float4 spc : COLOR1;
    float2 uv  : TEXCOORD0;
};

Texture2D diffuseTexture : register(t0);
SamplerState diffuseSampler : register(s0);

// 2D座標から0.0〜1.0の擬似乱数を返す
float Hash21(float2 p)
{
    p = frac(p * float2(123.34f, 456.21f));
    p += dot(p, p + 45.32f);
    return frac(p.x * p.y);
}

// 滑らかな霧ノイズ（バリューノイズ）
float SmoothNoise(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = f * f * (3.0f - 2.0f * f);

    float a = Hash21(i);
    float b = Hash21(i + float2(1.0f, 0.0f));
    float c = Hash21(i + float2(0.0f, 1.0f));
    float d = Hash21(i + float2(1.0f, 1.0f));

    return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
}

float4 main(PS_INPUT input) : SV_TARGET0
{
    float4 texColor = diffuseTexture.Sample(diffuseSampler, input.uv);
    float3 modelRgb = texColor.rgb * input.dif.rgb;

    // 画面座標ベースの安定した霧ノイズ（上方向へゆっくり立ち昇る）
    float2 mistUv = input.pos.xy * 0.025f + float2(sin(time * 0.8f) * 0.4f, time * 1.1f);
    float mistNoise = SmoothNoise(mistUv) * 0.65f + SmoothNoise(mistUv * 2.2f) * 0.35f;

    // 0.0→1.0 に向かって黒紫の靄が晴れて実体化する係数
    float reveal = saturate((progress * 1.05f) - ((1.0f - mistNoise) * 0.35f));
    float mistCover = 1.0f - smoothstep(0.35f, 0.98f, reveal);

    // 出現初期は暗紫、境界付近は淡い紫に染める
    float3 mistTint = lerp(fogColor.rgb, fogEdgeColor.rgb, mistNoise * 0.75f);
    float3 finalRgb = lerp(modelRgb, mistTint, mistCover * 0.92f);
    float finalAlpha = texColor.a * smoothstep(0.15f, 0.98f, progress);

    return float4(finalRgb, finalAlpha);
}
