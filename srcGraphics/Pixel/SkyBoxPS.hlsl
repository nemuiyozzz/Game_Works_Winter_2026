Texture2D<float4> tex : register(t0);
SamplerState smp : register(s0);

cbuffer SkyBox : register(b4)
{
    float4 front;
    float aspect;
    float2 screenSize;
    float dummy;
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

float4 main(PSInput input) : SV_TARGET
{
    const float PI = 3.14159265358979323;
    float3 frontVec = normalize(front.xyz);
    float fov = front.w;
    float theta = -atan2(frontVec.z, frontVec.x);
    float phi = asin(frontVec.y);
    float2 angles = input.pos.xy / max(screenSize, float2(1.0f, 1.0f));
    
    angles = angles * 2.0f - 1.0f;
    angles *= fov * float2(0.5f * aspect, 0.5);
    theta += angles.x;
    phi -= angles.y;

    // 水平線から下方向を霧色で自然に隠す（高い空はそのまま残す）
    float rayElevation = sin(clamp(phi, -0.5f * PI, 0.5f * PI));
    float skyFogFactor = 1.0f - smoothstep(-0.02f, 0.28f, rayElevation);
    
    theta += PI;
    phi += 0.5f * PI;
    theta /= float2(PI * 2.0f, PI * 2.0f);
    phi /= PI;
    phi = 1.0f - phi;
    
    theta = frac(theta);
    phi = frac(phi);

    float4 skyCol = tex.Sample(smp, float2(theta, phi));
    skyCol.rgb = lerp(skyCol.rgb, fogColor.rgb, skyFogFactor * fogColor.a);
    return skyCol;
}
