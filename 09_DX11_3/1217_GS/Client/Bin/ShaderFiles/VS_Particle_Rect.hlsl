
#include "../../../EngineSDK/Hlsl/Engine_Vertex_Shader_Defines.hlsli"


struct VS_IN
{
    float3 vPosition : POSITION;
    float2 vTexcoord : TEXCOORD0;
    
    float4 vRight : TEXCOORD1;
    float4 vUp : TEXCOORD2;
    float4 vLook : TEXCOORD3;
    float4 vTranslation : TEXCOORD4;    
    float2 vLifeTime : TEXCOORD5;
};

struct VS_OUT
{
    float4 vPosition : SV_POSITION;
    float2 vTexcoord : TEXCOORD0;
    float2 vLifeTime : TEXCOORD1;
};

VS_OUT main(VS_IN In)
{
    VS_OUT Out;
    
    float4x4 LocalTransformMatrix = float4x4(In.vRight, In.vUp, In.vLook, In.vTranslation);
    
    float4 vPosition = mul(float4(In.vPosition, 1.f), LocalTransformMatrix);
    vPosition = mul(vPosition, g_WorldMatrix);
    vPosition = mul(vPosition, g_ViewMatrix);
    vPosition = mul(vPosition, g_ProjMatrix);
    
    Out.vPosition = vPosition;
    Out.vTexcoord = In.vTexcoord;   
    Out.vLifeTime = In.vLifeTime;
    
    return Out;    
}