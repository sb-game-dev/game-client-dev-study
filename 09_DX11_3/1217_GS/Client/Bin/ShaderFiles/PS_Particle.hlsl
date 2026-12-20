#include "../../../EngineSDK/Hlsl/Engine_Pixel_Shader_Defines.hlsli"

texture2D g_Texture[2] : register(t0);

struct PS_IN
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
    float2 vLifeTime : TEXCOORD1;
    
};

struct PS_OUT
{
    float4 vColor : SV_TARGET0;
};


PS_OUT main(PS_IN In)
{
    PS_OUT Out;
    
    Out.vColor = g_Texture[0].Sample(g_PointSampler, In.vTexcoord);
    if (Out.vColor.a < 0.3f)
        discard;
    
    Out.vColor.rga = 1.f;
    Out.vColor.a = saturate(In.vLifeTime.x - In.vLifeTime.y);
    
    return Out;
}