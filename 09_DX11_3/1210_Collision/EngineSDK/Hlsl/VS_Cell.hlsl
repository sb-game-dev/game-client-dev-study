
#include "Engine_Vertex_Shader_Defines.hlsli"



struct VS_IN
{
    float3 vPosition : POSITION;   
};

struct VS_OUT
{
    float4 vPosition : SV_POSITION;
};

VS_OUT main(VS_IN In)
{
    VS_OUT Out;
    
    float4 vPosition = mul(float4(In.vPosition, 1.f), g_ViewMatrix);
    vPosition = mul(vPosition, g_ProjMatrix);
    
    Out.vPosition = vPosition;
    
    return Out;    
}