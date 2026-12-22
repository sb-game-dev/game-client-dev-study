
#include "../../../EngineSDK/Hlsl/Engine_Vertex_Shader_Defines.hlsli"


struct VS_IN
{
    float3 vPosition : POSITION;    
    
    row_major float4x4 TransformMatrix : WORLD;
    
    float2 vLifeTime : TEXCOORD0;
};

struct VS_OUT
{
    float4 vPosition : POSITION;    
    float2 vPSize : PSIZE;
    float2 vLifeTime : TEXCOORD0;
};

VS_OUT main(VS_IN In)
{
    VS_OUT Out;
    
    matrix TransformMatrix = In.TransformMatrix;
    
    TransformMatrix._11_12_13_14 = normalize(TransformMatrix._11_12_13_14);
    TransformMatrix._21_22_23_24 = normalize(TransformMatrix._21_22_23_24);
    TransformMatrix._31_32_33_34 = normalize(TransformMatrix._31_32_33_34);    

    float4 vPosition = mul(float4(In.vPosition, 1.f), TransformMatrix);
    vPosition = mul(vPosition, g_WorldMatrix);    
    Out.vPosition = vPosition;
    Out.vPSize = float2(length(In.TransformMatrix._11_12_13_14), length(In.TransformMatrix._21_22_23_24));
    Out.vLifeTime = In.vLifeTime;
    
    return Out;    
}