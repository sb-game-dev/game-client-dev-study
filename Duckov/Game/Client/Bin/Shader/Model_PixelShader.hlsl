#include "Engine_Pixel_Shader_Defines.hlsli"

// 텍스처
Texture2D g_DiffuseTex : register(t0);
Texture2D g_SpecularTex : register(t1);

// 혼합맵 전용 텍스처
Texture2D g_LayerMap0 : register(t2); // 잔디     (blend.r)
Texture2D g_LayerMap1 : register(t3); // 흙       (blend.g)
Texture2D g_LayerMap2 : register(t4); // 아스팔트 (blend.b)
Texture2D g_BlendMap : register(t5);
Texture2D g_EmissiveTex : register(t6);

cbuffer cbPointLight : register(b2)
{
    PointLight g_PointLight;
}

cbuffer cbDirLight : register(b3)
{
    DirectionalLight g_DirLight;
}

cbuffer cbSpotLight : register(b4)
{
    SpotLight g_SpotLight;
}
cbuffer cbFog : register(b5)
{
    float4 g_vFogColor; // 안개 색
    float g_fFogStart; // 안개 시작 위치
    float g_fFogRange; // 안개 범위
    float2 g_vFogPad; // 패딩용 변수
}

cbuffer cbCharacter : register(b6) 
{
    float4 g_vAlphaMaskTint;    // 알파=1 영역(깃털)에 곱할 색
    float4 g_vTint;             // 전체 색 보정
}

cbuffer cbHitRaito : register(b7)
{
    float4 g_vHitRatio;
}

cbuffer cbCutHeight : register(b8)
{
    float4 g_fCutHeight;
}

struct PS_IN
{
    float4 vPosition : SV_POSITION; // 클립 공간 위치 (월드,뷰,투영변환 완료된 위치)
    float3 vPosW : POSITION;
    float3 vNormalW : NORMAL;
    float2 vTexCoord : TEXCOORD; //UV값
};

struct PS_IN_TERRAIN
{
    float4 vPosition : SV_POSITION;
    float3 vPosW : POSITION;
    float3 vNormalW : NORMAL;
    float2 vTex : TEXCOORD0; // 혼합맵용 0~1   
    float2 vTiledTex : TEXCOORD1; // 레이어용 반복   
};

struct PS_IN_MODEL
{
    float4 vPosition : SV_POSITION;
    float3 vNormalW : NORMAL;
    float4 vTangent : TANGENT;
    float4 vBinormal : BINORMAL;
    float2 vTexCoord : TEXCOORD0;
    float3 vPosW : TEXCOORD1;
};

float4 PS_MAIN(PS_IN In) : SV_TARGET //몇 번째 렌더타겟에 색을 쓸지
{    
    float3 vNormal = normalize(In.vNormalW);
    float3 vToEye = normalize(g_vEye.xyz - In.vPosW);
    
    float4 vAmbient, vDiffuse, vSpec;
    float4 vAmbientSum, vDiffuseSum, vSpecSum;
    float4 vColor = float4(0.f, 0.f, 0.f, 0.f);
    float4 vTexColor = g_DiffuseTex.Sample(g_LinearSampler, In.vTexCoord);
    
    // 알파 테스트에 해당 알파값이 0.1이하인 경우 픽셀을 탈락시킴
    clip(vTexColor.a - 0.1f);
    
    ComputePointLight(g_Material, g_PointLight, In.vPosW, vNormal, vToEye, vAmbient, vDiffuse, vSpec);
    vAmbientSum = vAmbient;
    vDiffuseSum = vDiffuse;
    vSpecSum = vSpec;
    
    ComputeDirectionalLight(g_Material, g_DirLight, vNormal, vToEye, vAmbient, vDiffuse, vSpec);
    vAmbientSum += vAmbient;
    vDiffuseSum += vDiffuse;
    vSpecSum += vSpec;
    
    ComputeSpotLight(g_Material, g_SpotLight, In.vPosW, vNormal, vToEye, vAmbient, vDiffuse, vSpec);
    vAmbientSum += vAmbient;
    vDiffuseSum += vDiffuse;
    vSpecSum += vSpec;
    
    vColor = vTexColor * (vAmbientSum + vDiffuseSum) + vSpecSum;
    vColor.a = g_Material.Diffuse.a * vTexColor.a;
    
    float distToEye = length(g_vEye.xyz - In.vPosW);
    float fogLerp = saturate((distToEye - g_fFogStart) / g_fFogRange);
    vColor.rgb = lerp(vColor.rgb, g_vFogColor.rgb, fogLerp);
    
    vColor.r = vColor.r + (1 - vColor.r) * g_vHitRatio.r;
    vColor.g = vColor.g + (1 - vColor.g) * g_vHitRatio.g;
    vColor.b = vColor.b + (1 - vColor.b) * g_vHitRatio.b;
    
    return vColor;
}

float4 PS_MAIN_MODEL(PS_IN_MODEL In) : SV_TARGET //몇 번째 렌더타겟에 색을 쓸지
{
    if (In.vPosW.y > g_fCutHeight.x)
        discard;
    
    float3 vNormal = normalize(In.vNormalW);
    float3 vToEye = normalize(g_vEye.xyz - In.vPosW);
    
    float4 vMtrlDiffuse = g_DiffuseTex.Sample(g_LinearSampler, In.vTexCoord);
    
    // 알파 테스트에 해당 알파값이 0.1이하인 경우 픽셀을 탈락시킴
    clip(vMtrlDiffuse.a - 0.1f);
    
    float4 vDirLight_Direction = float4(g_DirLight.Direction, 0.f);
    float4 vNormalW = float4(In.vNormalW, 0.f);
    float4 vPosW = float4(In.vPosW, 1.f);
    
    vector vShade = max(dot(normalize(g_DirLight.Direction) * -1.f, normalize(In.vNormalW)), 0.f)
        + (g_DirLight.Ambient * 1.f);
    
    vector vReflect = reflect(normalize(vDirLight_Direction), normalize(vNormalW));
    
    vector vLook = vPosW - g_vEye;
    
    float fSpecular = pow(max(dot(normalize(vReflect) * -1.f, normalize(vLook)), 0.f), 50.f);
    
    float4 vColor = g_DirLight.Diffuse * vMtrlDiffuse * vShade +
        (g_DirLight.Specular * g_Material.Specular) * fSpecular;
    
    vColor.rgb = vColor.rgb + (1.f - vColor.rgb) * g_vHitRatio.rgb;
    
    return vColor;
}

float4 PS_MAIN_SANDBAG(PS_IN_MODEL In) : SV_TARGET
{    
    return float4(1.f, 1.f, 1.f, 1.f);
}

float4 PS_MAIN_EMBER(PS_IN_MODEL In) : SV_TARGET
{
    float4 vDiffuse = g_DiffuseTex.Sample(g_LinearSampler, In.vTexCoord);
    float4 vEmi = g_EmissiveTex.Sample(g_LinearSampler, In.vTexCoord);
    
    // 알파 테스트에 해당 알파값이 0.1이하인 경우 픽셀을 탈락시킴
    clip(vDiffuse.a - 0.1f);
    
    float3 vNormal = normalize(In.vNormalW);             // 표면이 바라보는 방향
    float3 vPixelToCam = normalize(g_vEye.xyz - In.vPosW);   // 픽셀 -> 카메라 방향
    float3 vDirLight = normalize(g_DirLight.Direction);    // 빛이 진행하는 방향
    
    float fShade = max(dot(-vDirLight, vNormal), 0.f) + (g_DirLight.Ambient * 1.f); 
    float3 vColor = g_DirLight.Diffuse.rgb * vDiffuse.rgb * fShade; // 스페큘러X (불씨에는 반짝임이 안어울림)

    // 림 라이트 -> 카메라에서 볼 때 물체의 가장자리일 수록 1
    // 픽셀 to Cam 벡터와 법선벡터를 내적했을 때 의 결과를 0 ~ 1로 자르고(saturate)
    // 내적의 결과는 픽셀이물체의 가장자리로 갈 수록 법선과 픽셀 to Cam의  각도가 90도가 된다.
    // 이 후 1에서 빼기 때문에 물체의 가장자리로 갈수록 fRim은 1이된다.
    float fRim = pow(1.f - saturate(dot(vNormal, vPixelToCam)), 2.f);
    
    // 위에서 구한 fRim값에 따라 보간한 vRimColor(그라데이션)
    // 외곽으로 갈 수록 색이 밝은 색이 된다.
    float3 vRimColor = lerp(float3(1.f, 0.35f, 0.05f), float3(1.f, 0.75f, 0.3f), fRim);
    
    // vRimColor에 fRim을 곱하여 중심은 적용하지 않고 외곽만 설정한다.
    // 디퓨즈 컬러에 더해준다.
    vColor += vRimColor * fRim * vEmi.a * 2.f;

    vColor += vEmi.rgb * 1.5f;

    vColor = vColor + (1.f - vColor) * g_vHitRatio.rgb;
    return float4(vColor, 1.f);
}

float4 PS_MAIN_NOLIGHT(PS_IN In) : SV_TARGET
{
    float4 vTexColor = g_DiffuseTex.Sample(g_LinearSampler, In.vTexCoord);
    // 알파 테스트에 해당 알파값이 0.1이하인 경우 픽셀을 탈락시킴
    clip(vTexColor.a - 0.3f);
    
    return vTexColor;
}

float4 PS_SHADOW(PS_IN In) : SV_TARGET
{
    float4 vTexColor = g_DiffuseTex.Sample(g_LinearSampler, In.vTexCoord);
    clip(vTexColor.a - 0.1f);
    return float4(0.f, 0.f, 0.f, 0.5f);
}

float4 PS_SHADOW_MODEL(PS_IN_MODEL In) : SV_TARGET
{
    float4 vTexColor = g_DiffuseTex.Sample(g_LinearSampler, In.vTexCoord);
    clip(vTexColor.a - 0.1f);
    return float4(0.f, 0.f, 0.f, 0.5f);
}

float4 PS_MAIN_SKY(PS_IN In) : SV_TARGET
{
    float4 vTexColor = g_DiffuseTex.Sample(g_LinearSampler, In.vTexCoord);
    
    //vTexColor.rgb = lerp(vTexColor.rgb, g_vFogColor.rgb, 0.7);
    
    return vTexColor;
}


float4 PS_TERRAIN(PS_IN_TERRAIN In) : SV_TARGET
{
    float3 vNormal = normalize(In.vNormalW);
    float3 vToEye = normalize(g_vEye.xyz - In.vPosW);

    //
    // Texturing
    //
    
    // Sample layers.
    float4 c0 = g_LayerMap0.Sample(g_LinearSampler, In.vTiledTex); // 잔디
    float4 c1 = g_LayerMap1.Sample(g_LinearSampler, In.vTiledTex); // 흙
    float4 c2 = g_LayerMap2.Sample(g_LinearSampler, In.vTiledTex); // 아스팔트

    // Sample the blend map.
    float4 t = g_BlendMap.Sample(g_LinearSampler, In.vTex);
    
    // 잔디 x R + 흙 x G + 아스팔트 x B
    float4 vTexColor = c0 * t.r + c1 * t.g + c2 * t.b;

    //
    // Lighting 
    //
    float4 vAmbient, vDiffuse, vSpec;
    float4 vAmbientSum, vDiffuseSum, vSpecSum;

    ComputePointLight(g_Material, g_PointLight, In.vPosW, vNormal, vToEye, vAmbient, vDiffuse, vSpec);
    vAmbientSum = vAmbient;
    vDiffuseSum = vDiffuse;
    vSpecSum = vSpec;

    ComputeDirectionalLight(g_Material, g_DirLight, vNormal, vToEye, vAmbient, vDiffuse, vSpec);
    vAmbientSum += vAmbient;
    vDiffuseSum += vDiffuse;
    vSpecSum += vSpec;

    ComputeSpotLight(g_Material, g_SpotLight, In.vPosW, vNormal, vToEye, vAmbient, vDiffuse, vSpec);
    vAmbientSum += vAmbient;
    vDiffuseSum += vDiffuse;
    vSpecSum += vSpec;

    float4 vColor = vTexColor * (vAmbientSum + vDiffuseSum) + vSpecSum;
    vColor.a = 1.f;

    float distToEye = length(g_vEye.xyz - In.vPosW);
    float fogLerp = saturate((distToEye - g_fFogStart) / g_fFogRange);
    vColor.rgb = lerp(vColor.rgb, g_vFogColor.rgb, fogLerp);

    return vColor;
}

float4 PS_OCCLUDEDPLAYER(PS_IN_MODEL In) : SV_TARGET
{
    float4 vTex = g_DiffuseTex.Sample(g_LinearSampler, In.vTexCoord);
    clip(vTex.a - 0.1f);
    
    // 화면 픽셀 가져오기
    float2 vPix = In.vPosition.xy;
    
    // 격자선 -> 알파값으로 구현
    float2 vCell = frac(vPix / 6.f); // 6픽셀 격자 -> 나머지 가져오기
    float fLine = (vCell.x < 0.4f || vCell.y < 0.4f) ? 1.f : 0.f; // 선 두께 0.4
    
    float fAlpha = (0.2f + fLine * 0.5f);
    
    return float4(float3(0.3f, 0.75f, 1.0f), saturate(fAlpha)); 
}

float4 PS_OCCLUDEDENEMY(PS_IN_MODEL In) : SV_TARGET
{
    float4 vTex = g_DiffuseTex.Sample(g_LinearSampler, In.vTexCoord);
    clip(vTex.a - 0.1f);
    
    // 화면 픽셀 가져오기
    float2 vPix = In.vPosition.xy;
    
    // 격자선 -> 알파값으로 구현
    float2 vCell = frac(vPix / 6.f); // 6픽셀 격자 -> 나머지 가져오기
    float fLine = (vCell.x < 0.4f || vCell.y < 0.4f) ? 1.f : 0.f; // 선 두께 0.4
    
    float fAlpha = (0.2f + fLine * 0.5f);
    
    return float4(float3(1.0f, 0.3f, 0.25f), saturate(fAlpha));
}

float4 PS_MAIN_CHARACTER(PS_IN_MODEL In) : SV_TARGET
{
    float4 vTex = g_DiffuseTex.Sample(g_LinearSampler, In.vTexCoord);

    // 알파 = 틴트 마스크 (투명도 아님) -> clip 하지 않음
    float3 vAlbedo = lerp(vTex.rgb, vTex.rgb * g_vAlphaMaskTint.rgb, vTex.a) * g_vTint.rgb;

    float3 vN = normalize(In.vNormalW);
    float3 vL = normalize(g_DirLight.Direction);
    float fShade = max(dot(-vL, vN), 0.f) + g_DirLight.Ambient.r;

    float3 vReflect = reflect(vL, vN);
    float3 vLook = normalize(In.vPosW - g_vEye.xyz);
    
    
    float fSmooth = g_SpecularTex.Sample(g_LinearSampler, In.vTexCoord).r;
    float fSpec = pow(max(dot(-vReflect, vLook), 0.f), 50.f) * fSmooth;

    float3 vColor = g_DirLight.Diffuse.rgb * vAlbedo * fShade
                  + g_DirLight.Specular.rgb * g_Material.Specular.rgb * fSpec;

    return float4(vColor, 1.f); // 출력 알파 고정
}