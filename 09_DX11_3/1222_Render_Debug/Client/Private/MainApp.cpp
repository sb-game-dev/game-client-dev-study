#include "MainApp.h"

#include "GameInstance.h"
#include "Level_Loading.h"

CMainApp::CMainApp()
{
}

CMainApp::~CMainApp()
{
    CGameInstance::Get().Release_Engine();
}

HRESULT CMainApp::Initialize()
{
    /* ¿£Áø ÇÁ·ÎÁ§Æ®¿¡ ´ëÇÑ ÁØºñ. */
    ENGINE_DESC     EngineDesc{};
    EngineDesc.hInstance = g_hInstance;
    EngineDesc.hWnd = g_hWnd;
    EngineDesc.iWinSizeX = g_iWinSizeX;
    EngineDesc.iWinSizeY = g_iWinSizeY;
    EngineDesc.eWinMode = WINMODE::WIN;
    EngineDesc.iNumLevels = ETOUI(LEVEL::END);

    if (FAILED(CGameInstance::Get().Initialize_Engine(EngineDesc, m_pDevice, m_pContext)))
        return E_FAIL;

    if (FAILED(Ready_Gara()))
        return E_FAIL;

    if (FAILED(Ready_DefaultSetting()))
        return E_FAIL;

    if (FAILED(Ready_Prototype_For_StaticLV()))
        return E_FAIL;

    if (FAILED(Start_Level(LEVEL::LOGO)))
        return E_FAIL;









    return S_OK;
}

void CMainApp::Update(f32_t fTimeDelta)
{
    CGameInstance::Get().Update_Engine(fTimeDelta);
}

HRESULT CMainApp::Render()
{
    float4_t       vClearColor = float4_t(0.f, 0.f, 1.f, 1.f);

    CGameInstance::Get().Clear_BackBuffer_View(&vClearColor);
    CGameInstance::Get().Clear_DepthStencil_View();

    if (FAILED(CGameInstance::Get().Bind_PipeLine_Vertex_ShaderResource(ETOUI(VSLOT::CAMERA))))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Bind_PipeLine_Geometry_ShaderResource(ETOUI(GSLOT::CAMERA))))
        return E_FAIL;
    if (FAILED(CGameInstance::Get().Bind_PipeLine_Pixel_ShaderResource(ETOUI(PSLOT::CAMERA))))
        return E_FAIL;
     
    CGameInstance::Get().Draw();

    CGameInstance::Get().Draw_Font(TEXT("Font_165"), TEXT("ÈûµéÁö ¾Ê¾Æ"));

    CGameInstance::Get().Present();

    return S_OK;
}

HRESULT CMainApp::Ready_Gara()
{
    DWORD			dwByte = {};
    HANDLE			hFile = CreateFile(TEXT("../Bin/DataFiles/Navigation.dat"), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (0 == hFile)
        return E_FAIL;

    float3_t		vPoints[3] = {};

    vPoints[0] = float3_t(0.f, 0.f, 10.f);
    vPoints[1] = float3_t(10.f, 0.f, 0.f);
    vPoints[2] = float3_t(0.f, 0.f, 0.f);

    WriteFile(hFile, vPoints, sizeof(float3_t) * 3, &dwByte, nullptr);

    vPoints[0] = float3_t(0.f, 0.f, 10.f);
    vPoints[1] = float3_t(10.f, 0.f, 10.f);
    vPoints[2] = float3_t(10.f, 0.f, 0.f);

    WriteFile(hFile, vPoints, sizeof(float3_t) * 3, &dwByte, nullptr);

    vPoints[0] = float3_t(0.f, 0.f, 20.f);
    vPoints[1] = float3_t(10.f, 0.f, 10.f);
    vPoints[2] = float3_t(0.f, 0.f, 10.f);

    WriteFile(hFile, vPoints, sizeof(float3_t) * 3, &dwByte, nullptr);

    vPoints[0] = float3_t(10.f, 0.f, 10.f);
    vPoints[1] = float3_t(20.f, 0.f, 0.f);
    vPoints[2] = float3_t(10.f, 0.f, 0.f);

    WriteFile(hFile, vPoints, sizeof(float3_t) * 3, &dwByte, nullptr);

    CloseHandle(hFile);

    return S_OK;
}

HRESULT CMainApp::Ready_DefaultSetting()
{
    /*
    MakeSpriteFont "³Ø½¼lv1°íµñ Bold" /FontSize:20 /FastPack /CharacterRegion:0x0020-0x00FF /CharacterRegion:0x3131-0x3163 /CharacterRegion:0xAC00-0xD800 /DefaultCharacter:0xAC00 165ex.spritefont
    */

    if (FAILED(CGameInstance::Get().Add_Font(TEXT("Font_165"), TEXT("../Bin/Resources/Fonts/165ex.spritefont"))))
        return E_FAIL;

    return S_OK;
}

HRESULT CMainApp::Ready_Prototype_For_StaticLV()
{

    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::STATIC), TEXT("Prototype_Component_VIBuffer_Rect"),
        CVIBuffer_Rect::Create(m_pDevice, m_pContext))))
        return E_FAIL;



    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::STATIC), TEXT("Prototype_Component_VS_PosTex"),
        CVertexShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/VS_PosTex.hlsl"), VTXPOSTEX::ElementDesc, VTXPOSTEX::iNumElments))))
        return E_FAIL;

    //m_pContext->VSSetConstantBuffers()


    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::STATIC), TEXT("Prototype_Component_PS_PosTex"),
        CPixelShader::Create(m_pDevice, m_pContext, TEXT("../Bin/ShaderFiles/PS_PosTex.hlsl")))))
        return E_FAIL;

    return S_OK;
}

HRESULT CMainApp::Start_Level(LEVEL eStartLevelID)
{
    if (FAILED(CGameInstance::Get().Change_Level(ETOI(LEVEL::LOADING),
        CLevel_Loading::Create(m_pDevice, m_pContext, eStartLevelID))))
        return E_FAIL;

    //MakeSpriteFont "³Ø½¼lv1°íµñ Bold" "165.SpriteFont"

    return S_OK;
}

unique_ptr<CMainApp> CMainApp::Create()
{
    auto pInstance = unique_ptr<CMainApp>(new CMainApp());

    if (FAILED(pInstance->Initialize()))
    {
        MSG_BOX("Failed to Created : CMainApp");
        pInstance.reset();        
    }

    return pInstance;
}
