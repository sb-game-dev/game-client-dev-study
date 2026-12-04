#include "Engine_Pixel_Shader_Defines.hlsli"

struct PS_IN
{
    float4 vPosition : SV_POSITION;
    nointerpolation float4 vColor : COLOR;
};


struct PS_OUT
{
    nointerpolation float4 vColor : SV_TARGET0;
};

PS_OUT PS_MAIN(PS_IN In)
{
    PS_OUT Out;
    Out.vColor = In.vColor;
    return Out;
}