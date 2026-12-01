Texture2D<float4> tex : register(t0);
SamplerState smp : register(s0);

cbuffer SkyBox : register(b4)
{
    float4 front;
    float aspect;
    float3 dummy;
}


//スカイボックスピクセルシェーダ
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
    const float pi = 3.14159265358979323;//π
    float3 frontVec = normalize(front.xyz);
    float fov = front.w;
    //真正面の時は1.0,0.0なので
    //theta=π/2になってるはず
    float theta = -atan2(frontVec.z, frontVec.x); //-π～π
    
    
    float phi = asin(frontVec.y);//-0.5π～+0.5πです。frontVec自体が1.0なので、y/|frontVec|=yでいい
    
   
    //このthetaとphiが中心になっています。
    
    //input.uvの0がfovの左端、1がfovの右端
    float2 angles = input.uv;//もともとのUVの範囲
    angles  = angles * 2.0 - 1.0;//範囲を-1～1に変換
    //水平方向はaspect比があるため、角度が広くなります。それを考慮して
    //水平方向だけaspect比を乗算しておきます
    angles *= fov * float2(0.5*aspect, 0.5); //-fov/2～+fov/2(uvが0なら画角の左端、1なら画角の右端)
    //fovは60°だが、aspect比により106°くらい
    //つまりこの時点で見える範囲は
    //横 -54+90～90+54=34°～144°
    theta += angles.x;
    phi -= angles.y;
    
    
    //これは最後に行います
    theta += pi; //0～2π //214～324
    phi += 0.5 * pi; //0～π
    theta /= float2(pi*2.0, pi * 2.0); //0～1//0.33～0.55
    phi /= pi; //0～1
    phi = 1.0 - phi; //上下反転
    
    theta = frac(theta);
    phi = frac(phi);
    
    float4 col = tex.Sample(smp, float2(theta, phi));
    return col;
}