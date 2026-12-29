struct PS_INPUT
{
    float4 svPos : SV_POSITION;
    float2 uv : TEXCOORD0;
    float3 vwPos : TEXCOORD1;
    float3 normal : TEXCOORD2;
    float4 diffuse : COLOR0;
    float3 lightDir : TEXCOORD3;
    float3 lightAtPos : TEXCOORD4;
    float3 worldPos : TEXCOORD5;
};

cbuffer cbPixelLambert : register(b4)
{
    float4 DiffuseColor;
    float4 AmbientColor;
    float3 LightDirection;
    float Pad;

    float3 ZoneCenter;
    float ZoneRadius;
    float4 ZoneColor;

    float4 FogColor;
    float FogStart;
    float FogEnd;
    float FogHeightStart;
    float FogHeightEnd;
};

cbuffer cbPixelShadow : register(b5)
{
    row_major matrix LightViewProj;
    float  ShadowBias;
    float  ShadowStrength;
    float  ShadowMapSize;
    float  ShadowPadding;
};

Texture2D diffuseTexture : register(t0);
SamplerState diffuseSampler : register(s0);

Texture2D shadowMapTexture : register(t2);
SamplerState shadowSampler : register(s2);

float CalcShadowFactor(float3 worldPos)
{
    // ShadowMapSize が 0 以下のとき（シャドウマップ未設定時）は影なし扱い
    if (ShadowMapSize <= 0.0f)
    {
        return 1.0f;
    }

    float4 lightPos = mul(float4(worldPos, 1.0f), LightViewProj);
    float3 projCoords = lightPos.xyz / lightPos.w;

    // NDC(-1..1) -> UV(0..1)（DX系はY上下反転）
    float2 uv;
    uv.x = projCoords.x * 0.5f + 0.5f;
    uv.y = -projCoords.y * 0.5f + 0.5f;

    // 範囲外は影を落とさない
    if (uv.x < 0.0f || uv.x > 1.0f || uv.y < 0.0f || uv.y > 1.0f ||
        projCoords.z < 0.0f || projCoords.z > 1.0f)
    {
        return 1.0f;
    }

    float currentDepth = projCoords.z - ShadowBias;
    float texelSize = 1.0f / ShadowMapSize;
    float lit = 0.0f;

    // 3x3 PCF（ソフトシャドウ）
    [unroll]
    for (int y = -1; y <= 1; ++y)
    {
        [unroll]
        for (int x = -1; x <= 1; ++x)
        {
            float sampleDepth = shadowMapTexture.Sample(
                shadowSampler, uv + float2(x, y) * texelSize).r;
            lit += (currentDepth <= sampleDepth) ? 1.0f : 0.0f;
        }
    }
    lit /= 9.0f;

    return lerp(1.0f - ShadowStrength, 1.0f, lit);
}

float4 main(PS_INPUT input) : SV_TARGET0
{
    float4 color = diffuseTexture.Sample(diffuseSampler, input.uv);
    if (color.a < 0.01f)
    {
        discard;
    }
    
    float3 norm = normalize(input.normal);
    
    float lightDot = saturate(dot(norm, -LightDirection));
    float shadowFactor = CalcShadowFactor(input.worldPos);
    
    float3 rgb = (color.rgb * DiffuseColor.rgb * lightDot + color.rgb * AmbientColor.rgb) * shadowFactor;

    // バトロワエリアの合成処理
    if (ZoneColor.a > 0.001f)
    {
        float dist = distance(input.worldPos.xz, ZoneCenter.xz);
        float borderSoftness = 50.0f;
        float zoneFactor = smoothstep(ZoneRadius - borderSoftness, ZoneRadius, dist);
        rgb = lerp(rgb, ZoneColor.rgb, zoneFactor * ZoneColor.a);
    }

    // 距離＋高さフォグの合成処理
    if (FogColor.a > 0.001f && FogEnd > FogStart)
    {
        float viewDist = length(input.vwPos);
        float distFactor = saturate((viewDist - FogStart) / (FogEnd - FogStart));

        // 低い位置ほど濃く、高い位置は薄めにする（ただし最遠距離では確実に隠す）
        float heightRange = max(FogHeightEnd - FogHeightStart, 1.0f);
        float heightRatio = saturate((input.worldPos.y - FogHeightStart) / heightRange);
        float heightWeight = lerp(1.0f, 0.35f, heightRatio);

        float fogFactor = saturate(max(distFactor * heightWeight, pow(distFactor, 2.0f)));
        rgb = lerp(rgb, FogColor.rgb, fogFactor * FogColor.a);
    }

    return float4(rgb, color.a);
}
