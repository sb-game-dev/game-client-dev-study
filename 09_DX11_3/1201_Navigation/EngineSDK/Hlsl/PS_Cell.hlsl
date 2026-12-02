#include "Engine_Pixel_Shader_Defines.hlsli"

cbuffer ColorDesc : register(b2)
{
    static const vector g_vColor = 1.f;
}


struct PS_IN
{
    float4 vPosition : SV_POSITION;
};

struct PS_OUT
{
    float4 vColor : SV_TARGET0;
};




PS_OUT main(PS_IN In)
{
    PS_OUT Out;
    
    // Out.vColor = g_vColor;
    Out.vColor = float4(0.f, 0.f, 0.f, 0.f);
    
    return Out;
}