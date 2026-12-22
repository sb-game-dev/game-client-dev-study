#include "Engine_Pixel_Shader_Defines.hlsli"

texture2D g_Texture : register(t0);

struct PS_IN
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD;
};

struct PS_OUT_BACKBUFFER
{
    float4 vBackBuffer : SV_TARGET0;
};

PS_OUT_BACKBUFFER main_debug(PS_IN In)
{
    PS_OUT_BACKBUFFER Out;    
    
    Out.vBackBuffer = g_Texture.Sample(g_LinearSampler, In.vTexcoord);
    
    return Out;
}