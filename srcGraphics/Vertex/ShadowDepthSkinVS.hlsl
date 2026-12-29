// DXライブラリ D3D11 スキニング用定数バッファ（b3）
struct DX_D3D11_VS_CONST_BUFFER_LOCALWORLDMATRIX
{
    float4 Matrices[54 * 3];
};

cbuffer cbD3D11_CONST_BUFFER_VS_LOCALWORLDMATRIX : register(b3)
{
    DX_D3D11_VS_CONST_BUFFER_LOCALWORLDMATRIX g_LocalWorldMatrix;
};

// b7に自前のライト行列を渡す（DXLibのMATRIXは行優先なので row_major を明示）
cbuffer cbShadowLight : register(b7)
{
    row_major matrix LightViewProj;
};

// DX_MV1_VERTEX_TYPE_NMAP_8FRAME (vtype: 5) 対応の入力構造体
struct VS_INPUT
{
    float3 pos           : POSITION;
    float3 norm          : NORMAL0;
    float4 diffuse       : COLOR0;
    float4 specular      : COLOR1;
    float4 uv0           : TEXCOORD0;
    float4 uv1           : TEXCOORD1;
    float3 tan           : TANGENT0;
    float3 bin           : BINORMAL0;
    int4   blendIndices0 : BLENDINDICES0;
    float4 blendWeight0  : BLENDWEIGHT0;
    int4   blendIndices1 : BLENDINDICES1;
    float4 blendWeight1  : BLENDWEIGHT1;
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

    // DXLib の BlendIndices0 / 1 はあらかじめ 3 倍されたオフセットが入っている
    int4 idx0 = input.blendIndices0;
    float4 w0 = input.blendWeight0;
    int4 idx1 = input.blendIndices1;
    float4 w1 = input.blendWeight1;

    float4 mat0 = g_LocalWorldMatrix.Matrices[idx0.x + 0] * w0.x
                + g_LocalWorldMatrix.Matrices[idx0.y + 0] * w0.y
                + g_LocalWorldMatrix.Matrices[idx0.z + 0] * w0.z
                + g_LocalWorldMatrix.Matrices[idx0.w + 0] * w0.w
                + g_LocalWorldMatrix.Matrices[idx1.x + 0] * w1.x
                + g_LocalWorldMatrix.Matrices[idx1.y + 0] * w1.y
                + g_LocalWorldMatrix.Matrices[idx1.z + 0] * w1.z
                + g_LocalWorldMatrix.Matrices[idx1.w + 0] * w1.w;

    float4 mat1 = g_LocalWorldMatrix.Matrices[idx0.x + 1] * w0.x
                + g_LocalWorldMatrix.Matrices[idx0.y + 1] * w0.y
                + g_LocalWorldMatrix.Matrices[idx0.z + 1] * w0.z
                + g_LocalWorldMatrix.Matrices[idx0.w + 1] * w0.w
                + g_LocalWorldMatrix.Matrices[idx1.x + 1] * w1.x
                + g_LocalWorldMatrix.Matrices[idx1.y + 1] * w1.y
                + g_LocalWorldMatrix.Matrices[idx1.z + 1] * w1.z
                + g_LocalWorldMatrix.Matrices[idx1.w + 1] * w1.w;

    float4 mat2 = g_LocalWorldMatrix.Matrices[idx0.x + 2] * w0.x
                + g_LocalWorldMatrix.Matrices[idx0.y + 2] * w0.y
                + g_LocalWorldMatrix.Matrices[idx0.z + 2] * w0.z
                + g_LocalWorldMatrix.Matrices[idx0.w + 2] * w0.w
                + g_LocalWorldMatrix.Matrices[idx1.x + 2] * w1.x
                + g_LocalWorldMatrix.Matrices[idx1.y + 2] * w1.y
                + g_LocalWorldMatrix.Matrices[idx1.z + 2] * w1.z
                + g_LocalWorldMatrix.Matrices[idx1.w + 2] * w1.w;

    float4 worldPos;
    worldPos.x = dot(localPos, mat0);
    worldPos.y = dot(localPos, mat1);
    worldPos.z = dot(localPos, mat2);
    worldPos.w = 1.0f;

    output.svPos = mul(worldPos, LightViewProj);
    output.depth = output.svPos.zw;
    return output;
}
