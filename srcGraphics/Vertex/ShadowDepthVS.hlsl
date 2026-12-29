struct VsBase
{
    matrix antiViewportMatrix;
    matrix projectionMatrix;
    float4x3 viewMatrix;
    float4x3 localWorldMatrix;
    float4 toonOutLineSize;
    float diffuseSource;
    float specularSource;
    float mulSpecularColor;
    float padding;
};

cbuffer cbD3D11_CONST_BUFFER_VS_BASE : register(b1)
{
    VsBase g_base;
};

// b7に自前のライト行列を渡す（DXLibのMATRIXは行優先なので row_major を明示）
cbuffer cbShadowLight : register(b7)
{
    row_major matrix LightViewProj;
};

struct VS_INPUT
{
    float3 pos : POSITION;
};

struct VS_OUTPUT
{
    float4 svPos : SV_POSITION;
    float2 depth : TEXCOORD0;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;
    
    float4 localPos = float4(input.pos, 1.0f);
    float4 worldPos = float4(mul(localPos, g_base.localWorldMatrix), 1.0f);
    
    output.svPos = mul(worldPos, LightViewProj);
    output.depth = output.svPos.zw;
    
    return output;
}