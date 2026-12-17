#include "Door_Swing.h"
#include "InteractBigCircle.h"
#include "InteractSmallCircle.h"
#include "SelectOption.h"
#include "Inven.h"

CDoor_Swing::CDoor_Swing(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CContainerObject(pDevice, pContext)
{
}

HRESULT CDoor_Swing::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;
    return S_OK;
}

HRESULT CDoor_Swing::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    if (nullptr != pArg)
    {
        auto        pDesc = static_cast<CDoor_Swing::DOOR_SWING_DESC*>(pArg);

        m_pInven = pDesc->pInven;
        m_strOptionTag = pDesc->strOptionTag;
        m_strModelPath = pDesc->strModelPath;
        m_fSwingSign = pDesc->fSwingSign;
    }

    if (FAILED(Ready_ConstantBuffer()))
        return E_FAIL;

    if (FAILED(Ready_Components()))
        return E_FAIL;

    if (FAILED(Ready_PartObjects()))
        return E_FAIL;

    m_fStartYaw = m_vQuaternion.y;
    m_fCurrnetYaw = m_vQuaternion.y;
    return S_OK;
}

void CDoor_Swing::Priority_Update(f32_t fDeltaTime)
{
    __super::Priority_Update(fDeltaTime); 
    if (false == m_bCheckActiveNavCell)
    {
        m_pCube_Collider->Update_Info();
        m_bCheckActiveNavCell = true;
        m_pNavigationCom->Get_CollisionCellIndices(m_pCube_Collider->Get_Info(), m_DeactiveCellIndices);

        for (const auto& CellIndex : m_DeactiveCellIndices)
            m_pNavigationCom->Add_DeActiveCnt(CellIndex);
        m_pCube_Collider->Set_Active(false);
    }
}

void CDoor_Swing::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);

    if (m_bSwingState)
    {
        if (m_bOpen)
            CloseDoor(fDeltaTime);
        else
            OpenDoor(fDeltaTime);
    }

}
void CDoor_Swing::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);
    vector_t vCam = CGameInstance::Get().Get_CamPosition();
    vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);
    if (XMVectorGetX(XMVector3LengthSq(vPos - vCam)) > 100.f * 100.f)
        return;

    if (Is_InFrustum())
        CGameInstance::Get().Add_RenderGroup(RENDERID::NONALPHA, dynamic_pointer_cast<CGameObject>(shared_from_this()));

    auto pSelectOption = m_pSelecOption.lock();
    auto pInven = m_pInven.lock();
    if (nullptr == pSelectOption || nullptr == pInven)
        return;
    switch (pSelectOption->Get_ConfirmedIndex())
    {
    case 0: // 상호작용 눌렀을 때
        if (false == m_bSwingState && false == pInven->Is_Open())
        {
            m_pSelecOption.lock()->Set_Active(false);
            m_bSwingState = true;
        }
        break;
    default:
        break;
    }

}

HRESULT CDoor_Swing::Render()
{
    if (FAILED(__super::Render()))
        return E_FAIL;
    if (FAILED(Bind_ShaderResources()))
        return E_FAIL;
    if (FAILED(Bind_Shader()))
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

HRESULT CDoor_Swing::Ready_Components()
{
    if (FAILED(__super::Add_Component(ETOUI(m_iLevelIndex), m_strModelPath,
        TEXT("Com_Model"), m_pModelCom)))
        return E_FAIL;

    if (m_iLevelIndex == ETOUI(LEVEL::BASE))
    {
        if (FAILED(__super::Add_Component(m_iLevelIndex, Proto::Base1_Navigation, TEXT("Com_Navigation"), m_pNavigationCom)))
            return E_FAIL;
    }
    else if (m_iLevelIndex == ETOUI(LEVEL::ZEROZONE))
    {
        if (FAILED(__super::Add_Component(m_iLevelIndex, Proto::ZeroZone_Navigation, TEXT("Com_Navigation"), m_pNavigationCom)))
            return E_FAIL;
    }
    else if (m_iLevelIndex == ETOUI(LEVEL::LAB_1))
    {

        if (FAILED(__super::Add_Component(m_iLevelIndex, Proto::Lab1_Navigation, TEXT("Com_Navigation"), m_pNavigationCom)))
            return E_FAIL;
    }

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Cube_Collider, TEXT("Com_Cube_Collider"), m_pCube_Collider)))
        return E_FAIL;

    const BoundingBox& AABB = m_pModelCom->GetBoundingBox();
    m_pCube_Collider->Set_OBBSize(AABB); 
    m_pCube_Collider->Set_Offset({ AABB.Center.x, AABB.Center.y, AABB.Center.z });
    m_pCube_Collider->Set_IsTrigger(false);
    m_pCube_Collider->Update_Info();


    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VS_MODEL,
        TEXT("Com_VS"), m_pVSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_MODEL,
        TEXT("Com_PS"), m_pPSCom)))
        return E_FAIL;
    return S_OK;
}

HRESULT CDoor_Swing::Ready_PartObjects()
{
    auto pPlayerTransform = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::STATIC), TEXT("Layer_Static"), GO::Player)->Get_Transform();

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
    Options.push_back(m_strOptionTag);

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

HRESULT CDoor_Swing::Ready_ConstantBuffer()
{
    XMMATRIX matNoTrans = XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrixPtr());
    XMStoreFloat4x4(&m_tCBData.mat_World, matNoTrans);

    matNoTrans.r[3] = XMVectorSet(0.f, 0.f, 0.f, 1.f);
    XMMATRIX matWorldInvTranspos = XMMatrixTranspose(XMMatrixInverse(nullptr, matNoTrans));
    XMStoreFloat4x4(&m_tCBData.mat_WorldInvTranspose, matWorldInvTranspos);

    m_pCB = CConstantBuffer::Create(m_pDevice, m_pContext, &m_tCBData, sizeof(m_tCBData));
    if (nullptr == m_pCB)
        return E_FAIL;

    return S_OK;
}

HRESULT CDoor_Swing::Update_ConstantBuffer()
{
    XMMATRIX matNoTrans = XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrixPtr());
    XMStoreFloat4x4(&m_tCBData.mat_World, matNoTrans);

    matNoTrans.r[3] = XMVectorSet(0.f, 0.f, 0.f, 1.f);
    XMMATRIX matWorldInvTranspos = XMMatrixTranspose(XMMatrixInverse(nullptr, matNoTrans));
    XMStoreFloat4x4(&m_tCBData.mat_WorldInvTranspose, matWorldInvTranspos);

    return S_OK;
}

HRESULT CDoor_Swing::Bind_Shader()
{
    if (FAILED(m_pVSCom->Begin()))
        return E_FAIL;

    if (FAILED(m_pPSCom->Begin()))
        return E_FAIL;
    return S_OK;
}

HRESULT CDoor_Swing::Bind_ShaderResources()
{
    Update_ConstantBuffer();
    if (FAILED(m_pCB->Bind_Vertex_ShaderResource(0, &m_tCBData)))
        return E_FAIL;

    if (FAILED(m_pCB->Bind_Pixel_ShaderResource(0, &m_tCBData)))
        return E_FAIL;

    return S_OK;
}

void CDoor_Swing::Swing(f32_t fDeltaTime)
{
    if (false == m_bSwingState)
        return;
}

void CDoor_Swing::OpenDoor(f32_t fDeltaTime)
{
    if (m_bSwingState == false)
        return;

    m_fCurrnetYaw -= fDeltaTime;
    if (m_fCurrnetYaw <= m_fStartYaw - m_fDeltaAngle)
    {
        m_fCurrnetYaw = m_fStartYaw - m_fDeltaAngle;
        m_bOpen = true;
        m_bSwingState = false;
        m_pSelecOption.lock()->Set_Active(true);
        for (const auto& CellIndex : m_DeactiveCellIndices)
            m_pNavigationCom->Subtract_DeActiveCnt(CellIndex);
    }
    m_pTransformCom->Turn(XMVectorSet(0.f,1.f,0.f,0.f),fDeltaTime * -m_fSwingSign);
}

void CDoor_Swing::CloseDoor(f32_t fDeltaTime)
{
    if (m_bSwingState == false)
        return;

    m_fCurrnetYaw += fDeltaTime;
    if (m_fCurrnetYaw >= m_fStartYaw)
    {
        m_fCurrnetYaw = m_fStartYaw;
        m_bOpen = false;
        m_bSwingState = false;
        m_pSelecOption.lock()->Set_Active(true);
        for (const auto& CellIndex : m_DeactiveCellIndices)
            m_pNavigationCom->Add_DeActiveCnt(CellIndex);
    }
    m_pTransformCom->Turn(XMVectorSet(0.f, 1.f, 0.f, 0.f), fDeltaTime * m_fSwingSign);
}

shared_ptr<CDoor_Swing> CDoor_Swing::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CDoor_Swing>(new CDoor_Swing(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Create Failed : CDoor_Swing");
        pInstance.reset();
    }
    return pInstance;
}

shared_ptr<CPrototype> CDoor_Swing::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CDoor_Swing>(new CDoor_Swing(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Clone Failed : CDoor_Swing");
        pInstance.reset();
    }
    return pInstance;
}

