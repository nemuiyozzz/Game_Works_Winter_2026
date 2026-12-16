cbuffer RainParam : register(b4)
{
    float time;
    float intensity;
    float screenWidth;
    float screenHeight;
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

float RainLayer(float2 uv, float aspect, float scale, float speed, float t)
{
    float2 gridUv = uv * float2(scale * aspect, scale * 0.18f);
    gridUv.x += gridUv.y * 0.25f;
    gridUv.y -= t * speed;
    
    float2 cellId = floor(gridUv);
    float2 localUv = frac(gridUv);
    float rnd = Hash21(cellId);
    
    if (rnd < 0.70f)
    {
        return 0.0f;
    }
    
    float xOffset = frac(rnd * 37.0f) * 0.6f + 0.2f;
    float streak = smoothstep(0.085f, 0.0f, abs(localUv.x - xOffset));
    float verticalMask = smoothstep(0.0f, 0.22f, localUv.y) * smoothstep(1.0f, 0.40f, localUv.y);
    
    return streak * verticalMask * (0.4f + 0.6f * frac(rnd * 91.0f));
}

float4 main(PSInput input) : SV_TARGET
{
    float2 screenSize = max(float2(screenWidth, screenHeight), float2(1.0f, 1.0f));
    float2 uv = input.pos.xy / screenSize;
    float aspect = screenSize.x / screenSize.y;

    float rain = 0.0f;
    
    rain += RainLayer(uv, aspect, 28.0f, 3.8f, time) * 0.75f;
    rain += RainLayer(uv + 0.37f, aspect, 42.0f, 5.2f, time) * 0.55f;
    rain += RainLayer(uv + 0.71f, aspect, 60.0f, 6.8f, time) * 0.35f;
    
    float2 centered = uv * 2.0f - 1.0f;
    float distFromCenter = length(centered);
    float vignette = smoothstep(0.45f, 1.35f, distFromCenter) * 0.55f;

    float3 rainColor = float3(0.72f, 0.84f, 1.0f);
    float3 stormTint = float3(0.10f, 0.12f, 0.26f);
    float3 finalColor = lerp(stormTint, rainColor, saturate(rain * 1.4f));

    float alpha = saturate(vignette + rain * 0.75f) * intensity;
    
    return float4(finalColor, alpha);
}