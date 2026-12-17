#include "Loader.h"
#include "Level_Loading.h"
#include "Level_Logo.h"
#include "Level_Base.h"
#include "Level_ZeroZone.h"
#include "Level_Lab1.h"
#include "BackGround.h"
#include "Texture.h"

CLevel_Loading::CLevel_Loading(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CLevel{ pDevice,pContext }
{
}


HRESULT CLevel_Loading::Initialize(LEVEL eNextLevel, void* pArg)
{
    if (FAILED(__super::Initialize()))
        return E_FAIL;
    m_eNextLevelID = eNextLevel;
    if (nullptr != pArg)
    {
        auto pDesc = static_cast<LEVELLOADING_DESC*> (pArg);
        m_vStartPlayerPos = pDesc->vPlayerStartPos;
    }
    CGameInstance::Get().Set_LayerActive(ETOUI(LEVEL::STATIC), L"Layer_Static", false);
    auto pMouse = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), L"Layer_Static", GO::Client_Mouse);
    if (nullptr != pMouse) pMouse->Set_Active(true);

    /* 로딩레벨에 필요한 객체들을 생성하는 과정. */
    if (FAILED(Ready_Layer_BackGround()))
        return E_FAIL;

    if (FAILED(Ready_Layer_UI()))
        return E_FAIL;

    /* 다음 레벨을 위한 자원 준비하는 과정*/
    m_pLoader = CLoader::Create(m_pDevice, m_pContext, eNextLevel);
    if (nullptr == m_pLoader)
        return E_FAIL;

    return S_OK;
}

void CLevel_Loading::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);
    if (true == m_pLoader->isFinished())
    {
        shared_ptr<CLevel> pNewLevel = { nullptr };

        if (LEVEL::MAIN_MENU == m_eNextLevelID)
        {
            pNewLevel = CLevel_Logo::Create(m_pDevice, m_pContext);
        }
        else if (LEVEL::BASE == m_eNextLevelID)
        {
            CLevel_Base::LEVELBASE_DESC pDesc = {};
            pDesc.vPlayerStartPos = m_vStartPlayerPos;
            pNewLevel = CLevel_Base::Create(m_pDevice, m_pContext, &pDesc);
        }
        else if (LEVEL::ZEROZONE == m_eNextLevelID)
        {
            CLevel_ZeroZone::LEVELZEROZONE_DESC pDesc = {};
            pDesc.vPlayerStartPos = m_vStartPlayerPos;
            pNewLevel = CLevel_ZeroZone::Create(m_pDevice, m_pContext, &pDesc);
        }
        else if (LEVEL::LAB_1 == m_eNextLevelID)
        {
            CLevel_Lab1::LEVELLAB1_DESC pDesc = {};
            pDesc.vPlayerStartPos = m_vStartPlayerPos;
            pNewLevel = CLevel_Lab1::Create(m_pDevice, m_pContext, &pDesc);
        }

        if (FAILED(CGameInstance::Get().Change_Level(ETOI(m_eNextLevelID), pNewLevel)))
            return;
        return;
    }

}

HRESULT CLevel_Loading::Render()
{
    if (FAILED(__super::Render()))
        return E_FAIL;
#ifdef _DEBUG
    m_pLoader->Draw_Debug();
#endif
    return S_OK;
}


HRESULT CLevel_Loading::Ready_Layer_BackGround()
{
    // 텍스처
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::LOADING), Proto::Texture_BackGround,
        CTexture::Create(m_pDevice, m_pContext, TEXT("../../../Resource/Logo/Logo_Background_1280x720.dds"), 1))))
        return E_FAIL;

    // 배경 원형
    if (FAILED(CGameInstance::Get().Add_Prototype(ETOUI(LEVEL::LOADING), Proto::Obj_BackGround,
        CBackGround::Create(m_pDevice, m_pContext))))
        return E_FAIL;

    // 배경 복제본
    if (FAILED(CGameInstance::Get().Add_GameObject(ETOI(LEVEL::LOADING), Proto::Obj_BackGround,
        ETOUI(LEVEL::LOADING), L"Layer_BackGround", GO::BackGround)))
        return E_FAIL;

    return S_OK;
}

HRESULT CLevel_Loading::Ready_Layer_UI()
{
    return S_OK;
}

shared_ptr<CLevel_Loading> CLevel_Loading::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, LEVEL eNextLevel, void* pArg)
{
    auto pInstance = shared_ptr<CLevel_Loading>(new CLevel_Loading(pDevice, pContext));

    if (FAILED(pInstance->Initialize(eNextLevel, pArg)))
    {
        MSG_BOX("Failed to Created : CLevel_Loading");
        pInstance.reset();
    }

    return pInstance;
}