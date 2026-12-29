struct PS_INPUT
{
    float4 svPos : SV_POSITION;
    float2 depth : TEXCOORD0;
};

float4 main(PS_INPUT input) : SV_TARGET0
{
    // 0.0(近い) 〜 1.0(遠い) の深度を R チャンネルに書く
    float z = input.depth.x / input.depth.y;
    return float4(z, z, z, 1.0f);
}