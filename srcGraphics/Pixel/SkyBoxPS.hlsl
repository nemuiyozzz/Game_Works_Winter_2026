Texture2D<float4> tex : register(t0);
SamplerState smp : register(s0);

cbuffer SkyBox : register(b4)
{
    float4 front;
    float aspect;
    float2 screenSize;
    float timeOfDay;
    float4 fogColor;
}

struct PSInput
{
    float4 pos : SV_Position;
    float4 dif : COLOR0;
    float4 spc : COLOR1;
    float2 uv : TEXCOORD0;
    float2 suv : TEXCOORD1;
};

float Hash21(float2 p)
{
    p = frac(p * float2(234.34f, 435.345f));
    p += dot(p, p + 34.23f);
    return frac(p.x * p.y);
}

float StarLayer(float2 uv, float scale)
{
    float2 gv = frac(uv * scale) - 0.5f;
    float2 id = floor(uv * scale);
    float rnd = Hash21(id);

    if (rnd < 0.965f)
    {
        return 0.0f;
    }

    float dist = length(gv - (float2(frac(rnd * 31.7f), frac(rnd * 83.1f)) - 0.5f) * 0.6f);
    float star = smoothstep(0.10f, 0.0f, dist);
    float twinkle = 0.65f + 0.35f * sin(timeOfDay * 180.0f + rnd * 40.0f);
    return star * twinkle * frac(rnd * 19.3f);
}

float4 main(PSInput input) : SV_TARGET
{
    const float PI = 3.14159265358979323f;
    const float TWO_PI = 6.28318530718f;
    float3 frontVec = normalize(front.xyz);
    float fov = front.w;
    float theta = -atan2(frontVec.z, frontVec.x);
    float phi = asin(frontVec.y);
    float2 angles = input.pos.xy / max(screenSize, float2(1.0f, 1.0f));
    
    angles = angles * 2.0f - 1.0f;
    angles *= fov * float2(0.5f * aspect, 0.5f);
    theta += angles.x;
    phi -= angles.y;

    float rayElevation = sin(clamp(phi, -0.5f * PI, 0.5f * PI));
    float skyFogFactor = 1.0f - smoothstep(-0.02f, 0.28f, rayElevation);
    
    theta += PI + timeOfDay * TWO_PI * 0.12f;
    phi += 0.5f * PI;
    float2 sphereUv = float2(frac(theta / TWO_PI), frac(1.0f - (phi / PI)));

    float4 skyCol = tex.Sample(smp, sphereUv);

    // 太陽高度と朝夕の向きを算出 (0.0:深夜 0.25:夜明け 0.5:昼 0.75:夕方)
    float sunAngle = timeOfDay * TWO_PI;
    float sunHeight = -cos(sunAngle);
    float horizonDir = sin(sunAngle);

    float dayFactor = smoothstep(-0.10f, 0.35f, sunHeight);
    float nightFactor = smoothstep(0.15f, -0.30f, sunHeight);
    float twilightFactor = exp(-pow(sunHeight * 3.4f, 2.0f));
    float dawnWeight = saturate(horizonDir * 0.5f + 0.5f);

    // 夜間は元の青空を暗い紺色へ落とす
    float3 nightSkyBase = skyCol.rgb * float3(0.08f, 0.11f, 0.22f) + float3(0.02f, 0.03f, 0.08f);
    float3 baseSky = lerp(nightSkyBase, skyCol.rgb, dayFactor);

    // 水平線から天頂への朝焼け・夕焼けグラデーション
    float horizonGlow = pow(1.0f - saturate(rayElevation), 2.8f);
    float3 sunsetHorizon = float3(0.95f, 0.36f, 0.16f);
    float3 sunsetZenith = float3(0.24f, 0.16f, 0.34f);
    float3 dawnHorizon = float3(0.96f, 0.62f, 0.44f);
    float3 dawnZenith = float3(0.22f, 0.28f, 0.52f);

    float3 horizonColor = lerp(sunsetHorizon, dawnHorizon, dawnWeight);
    float3 zenithColor = lerp(sunsetZenith, dawnZenith, dawnWeight);
    float3 twilightSky = lerp(zenithColor, horizonColor, horizonGlow);

    baseSky = lerp(baseSky, twilightSky, twilightFactor * 0.78f);

    // 夜間〜夜明け前にかけて星を瞬かせる
    float starVisibility = nightFactor * saturate(rayElevation * 2.5f);
    float stars = StarLayer(sphereUv, 55.0f) + StarLayer(sphereUv + 0.31f, 95.0f) * 0.7f;
    baseSky += float3(0.85f, 0.90f, 1.0f) * stars * starVisibility * 0.95f;

    skyCol.rgb = lerp(baseSky, fogColor.rgb, skyFogFactor * fogColor.a);
    return skyCol;
}
