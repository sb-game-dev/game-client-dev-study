#include "DeadBox.h"
#include "InteractBigCircle.h"
#include "InteractSmallCircle.h"
#include "SelectOption.h"
#include "Inven.h"
#include "Player.h"

CDeadBox::CDeadBox(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CContainerObject(pDevice, pContext)
{
}

HRESULT CDeadBox::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;
    return S_OK;
}

HRESULT CDeadBox::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    m_pLootItems = make_shared<vector<shared_ptr<ITEM>>>();

    if (nullptr != pArg)
    {
        auto        pDesc = static_cast<CDeadBox::DEADBOX_DESC*>(pArg);
        m_eDeadBox_Type = pDesc->eDeadBox_Type;
        m_pInven = pDesc->pInven;
        for (const auto& pItem : pDesc->LootItmes)
            m_pLootItems->push_back(pItem);
    }

    if (FAILED(Ready_PartObjects()))
        return E_FAIL;

    if (FAILED(Ready_Components()))
        return E_FAIL;

    if (FAILED(Ready_ConstantBuffer()))
        return E_FAIL;
    return S_OK;
}

void CDeadBox::Priority_Update(f32_t fDeltaTime)
{
    __super::Priority_Update(fDeltaTime);
}

void CDeadBox::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);
    Carried(fDeltaTime);
}
void CDeadBox::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);

    CGameInstance::Get().Add_RenderGroup(RENDERID::PLAYER, static_pointer_cast<CGameObject>(shared_from_this()));

    auto pSelectOption = m_pSelecOption.lock();
    auto pInven = m_pInven.lock();
    auto pPlayer = m_pPlayer.lock();
    if (nullptr == pSelectOption || nullptr == pInven || nullptr == pPlayer)
        return;
    switch (pSelectOption->Get_ConfirmedIndex())
    {
    case 0: // 전리품
        if(false == pInven->Is_Open()) 
            pInven->Set_LootOpen(m_pLootItems, TEXT("전리품"));
        break;
    case 1: //  들기
        pPlayer->CarryDeadBox();
        m_bCarried = true;
        for (const auto& [strTag, pPartUI] : m_PartObjects)
            pPartUI->Set_Active(false);
        break;
    default:
        break;
    }

}

HRESULT CDeadBox::Render()
{
    if (FAILED(__super::Render()))
        return E_FAIL;

    if (FAILED(Bind_Shader()))
        return E_FAIL;

    if (FAILED(Bind_ShaderResources()))
        return E_FAIL;

    uint32_t iNumMeshes = m_pModelCom->Get_NumMeshes();
    for (uint32_t i = 0; i < iNumMeshes; ++i)
    {
        if (FAILED(m_pModelCom->Bind_BoneMatrix(i, 2)))
            return E_FAIL;

        if (FAILED(m_pModelCom->Bind_Material(i, ModelFile::TEXTURE_TYPE::DIFFUSE, 0, 0)))
            return E_FAIL;

        if (FAILED(m_pModelCom->Render(i)))
            return E_FAIL;
    }

    return S_OK;
}

void CDeadBox::Set_InteractiveUIActive(bool_t bFlag)
{
    auto pSelecOption = m_pSelecOption.lock();
    if(nullptr != pSelecOption)
        pSelecOption->Set_Active(bFlag);
}

void CDeadBox::Carried(f32_t fDeltaTime)
{
    if (false == m_bCarried)
        return;
    auto pPlayerPos = m_pPlayer.lock()->Get_Transform()->Get_State(STATE::POSITION);
    auto pPlayerLook = m_pPlayer.lock()->Get_Transform()->Get_State(STATE::LOOK);
    m_pTransformCom->Set_State(STATE::POSITION, pPlayerPos + XMVector3Normalize(pPlayerLook) * 0.5f);
    m_pTransformCom->LookAt(pPlayerPos + XMVector3Normalize(pPlayerLook));
    if (CGameInstance::Get().Key_Down(DIK_F))
    {
        m_bCarried = false;
        for(const auto&[strTag, pPartUI] : m_PartObjects )
            pPartUI->Set_Active(true);
    }
}



HRESULT CDeadBox::Ready_Components()
{
    if (m_eDeadBox_Type == DEADBOX_TYPE::BBQ)
    {
        if (FAILED(__super::Add_Component(ETOUI(m_iLevelIndex), Proto::Model_BBQ,
            TEXT("Com_Model"), m_pModelCom)))
            return E_FAIL;
    }
    else if (m_eDeadBox_Type == DEADBOX_TYPE::BOX)
    {
        if (FAILED(__super::Add_Component(ETOUI(m_iLevelIndex), Proto::Model_DeadBox,
            TEXT("Com_Model"), m_pModelCom)))
            return E_FAIL;
    }
    else
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VS_MODEL,
        TEXT("Com_VS"), m_pVSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_MODEL,
        TEXT("Com_PS"), m_pPSCom)))
        return E_FAIL;

    return S_OK;
}

HRESULT CDeadBox::Ready_PartObjects()
{
    auto pPlayer = static_pointer_cast<CPlayer>(CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), TEXT("Layer_Static"), GO::Player));
    auto pPlayerTransform = pPlayer->Get_Transform();
    if (nullptr != pPlayer)
    {
        m_pPlayer = pPlayer;
    }

    CInteractBigCircle::INTERATCBIGCIRCLE_DESC     BCDesc{};
    BCDesc.pParentTransformCom = m_pTransformCom;
    BCDesc.pPlayerTransform = pPlayerTransform;
    BCDesc.pInven = m_pInven.lock();

    if (FAILED(__super::Add_PartObject(m_iLevelIndex, Proto::Obj_InteractBigCircle,
        TEXT("Part_BigCircle"), &BCDesc)))
        return E_FAIL;

    CInteractSmallCircle::INTERATCSMALLCIRCLE_DESC     SCDesc{};
    SCDesc.pParentTransformCom = m_pTransformCom;
    SCDesc.pPlayerTransform = pPlayerTransform;
    SCDesc.pInven = m_pInven.lock();

    if (FAILED(__super::Add_PartObject(m_iLevelIndex, Proto::Obj_InteractSmallCircle,
        TEXT("Part_SmallCircle"), &SCDesc)))
        return E_FAIL;

    vector<wstring_t> Options;
    Options.push_back(TEXT("전리품"));
    Options.push_back(TEXT("들기"));

    CSelectOption::SELECTOPTION_DESC     SelectOption_Desc{};
    SelectOption_Desc.pParentTransformCom = m_pTransformCom;
    SelectOption_Desc.pPlayerTransform = pPlayerTransform;
    SelectOption_Desc.Options = Options;
    SelectOption_Desc.pInven = m_pInven.lock();

    if (FAILED(__super::Add_PartObject(m_iLevelIndex, Proto::Obj_SelectOption,
        TEXT("Part_SelectOption"), &SelectOption_Desc)))
        return E_FAIL;
    m_pSelecOption = static_pointer_cast<CSelectOption>(Find_PartObect(TEXT("Part_SelectOption")));
    return S_OK;
}

HRESULT CDeadBox::Ready_ConstantBuffer()
{
    m_pCB = CConstantBuffer::Create(m_pDevice, m_pContext, &m_tCBData, sizeof(m_tCBData));
    if (nullptr == m_pCB)
        return E_FAIL;
    return S_OK;
}

HRESULT CDeadBox::Update_ConstantBuffer()
{
    XMMATRIX matNoTrans = XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrixPtr());
    XMStoreFloat4x4(&m_tCBData.mat_World, matNoTrans);

    matNoTrans.r[3] = XMVectorSet(0.f, 0.f, 0.f, 1.f);
    XMMATRIX matWorldInvTranspos = XMMatrixTranspose(XMMatrixInverse(nullptr, matNoTrans));
    XMStoreFloat4x4(&m_tCBData.mat_WorldInvTranspose, matWorldInvTranspos);
    return S_OK;
}

HRESULT CDeadBox::Bind_Shader()
{
    if (FAILED(m_pVSCom->Begin()))
        return E_FAIL;
    if (FAILED(m_pPSCom->Begin()))
        return E_FAIL;
    return S_OK;
}

HRESULT CDeadBox::Bind_ShaderResources()
{
    Update_ConstantBuffer();
    m_pCB->Bind_Vertex_ShaderResource(ETOUI(VSLOT::WORLD), &m_tCBData);
    return S_OK;
}



shared_ptr<CDeadBox> CDeadBox::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CDeadBox>(new CDeadBox(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Create Failed : CDeadBox");
        pInstance.reset();
    }
    return pInstance;
}

shared_ptr<CPrototype> CDeadBox::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CDeadBox>(new CDeadBox(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Clone Failed : CDeadBox");
        pInstance.reset();
    }
    return pInstance;
}
