
#include "Engine_Vertex_Shader_Defines.hlsli"

struct VS_IN
{
    float3 vPosition : POSITION;   
    float2 vTexcoord : TEXCOORD;
};

struct VS_OUT
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD;
};

VS_OUT main(VS_IN In)
{
    VS_OUT Out;
    
    matrix matWV, matWVP;
    matWV = mul(g_WorldMatrix, g_OrthoViewMatrix);
    matWVP = mul(matWV, g_OrthoProjMatrix);
    
    
    float4 vPosition = mul(float4(In.vPosition, 1.f), matWVP);
    
    Out.vPosition = vPosition;
    Out.vTexcoord = In.vTexcoord;
    
    return Out;    
}