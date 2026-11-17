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
};

Texture2D diffuseTexture : register(t0);
SamplerState diffuseSampler : register(s0);

float4 main(PS_INPUT input) : SV_TARGET0
{
    float4 color = diffuseTexture.Sample(diffuseSampler, input.uv);
    if (color.a < 0.01f)
    {
        discard;
    }
    
    float3 norm = normalize(input.normal);
    
    float lightDot = saturate(dot(norm, -LightDirection));
    
    float3 rgb = color.rgb * DiffuseColor.rgb * lightDot;
    
    rgb += color.rgb * AmbientColor.rgb;

    // バトロワエリアの合成処理
    if (ZoneColor.a > 0.001f)
    {
        float dist = distance(input.worldPos.xz, ZoneCenter.xz);
        float borderSoftness = 50.0f;
        float zoneFactor = smoothstep(ZoneRadius - borderSoftness, ZoneRadius, dist);
        rgb = lerp(rgb, ZoneColor.rgb, zoneFactor * ZoneColor.a);
    }

    return float4(rgb, color.a);
}