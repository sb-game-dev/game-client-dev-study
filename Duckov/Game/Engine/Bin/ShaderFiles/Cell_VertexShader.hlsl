
#include "Engine_Vertex_Shader_Defines.hlsli"

struct VS_IN
{
    float3 vPosition : POSITION;
    nointerpolation float4 vColor : COLOR;
};


struct VS_OUT
{
    float4 vPosition : SV_POSITION;
    nointerpolation float4 vColor : COLOR;
};

VS_OUT VS_MAIN(VS_IN In)
{
    VS_OUT Out;
    
    Out.vPosition = mul(mul(float4(In.vPosition, 1), g_ViewMatrix),g_ProjMatrix);
    Out.vColor = In.vColor;
    
    return Out;
}