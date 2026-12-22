#include "Loader.h"

#include "GameInstance.h"
#include "Camera_Free.h"
#include "Body_Player.h"
#include "BackGround.h"
#include "explosion.h"
#include "Terrain.h"
#include "Monster.h"
#include "Weapon.h"
#include "Player.h"
#include "Snow.h"
#include "Sky.h"

CLoader::CLoader(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	: m_pDevice { pDevice }
	, m_pContext { pContext }
{

}

CLoader::~CLoader()
{
    Free();
}

uint32_t APIENTRY ThreadMain(void* pArg)
{
    auto       pLoader = static_cast<CLoader*>(pArg);

    if (FAILED(pLoader->Loading()))
        return 1;

    return 0;
}

HRESULT CLoader::Initialize(LEVEL eNextLevelID)
{
    InitializeCriticalSection(&m_CriticalSection);


    m_eNextLevelID = eNextLevelID;

    m_hThread = (HANDLE)_beginthreadex(nullptr, 0, ThreadMain, this, 0, nullptr);
    if (0 == m_hThread)
        return E_FAIL;

    return S_OK;
}

HRESULT CLoader::Loading()
{
    EnterCriticalSection(&m_CriticalSection);

    CoInitializeEx(nullptr, 0);
    
    HRESULT         hr = {};

    switch (m_eNextLevelID)
    {
    case LEVEL::LOGO:
        hr = Loading_For_LogoLV();
        break;
    case LEVEL::GAMEPLAY:
        hr = Loading_For_GamePlayLV();
        break;
    }

    if (FAILED(hr))
        return E_FAIL;

    CoUninitialize();

    LeaveCriticalSection(&m_CriticalSection);

    

    return S_OK;
}

#ifdef _DEBUG

HRESULT CLoader::Draw_Debug()
{
    SetWindowText(g_hWnd, m_szLoadingText);

    return S_OK;
}

#endif

HRESULT CLoader::Loading_For_LogoLV()
{
    
    lstrcpy(m_szLoadingText, TEXT("텍스쳐를 준비중입니다."));
    /* For.Prototype_Component_Texture_BackGround */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::LOGO), TEXT("Prototype_Component_Texture_BackGround"),
        CTexture::Create(m_pDevice, m_pContext, TEXT("../Bin/Resources/Textures/Default%d.jpg"), 2))))
        return E_FAIL;
 

    lstrcpy(m_szLoadingText, TEXT("모델을 준비중입니다."));
  

    lstrcpy(m_szLoadingText, TEXT("셰이더를 준비중입니다."));


    lstrcpy(m_szLoadingText, TEXT("객체원형 준비중입니다."));
    
    /* For.Prototype_GameObject_BackGround */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::LOGO), TEXT("Prototype_GameObject_BackGround"),
        CBackGround::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("로딩이 완료되었습니다."));
    
    m_isFinished = true;

    return S_OK;
}

HRESULT CLoader::Loading_For_GamePlayLV()
{

    lstrcpy(m_szLoadingText, TEXT("텍스쳐를 준비중입니다."));
    /* For.Prototype_Component_Texture_Terrain */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Texture_Terrain"),
        CTexture::Create(m_pDevice, m_pContext, TEXT("../Bin/Resources/Textures/Terrain/Tile0.dds"), 1))))
        return E_FAIL;

    /* For.Prototype_Component_Texture_Sky */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Texture_Sky"),
        CTexture::Create(m_pDevice, m_pContext, TEXT("../Bin/Resources/Textures/Skybox/Sky_%d.dds"), 4))))
        return E_FAIL;

    /* For.Prototype_Component_Texture_Snow */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Texture_Snow"),
        CTexture::Create(m_pDevice, m_pContext, TEXT("../Bin/Resources/Textures/Snow/Snow.png"), 1))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("모델을 준비중입니다."));
    /* For.Prototype_Component_VIBuffer_Terrain */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VIBuffer_Terrain"),
        CVIBuffer_Terrain::Create(m_pDevice, m_pContext, TEXT("../Bin/Resources/Textures/Terrain/Height.bmp")))))
        return E_FAIL;

    /* For.Prototype_Component_VIBuffer_Cube */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VIBuffer_Cube"),
        CVIBuffer_Cube::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    /* For.Prototype_Component_VIBuffer_Instancing_Snow */
    CVIBuffer_Instancing_Rect::INSTANCING_PARTICLE_DESC     SnowDesc{};
    SnowDesc.iNumInstances = 5000;
    SnowDesc.vCenter = float3_t(0.f, 0.f, 0.f);
    SnowDesc.vRange = float3_t(129.f, 1.f, 129.f);
    SnowDesc.vSize = float2_t(0.2f, 0.5f);
    SnowDesc.isLoop = true;
    SnowDesc.vSpeed = float2_t(1.0f, 5.f);
    SnowDesc.vLifeTime = float2_t(3.0f, 5.f);

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VIBuffer_Instancing_Snow"),
        CVIBuffer_Instancing_Rect::Create(m_pDevice, m_pContext, &SnowDesc))))
        return E_FAIL;

    /* For.Prototype_Component_VIBuffer_Instancing_Explosion */
    CVIBuffer_Instancing_Point::INSTANCING_PARTICLE_DESC     ExploDesc{};
    ExploDesc.iNumInstances = 500;
    ExploDesc.vCenter = float3_t(0.f, 0.f, 0.f);
    ExploDesc.vRange = float3_t(0.3f, 0.3f, 0.3f);
    ExploDesc.vSize = float2_t(0.1f, 0.3f);
    ExploDesc.isLoop = true;
    ExploDesc.vSpeed = float2_t(1.0f, 5.f);
    ExploDesc.vLifeTime = float2_t(3.0f, 5.f);
    ExploDesc.vPivot = float3_t(0.f, -0.3f, 0.f);

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VIBuffer_Instancing_Explosion"),
        CVIBuffer_Instancing_Point::Create(m_pDevice, m_pContext, &ExploDesc))))
        return E_FAIL;


    matrix_t        PreTransformMatrix = {};

    /* For.Prototype_Component_Model_Fiona */
    PreTransformMatrix = XMMatrixRotationY(XMConvertToRadians(180.f));

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Model_Fiona"),
        CModel::Create(m_pDevice, m_pContext, MODEL::ANIM, "../Bin/Resources/Models/Fiona/Fiona.fbx", PreTransformMatrix))))
        return E_FAIL;


    /* For.Prototype_Component_Model_ForkLift */
    PreTransformMatrix = XMMatrixScaling(0.01f, 0.01f, 0.01f) * XMMatrixRotationY(XMConvertToRadians(180.f));


    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Model_ForkLift"),
        CModel::Create(m_pDevice, m_pContext, MODEL::NONANIM, "../Bin/Resources/Models/ForkLift/ForkLift.fbx", PreTransformMatrix))))
        return E_FAIL;
  

    lstrcpy(m_szLoadingText, TEXT("셰이더를 준비중입니다."));
    /* For.Prototype_Component_VS_PosNorTex*/
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VS_PosNorTex"),
        CVertexShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/VS_PosNorTex.hlsl"), VTXNORTEX::ElementDesc, VTXNORTEX::iNumElments))))
        return E_FAIL;

    /* For.Prototype_Component_VS_Mesh */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VS_Mesh"),
        CVertexShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/VS_Mesh.hlsl"), VTXMESH::ElementDesc, VTXMESH::iNumElments))))
        return E_FAIL;

    /* For.Prototype_Component_VS_AnimMesh */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VS_AnimMesh"),
        CVertexShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/VS_Mesh.hlsl"), VTXANIMMESH::ElementDesc, VTXANIMMESH::iNumElments, "main_anim"))))
        return E_FAIL;

    /* For.Prototype_Component_VS_Cube_Sky */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VS_Cube_Sky"),
        CVertexShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/VS_Cube.hlsl"), VTXCUBE::ElementDesc, VTXCUBE::iNumElments, "main_sky"))))
        return E_FAIL;

    /* For.Prototype_Component_VS_Particle_Rect */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VS_Particle_Rect"),
        CVertexShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/VS_Particle_Rect.hlsl"), VTXINSTANCE_PARTICLE_RECT::ElementDesc, VTXINSTANCE_PARTICLE_RECT::iNumElments, "main"))))
        return E_FAIL;

    /* For.Prototype_Component_VS_Particle_Point */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_VS_Particle_Point"),
        CVertexShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/VS_Particle_Point.hlsl"), VTXINSTANCE_PARTICLE_POINT::ElementDesc, VTXINSTANCE_PARTICLE_POINT::iNumElments, "main"))))
        return E_FAIL;

    /* For.Prototype_Component_GS_Particle */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_GS_Particle"),
        CGeometryShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/GS_Particle.hlsl")))))
        return E_FAIL;

    /* For.Prototype_Component_PS_PosNorTex*/
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_PS_PosNorTex"),
        CPixelShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/PS_PosNorTex.hlsl")))))
        return E_FAIL;

    /* For.Prototype_Component_PS_Mesh*/
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_PS_Mesh"),
        CPixelShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/PS_Mesh.hlsl")))))
        return E_FAIL;

    /* For.Prototype_Component_PS_Cube */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_PS_Cube"),
        CPixelShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/PS_Cube.hlsl")))))
        return E_FAIL;

    /* For.Prototype_Component_PS_Particle */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_PS_Particle"),
        CPixelShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/PS_Particle.hlsl")))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("콜라이더를 준비중입니다."));
    /* For.Prototype_Component_Collider_AABB */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Collider_AABB"),
        CCollider::Create(m_pDevice, m_pContext, COLLIDER::AABB))))
        return E_FAIL;

    /* For.Prototype_Component_Collider_OBB */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Collider_OBB"),
        CCollider::Create(m_pDevice, m_pContext, COLLIDER::OBB))))
        return E_FAIL;

    /* For.Prototype_Component_Collider_Sphere */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Collider_Sphere"),
        CCollider::Create(m_pDevice, m_pContext, COLLIDER::SPHERE))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("네비게이션 준비중입니다."));
    /* For.Prototype_Component_Navigation */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Navigation"),
        CNavigation::Create(m_pDevice, m_pContext, TEXT("../Bin/DataFiles/Navigation.dat")))))
        return E_FAIL;

    /* For.Prototype_Component_Navigation_Terrain */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_Component_Navigation_Terrain"),
        CNavigation::Create(m_pDevice, m_pContext, TEXT("../Bin/DataFiles/Navigation_Terrain.dat"), TEXT("../Bin/DataFiles/Navigation_Neighbors.dat")))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("객체원형 준비중입니다."));
    /* For.Prototype_GameObject_Terrain */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_GameObject_Terrain"),
        CTerrain::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    /* For.Prototype_GameObject_Camera_Free */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_GameObject_Camera_Free"),
        CCamera_Free::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    /* For.Prototype_GameObject_Monster */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_GameObject_Monster"),
        CMonster::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    /* For.Prototype_GameObject_Body_Player */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_GameObject_Body_Player"),
        CBody_Player::Create(m_pDevice, m_pContext))))
        return E_FAIL;


    /* For.Prototype_GameObject_Weapon*/
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_GameObject_Weapon"),
        CWeapon::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    /* For.Prototype_GameObject_Player */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_GameObject_Player"),
        CPlayer::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    /* For.Prototype_GameObject_Sky */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_GameObject_Sky"),
        CSky::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    /* For.Prototype_GameObject_Snow */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_GameObject_Snow"),
        CSnow::Create(m_pDevice, m_pContext))))
        return E_FAIL;


    /* For.Prototype_GameObject_Explosion */
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::GAMEPLAY), TEXT("Prototype_GameObject_Explosion"),
        CExplosion::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    lstrcpy(m_szLoadingText, TEXT("로딩이 완료되었습니다."));

    m_isFinished = true;

    return S_OK;
}

shared_ptr<CLoader> CLoader::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, LEVEL eNextLevelID)
{
    auto pInstance = unique_ptr<CLoader>(new CLoader(pDevice, pContext));

    if (FAILED(pInstance->Initialize(eNextLevelID)))
    {
        MSG_BOX("Failed to Created : CLoader");
        pInstance.reset();
    }

    return pInstance;
}

void CLoader::Free()
{
    WaitForSingleObject(m_hThread, INFINITE);

    DeleteObject(m_hThread);

    CloseHandle(m_hThread);

    DeleteCriticalSection(&m_CriticalSection);

}

