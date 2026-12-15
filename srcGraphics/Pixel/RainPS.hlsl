cbuffer RainParam : register(b4)
{
    float time;
    float intensity;
    float aspect;
    float dummy;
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
    p = frac(p * float2(123.34f, 456.21f));
    p += dot(p, p + 45.32f);
    return frac(p.x * p.y);
}

float RainLayer(float2 uv, float scale, float speed, float t)
{
    float2 gridUv = uv * float2(scale * aspect, scale * 0.18f);
    gridUv.x += gridUv.y * 0.25f;
    gridUv.y -= t * speed;
    
    float2 cellId = floor(gridUv);
    float2 localUv = frac(gridUv);
    float rnd = Hash21(cellId);
    
    if (rnd < 0.72f)
    {
        return 0.0f;
    }
    
    float xOffset = frac(rnd * 37.0f) * 0.6f + 0.2f;
    float streak = smoothstep(0.06f, 0.0f, abs(localUv.x - xOffset));
    float verticalMask = smoothstep(0.0f, 0.25f, localUv.y) * smoothstep(1.0f, 0.45f, localUv.y);
    
    return streak * verticalMask * frac(rnd * 91.0f);

}

float4 main(PSInput input) : SV_TARGET
{
    float rain = 0.0f;
    
    rain += RainLayer(input.uv, 28.0f, 3.8f, time) * 0.65f;
    rain += RainLayer(input.uv + 0.37f, 42.0f, 5.2f, time) * 0.45f;
    rain += RainLayer(input.uv + 0.71f, 60.0f, 6.8f, time) * 0.30f;
    
    float2 centered = input.uv * 2.0f - 1.0f;
    float distFromCenter = length(centered);
    float vignette = smoothstep(0.45f, 1.35f, distFromCenter) * 0.55f;

    float3 rainColor = float3(0.68f, 0.80f, 1.0f);
    float3 stormTint = float3(0.10f, 0.12f, 0.26f);
    float3 finalColor = lerp(stormTint, rainColor, saturate(rain * 1.4f));

    float alpha = saturate(vignette + rain * 0.65f) * intensity;
    
    return float4(finalColor, alpha);
}