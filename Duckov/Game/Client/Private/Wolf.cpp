#include "Wolf.h"
#include "Body_TargetDummy.h"
#include "Helmet_TargetDummy.h"
#include "Armor_TargetDummy.h"
#include "Armor.h"
#include "Hill.h"
#include "UI_HpBar.h"
#include "DeadBox.h"
#include "DeadBox_Manager.h"
#include "Client_Func.h"

CWolf::CWolf(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    :CContainerObject(pDevice, pContext)
{
}

HRESULT CWolf::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;
    return S_OK;
}

HRESULT CWolf::Initialize(void* pArg)
{
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    if (nullptr != pArg)
    {
        auto        pDesc = static_cast<CWolf::WOLF_DESC*>(pArg);

        m_pTargetNavigation = pDesc->pTargetNavigation;
        m_pTargetTransform  = pDesc->pTargetTransform;
        m_pInven = pDesc->pInven;
    }

    if (FAILED(Ready_Components()))
        return E_FAIL;
    if (FAILED(Ready_ConstantBuffer()))
        return E_FAIL;
    if (FAILED(Ready_PartObjects()))
        return E_FAIL;

    m_tDamageDesc.fDamage = 10.f;
    m_tDamageDesc.pAttackObject = static_pointer_cast<CGameObject>(shared_from_this());

    return S_OK;
}

void CWolf::Priority_Update(f32_t fDeltaTime)
{
    __super::Priority_Update(fDeltaTime);
}

void CWolf::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);
    m_ePreMonster_State = m_eMonster_State;

    auto pTargetNavigation = m_pTargetNavigation.lock();
    auto pTargetTransform = m_pTargetTransform.lock();
    if (nullptr == pTargetNavigation || nullptr == pTargetTransform)
        return;

    vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);
    vector_t vPlayerPos = pTargetTransform->Get_State(STATE::POSITION);

    // 사거리 안: 경로 갱신 없이 플레이어를 바라보고 공격
    if (XMVectorGetX(XMVector3LengthSq(vPlayerPos - vPos)) <= 0.4f * 0.4f)
    {
        m_eMonster_State = Monster_State::ATTACK;
        m_pTransformCom->LookAtSmooth(XMVectorSetY(vPlayerPos, XMVectorGetY(vPos)),fDeltaTime);
        m_pModelCom->Set_LowerAnimationIndex(ETOUI(WOLF_ANIM::ATTACK));
        f32_t fAnim_Ratio = m_pModelCom->Get_CurrentTrackPosition() / m_pModelCom->Get_Duration();
        if (fAnim_Ratio <= 0.01f)
            m_Hit_Targets.clear();
    }
    // 사거리 밖: 경로를 따라 추적
    else
    {
        m_eMonster_State = Monster_State::RUN;
        m_pTransformCom->Follow_Route(pTargetNavigation->Get_CurrentCellIndex(), vPlayerPos, fDeltaTime, m_pNavigationCom);
        m_pModelCom->Set_LowerAnimationIndex(ETOUI(WOLF_ANIM::RUN));
    }

    m_pModelCom->PlayAnimation(fDeltaTime);

    m_fHitTimeRemaining = max(0.f, m_fHitTimeRemaining - fDeltaTime);

    m_pCube_Collider->Update_Info();
}
void CWolf::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);

    vector_t vCam = CGameInstance::Get().Get_CamPosition();
    vector_t vPos = m_pTransformCom->Get_State(STATE::POSITION);
    if (XMVectorGetX(XMVector3LengthSq(vPos - vCam)) > 100.f * 100.f)
        return;
    
    if (Is_InFrustum())
    {
        CGameInstance::Get().Add_RenderGroup(RENDERID::PLAYER, dynamic_pointer_cast<CGameObject>(shared_from_this()));
        CGameInstance::Get().Add_RenderGroup(RENDERID::OCCLUDEDPLAYER, dynamic_pointer_cast<CGameObject>(shared_from_this()));
    }
}

HRESULT CWolf::Render()
{
    if (FAILED(__super::Render()))
        return E_FAIL;
    return Render_Mesh(m_pTransformCom->Get_World(), m_pPSCom);
}

HRESULT CWolf::Render_Occluded()
{
    if (FAILED(__super::Render()))
        return E_FAIL;
    return Render_Mesh(m_pTransformCom->Get_World(), m_pPS_Occluded);
}

void CWolf::TriggerEnter(shared_ptr<class CCollider> pOtherCollider)
{
    if (m_eMonster_State != Monster_State::ATTACK)
        return;

    if (false == m_pCube_Collider->Get_Active())
        return;
    auto pOtherObject = pOtherCollider->Get_Owner().lock();

    for (auto pHit_Target : m_Hit_Targets)
    {
        if (pHit_Target.lock() == pOtherObject)
            return;
    }
    pOtherObject->Take_Damage(m_tDamageDesc);
    m_Hit_Targets.push_back(pOtherObject);
}

void CWolf::Take_Damage(const DAMAGE_DESC& Desc)
{
    m_fHP -= Desc.fDamage;
    m_pHpBar->Initialize_HitAnimation();
    m_fHitTimeRemaining = m_fHitDuration;
    if (m_fHP <= 0)
    {
        Create_DeadBox();
        Set_Dead();
    }
}


HRESULT CWolf::Ready_Components()
{
    if (FAILED(__super::Add_Component(ETOUI(m_iLevelIndex), Proto::Model_Wolf,
        TEXT("Com_Model"), m_pModelCom)))
        return E_FAIL;

    m_pModelCom->PlayAnimation(0.f);
    m_pModelCom->Set_Animation_Loop(ETOUI(WOLF_ANIM::RUN));
    m_pModelCom->Set_Animation_Loop(ETOUI(WOLF_ANIM::WALK));
    m_pModelCom->Set_Animation_Loop(ETOUI(WOLF_ANIM::IDLE_A));
    m_pModelCom->Set_Animation_Loop(ETOUI(WOLF_ANIM::ATTACK));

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

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Cube_Collider, TEXT("Com_Cube_Collider"), m_pCube_Collider)))
        return E_FAIL;

    BoundingBox tBox{ { 0.f, 0.554f, 0.f }, { 0.25f, 0.553f, 0.807f } };
    m_pCube_Collider->Set_OBBSize(tBox);
    m_pCube_Collider->Set_Offset({ 0.f, tBox.Extents.y, 0.f });
    m_pCube_Collider->Set_IsTrigger(true);

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VS_ANIM_MODEL,
        TEXT("Com_VS"), m_pVSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_MODEL,
        TEXT("Com_PS"), m_pPSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_VTXCOL_OCCLUDED_ENEMY,
        TEXT("Com_PS_OCCLUDED"), m_pPS_Occluded)))
        return E_FAIL;

    return S_OK;
}
void CWolf::Create_DeadBox()
{
    CDeadBox::DEADBOX_DESC pDesc = {};
    pDesc.eDeadBox_Type = CDeadBox::DEADBOX_TYPE::BBQ;
    pDesc.pInven = m_pInven.lock();

    vector<shared_ptr<ITEM>> LootItems;
    Make_DeadBox_Wolf(LootItems);

    float3_t vPos = {};
    XMStoreFloat3(&vPos, m_pTransformCom->Get_State(STATE::POSITION));
    pDesc.fPosX = vPos.x;
    pDesc.fPosY = vPos.y;
    pDesc.fPosZ = vPos.z;
    pDesc.LootItmes = LootItems;

    uint32_t iNumDeadBox = {};
    while (CGameInstance::Get().Find_GameObject(ETOUI(m_iLevelIndex), TEXT("Layer_GameObject"), GO::DeadBox + to_wstring(iNumDeadBox)))
    {
        ++iNumDeadBox;
    }
    auto pDeadBox = dynamic_pointer_cast<CDeadBox>(CGameInstance::Get().Clone_Prototype(ETOUI(m_iLevelIndex), Proto::Obj_DeadBox, &pDesc));
    if (nullptr == pDeadBox)
        return;
    pDeadBox->Set_InteractiveUIActive(false);
    CGameInstance::Get().Add_GameObject(m_iLevelIndex, TEXT("Layer_GameObject"), GO::DeadBox + to_wstring(iNumDeadBox), pDeadBox);

    auto pDeadBox_Manager = CGameInstance::Get().Find_GameObject(m_iLevelIndex, TEXT("Layer_GameObject"), GO::DeadBox_Manager);
    if (nullptr == pDeadBox_Manager)
        return;
    static_pointer_cast<CDeadBox_Manager>(pDeadBox_Manager)->Add_DeadBox(pDeadBox);
}

HRESULT CWolf::Ready_PartObjects()
{
    CUI_HpBar::UIHPBAR_DESC    UI_HpBarDesc{};
    UI_HpBarDesc.pParentTransformCom = m_pTransformCom;
    UI_HpBarDesc.pName = TEXT("늑대");
    if (FAILED(__super::Add_PartObject(ETOUI(LEVEL::STATIC), Proto::Obj_UI_HpBar,
        TEXT("Part_HpBar"), &UI_HpBarDesc)))
        return E_FAIL;
    m_pHpBar = dynamic_pointer_cast<CUI_HpBar>(m_PartObjects[TEXT("Part_HpBar")]);
    return S_OK;
}

HRESULT CWolf::Ready_ConstantBuffer()
{
    XMMATRIX matNoTrans = XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrixPtr());
    XMStoreFloat4x4(&m_tCBData.mat_World, matNoTrans);

    matNoTrans.r[3] = XMVectorSet(0.f, 0.f, 0.f, 1.f);
    XMMATRIX matWorldInvTranspos = XMMatrixTranspose(XMMatrixInverse(nullptr, matNoTrans));
    XMStoreFloat4x4(&m_tCBData.mat_WorldInvTranspose, matWorldInvTranspos);

    m_pCB = CConstantBuffer::Create(m_pDevice, m_pContext, &m_tCBData, sizeof(m_tCBData));
    if (nullptr == m_pCB)
        return E_FAIL;

    m_pCBHitRatio = CConstantBuffer::Create(m_pDevice, m_pContext, &m_vHitRatio, sizeof(m_vHitRatio));
    if (nullptr == m_pCBHitRatio)
        return E_FAIL;

    return S_OK;
}

void CWolf::Update_ConstantBuffer(fmatrix_t matWorld)
{
    XMMATRIX matNoTrans = matWorld;
    XMStoreFloat4x4(&m_tCBData.mat_World, matNoTrans);

    matNoTrans.r[3] = XMVectorSet(0.f, 0.f, 0.f, 1.f);
    XMMATRIX matWorldInvTranspos = XMMatrixTranspose(XMMatrixInverse(nullptr, matNoTrans));
    XMStoreFloat4x4(&m_tCBData.mat_WorldInvTranspose, matWorldInvTranspos);

    m_vHitRatio.x = m_fHitTimeRemaining / m_fHitDuration;
    m_vHitRatio.y = m_fHitTimeRemaining / m_fHitDuration;
    m_vHitRatio.z = m_fHitTimeRemaining / m_fHitDuration;
    m_vHitRatio.w = m_fHitTimeRemaining / m_fHitDuration;
}

HRESULT CWolf::Bind_Shader(shared_ptr<CPixelShader> pPS)
{

    if (FAILED(m_pVSCom->Begin()))
        return E_FAIL;

    if (FAILED(pPS->Begin()))
        return E_FAIL;
    return S_OK;
}

HRESULT CWolf::Bind_ShaderResources(const matrix_t& matWorld)
{
    Update_ConstantBuffer(m_pTransformCom->Get_World());
    if (FAILED(m_pCB->Bind_Vertex_ShaderResource(0, &m_tCBData)))
        return E_FAIL;

    if (FAILED(m_pCB->Bind_Pixel_ShaderResource(0, &m_tCBData)))
        return E_FAIL;
    return S_OK;
}

HRESULT CWolf::Render_Mesh(const XMMATRIX& matWorld, shared_ptr<CPixelShader> pPS)
{
    if (FAILED(Bind_ShaderResources(matWorld)))
        return E_FAIL;

    if (FAILED(Bind_Shader(pPS)))
        return E_FAIL;

    if (FAILED(m_pCBHitRatio->Bind_Pixel_ShaderResource(7, &m_vHitRatio)))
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

    ID3D11Buffer* pNull = nullptr;
    m_pContext->PSSetConstantBuffers(7, 1, &pNull);

    m_pCube_Collider->Render_Collider(float4_t(0.f, 1.f, 0.f, 1.f));
    return S_OK;
}

shared_ptr<CWolf> CWolf::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CWolf>(new CWolf(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Create Failed : CWolf");
        pInstance.reset();
    }
    return pInstance;
}

shared_ptr<CPrototype> CWolf::Clone(void* pArg)
{
    auto pInstance = shared_ptr<CWolf>(new CWolf(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Clone Failed : CWolf");
        pInstance.reset();
    }
    return pInstance;
}
