Texture2D<float4> baseTexture : register(t0);
Texture2D<float4> normTex : register(t1);
SamplerState textureSampler : register(s0);

cbuffer BaseBuffer : register(b4)
{
    // 1ブロック目（16バイト）：ライティング情報
    float3 lvec;
    float ambient;

    // 2ブロック目（16バイト）：波・制御フラグ情報
    float time;
    float waveSpeed;
    float waveForce;
    float useNormal;
};

struct PS_INPUT
{
    float4 pos : SV_Position;
    float4 dif : COLOR0;
    float4 spc : COLOR1;
    float2 uv  : TEXCOORD0;
    float2 suv : TEXCOORD1;
};

float SampleMistDensity(float2 uv)
{
    float4 tex = baseTexture.Sample(textureSampler, uv);
    float lum = dot(tex.rgb, float3(0.299f, 0.587f, 0.114f));
    return lum * tex.a;
}

float4 main(PS_INPUT input) : SV_TARGET
{
    // スクリーンピクセル座標から確実に 0..1 の画面UVを作る
    float2 uv = input.pos.xy / float2(1920.0f, 1080.0f);

    // 3層それぞれのUV（複数塊が見えるスケール＋異なる方向・速度で明確に流す）
    float2 waveOffset = float2(
        -cos(time * (waveSpeed * 0.5f)) * (waveForce * 0.5f),
        sin(uv.x * 12.0f + time * waveSpeed) * waveForce
    );

    float2 uvBlack = frac(uv * float2(1.85f, 1.45f) + float2(time * 0.065f, -time * 0.012f) + waveOffset * 0.6f);
    float2 uvBlue1 = frac(uv * float2(2.20f, 1.75f) - float2(time * 0.095f, -time * 0.018f) + waveOffset);
    float2 uvBlue2 = frac(uv * float2(2.90f, 2.30f) - float2(time * 0.155f, -time * 0.026f) + waveOffset * 1.2f);

    float mistBlack = smoothstep(0.18f, 0.80f, SampleMistDensity(uvBlack));
    float mistBlue1 = smoothstep(0.22f, 0.82f, SampleMistDensity(uvBlue1));
    float mistBlue2 = smoothstep(0.30f, 0.86f, SampleMistDensity(uvBlue2));

    // ノーマルマップによる立体陰影・ハイライト計算（立体ON時）
    float diffuse = 1.0f;
    float spec = 0.0f;
    if (useNormal > 0.5f)
    {
        float4 norm1 = normTex.Sample(textureSampler, uvBlue1) * 2.0f - 1.0f;
        float4 norm2 = normTex.Sample(textureSampler, uvBlue2) * 2.0f - 1.0f;
        float3 n = float3(norm1.xy + norm2.xy * 0.6f, norm1.z);
        n.z = -n.z;
        n = normalize(n);

        float3 viewVec = float3(0.0f, 0.0f, 1.0f);
        float3 lightVec = normalize(lvec);

        diffuse = saturate(dot(-lightVec, n));
        diffuse = max(diffuse, ambient);

        float3 refVec = reflect(lightVec, n);
        spec = pow(saturate(dot(refVec, -viewVec)), 16.0f) * mistBlue1 * 0.45f;
    }

    // カラー合成：漆黒の霧 ＋ 深い青の霧 ＋ 明るい蒼い霧
    float3 darkBase   = float3(0.015f, 0.030f, 0.055f);
    float3 blackMist  = float3(0.005f, 0.010f, 0.018f);
    float3 deepBlue   = float3(0.06f,  0.26f,  0.56f);
    float3 brightBlue = float3(0.20f,  0.60f,  0.95f);

    // 第1層（奥・黒色の霧）
    float3 col = lerp(darkBase, blackMist, mistBlack * 0.90f);

    // 第2層（中景・深い青の霧＋ノーマル陰影）
    col = lerp(col, deepBlue * (0.55f + 0.75f * diffuse), mistBlue1 * 0.88f);

    // 第3層（手前・明るい青の霧が速く流れる＋スペキュラ）
    col += brightBlue * (mistBlue2 * (0.35f + 0.55f * diffuse)) + float3(0.35f, 0.70f, 1.0f) * spec;

    // 再度、手前を通る濃い黒霧の陰影を重ねて厚みとコントラストを強調
    col = lerp(col, blackMist, mistBlack * (1.0f - mistBlue2) * 0.50f);

    return float4(saturate(col), 1.0f);
}
