

#include "../../../EngineSDK/Hlsl/Engine_Pixel_Shader_Defines.hlsli"


texture2D g_DiffuseTexture : register(t0);





struct PS_IN
{
    float4 vPosition : SV_POSITION;
    float4 vNormal : NORMAL;
    float2 vTexcoord : TEXCOORD0;
    float4 vWorldPos : TEXCOORD1;
};

struct PS_OUT
{
    float4 vDiffuse : SV_TARGET0;
    float4 vNormal : SV_TARGET1;
};


PS_OUT main(PS_IN In)
{
    PS_OUT Out;
    
    vector      vMtrlDiffuse = g_DiffuseTexture.Sample(g_LinearSampler, In.vTexcoord * 50.f);
   
    Out.vDiffuse = vMtrlDiffuse;
    Out.vNormal = In.vNormal;
    
    return Out;
}