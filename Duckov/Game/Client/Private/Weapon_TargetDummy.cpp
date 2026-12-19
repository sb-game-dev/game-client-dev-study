#include "Weapon_TargetDummy.h"
#include "GameInstance.h"
#include "Bullet_Manager.h"
#include "Body_Player.h"
#include "Little_Duck.h"

CWeapon_TargetDummy::CWeapon_TargetDummy(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
    : CPartObject{ pDevice, pContext }
{
}

HRESULT CWeapon_TargetDummy::Initialize_Prototype()
{
    if (FAILED(__super::Initialize_Prototype()))
        return E_FAIL;

    /* 백그라운드 원형객체에 필요한 정보를 다 채워둔다. */

    return S_OK;
}

HRESULT CWeapon_TargetDummy::Initialize(void* pArg)
{
    if (nullptr != pArg)
    {
        auto        pDesc = static_cast<CWeapon_TargetDummy::Weapon_TargetDummy_DESC*>(pArg);
        m_pSocketMatrix = pDesc->pSocketMatrix;
        m_pModelTag = pDesc->pWeaponTag;
        m_eWeaponType = pDesc->eWeaponType;
        m_vWeaponOffset = pDesc->vWeaponOffset;
    }

    /* 백그라운드 사본객체를 생성할때 원형이 읽어놓은 정보를 사본객체에게 채워준다. */
    if (FAILED(__super::Initialize(pArg)))
        return E_FAIL;

    if (FAILED(Ready_Components()))
        return E_FAIL;

    //m_pTransformCom->Set_Scale(10.f, 10.f, 10.f);
    m_pTransformCom->Rotation(-90.f, 0.f, 0.f);
    //m_pTransformCom->Set_State(STATE::POSITION, XMVectorSet(0.8f, 0.f, 0.f, 1.f));

    m_tDamageDesc.fDamage = 10.f;
    m_tDamageDesc.pWeapon = static_pointer_cast<CGameObject>(shared_from_this());
    m_tDamageDesc.iDamageType = ETOUI(DAMAGE_TYPE::MELEE);
    m_tDamageDesc.pAttackObject = static_pointer_cast<CGameObject>(m_pParent.lock());

    return S_OK;
}

void CWeapon_TargetDummy::Priority_Update(f32_t fDeltaTime)
{
    __super::Priority_Update(fDeltaTime);

    auto pBullet_Manager = m_pBullet_Manager.lock();
    if (nullptr == pBullet_Manager)
    {
        pBullet_Manager = dynamic_pointer_cast<CBullet_Manager>(CGameInstance::Get().Find_GameObject(
            ETOUI(LEVEL::STATIC), L"Layer_Static", GO::Bullet_Manager));
        if (nullptr == pBullet_Manager)
            return;
        m_pBullet_Manager = pBullet_Manager;
    }
}

void CWeapon_TargetDummy::Update(f32_t fDeltaTime)
{
    __super::Update(fDeltaTime);

    if (m_eWeaponType == ITEM_TYPE::GUN)
    {
        Update_GunAttack(fDeltaTime);
        Update_Reload(fDeltaTime);
        Play_FireAnim(fDeltaTime);
    }

    matrix_t        SocketMatrix = XMLoadFloat4x4(m_pSocketMatrix);
    matrix_t        ChildMatrix;

    if (m_eWeaponType == ITEM_TYPE::MELEE)
    {
        ChildMatrix = XMLoadFloat4x4(m_pTransformCom->Get_WorldMatrixPtr()) * SocketMatrix; 
    }
    else if(m_eWeaponType == ITEM_TYPE::GUN)
    {
        vector_t vHandPos = XMVector3TransformCoord(XMLoadFloat3(&m_vWeaponOffset), SocketMatrix);
        matrix_t SocketMatrixOnlyPos = XMMatrixTranslationFromVector(vHandPos);
        matrix_t Recoil = XMMatrixTranslation(0.f, 0.f, -m_fRecoilOffset);
        ChildMatrix = Recoil * SocketMatrixOnlyPos;
    }
    __super::Update_CombinedWorldMatrix(ChildMatrix);
    if (m_eWeaponType == ITEM_TYPE::MELEE)
        Update_MeleeAttack();

}


void CWeapon_TargetDummy::Late_Update(f32_t fDeltaTime)
{
    __super::Late_Update(fDeltaTime);
    vector_t vCam = CGameInstance::Get().Get_CamPosition();
    vector_t vPos = XMVectorSet(m_CombinedWorldMatrix.m[3][0], m_CombinedWorldMatrix.m[3][1], m_CombinedWorldMatrix.m[3][2], 1.f);
    if (XMVectorGetX(XMVector3LengthSq(vPos - vCam)) > 100.f * 100.f)
        return;

   
    CGameInstance::Get().Add_RenderGroup(RENDERID::PLAYER, dynamic_pointer_cast<CGameObject>(shared_from_this()));
    
}

HRESULT CWeapon_TargetDummy::Render()
{
    if (FAILED(Bind_Shader()))
        return E_FAIL;

    if (FAILED(Bind_ShaderResources(XMLoadFloat4x4(&m_CombinedWorldMatrix))))
        return E_FAIL;

    uint32_t        iNumMeshes = m_pModelCom->Get_NumMeshes();

    for (uint32_t i = 0; i < iNumMeshes; i++)
    {
        if (FAILED(m_pModelCom->Bind_Material(i, ModelFile::TEXTURE_TYPE::DIFFUSE, 0, 0)))
            return E_FAIL;

        if (FAILED(m_pModelCom->Render(i)))
            return E_FAIL;
    }

    __super::Unbind_HitRatio();
#ifdef _DEBUG
    m_pCube_Collider->Render_Collider({ 0.f,1.f,0.f,1.f });
#endif
    return S_OK;
}

HRESULT CWeapon_TargetDummy::Change_Model(const wstring_t& strModelPath)
{
    const wstring_t strModelTag = Normalize_AssetPath(strModelPath);

    if (false == CGameInstance::Get().Has_Prototype(m_iLevelIndex, strModelTag))
        return E_FAIL;

    Remove_Component(TEXT("Com_Model"));
    if (FAILED(__super::Add_Component(m_iLevelIndex, strModelTag, TEXT("Com_Model"), m_pModelCom)))
        return E_FAIL;

    return S_OK;
}

void CWeapon_TargetDummy::Play_FireAnim(const f32_t fDeltaTime)
{
    const f32_t fKick = 0.1f;                           // 최대 뒤로 밀리는 거리
    const f32_t fRecover = min(m_fFireinterval, 0.08f); // 원래 위치로 돌아오는 시간

    f32_t fElapsed = m_fFireinterval - m_fFireTimer;    // 마지막 발사 후 지난 시간
    f32_t fRatio = 1.f - fElapsed / fRecover;           // 발사 직후 1 -> 회복이 끝나면 0
    m_fRecoilOffset = fKick * max(0.f, min(fRatio, 1.f));    
}

void CWeapon_TargetDummy::Update_MeleeAttack()
{
    auto pBody = static_pointer_cast<CLittle_Duck>(m_pParent.lock())->Get_Body();
    if (PLAYER_ANIM::ATTACK_L2R != pBody->Get_LowerAnimState())
    {
        m_pCube_Collider->Set_Active(false);
        return;
    }
    f32_t fRatio = pBody->Get_CurrentTrackPosition(false) / pBody->Get_Duration(false);
    if (fRatio > 0.4f && fRatio < 0.8f)
    {
        m_pCube_Collider->Set_Active(true);
        m_pCube_Collider->Update_Info();
    }
    else
    {
        m_pCube_Collider->Set_Active(false);
        Clear_Hit_Targets();
    }
}

void CWeapon_TargetDummy::TriggerEnter(shared_ptr<class CCollider> pOtherCollider)
{
    if (false == m_pCube_Collider->Get_Active())
        return;
    auto pOtherObject = pOtherCollider->Get_Owner().lock();

    if (pOtherObject == static_pointer_cast<CGameObject>(m_pParent.lock()))
        return;

    for (auto pHit_Target : m_Hit_Targets)
    {
        if (pHit_Target.lock() == pOtherObject)
            return;
    }
    pOtherObject->Take_Damage(m_tDamageDesc);
    m_Hit_Targets.push_back(pOtherObject);
}

void CWeapon_TargetDummy::Clear_Hit_Targets()
{
    m_Hit_Targets.clear();
}

HRESULT CWeapon_TargetDummy::Ready_Components()
{
    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), m_pModelTag,
        TEXT("Com_Model"), m_pModelCom)))
        return E_FAIL;

    if (m_pModelTag == Proto::Model_Weapon_AK47)
        m_fFireinterval = 0.35f;
    if (m_pModelTag == Proto::Model_Weapon_M700)
        m_fFireinterval = 0.6f;
    if (m_pModelTag == Proto::Model_Weapon_PM)
        m_fFireinterval = 0.4f;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::VS_MODEL,
        TEXT("Com_VS"), m_pVSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::PS_MODEL,
        TEXT("Com_PS"), m_pPSCom)))
        return E_FAIL;

    if (FAILED(__super::Add_Component(ETOUI(LEVEL::STATIC), Proto::Cube_Collider,
        TEXT("Com_Cube_Collider"), m_pCube_Collider)))
        return E_FAIL;

    m_pCube_Collider->Set_OBBSize(m_pModelCom->GetBoundingBox());
    m_pCube_Collider->Set_Active(false);
    m_pCube_Collider->Set_Offset(m_pModelCom->GetBoundingBox().Center);
    return S_OK;
}

HRESULT CWeapon_TargetDummy::Bind_Shader()
{
    if (FAILED(m_pVSCom->Begin()))
        return E_FAIL;

    if (FAILED(m_pPSCom->Begin()))
        return E_FAIL;

    return S_OK;
}

HRESULT CWeapon_TargetDummy::Bind_ShaderResources(const matrix_t& matWorld)
{
    if (FAILED(__super::Bind_HitRatio()))
        return E_FAIL;
    return __super::Bind_Vertex_ShaderResource(ETOUI(VSLOT::WORLD), matWorld);
}

void CWeapon_TargetDummy::Update_GunAttack(f32_t fDeltaTime)
{
    if (m_fFireTimer > 0.f)
        m_fFireTimer -= fDeltaTime;
    else if (m_bFire)
    {
        float3_t vPos = { m_CombinedWorldMatrix._41,m_CombinedWorldMatrix._42,m_CombinedWorldMatrix._43 };
        float3_t vDir = { m_CombinedWorldMatrix._31,m_CombinedWorldMatrix._32,m_CombinedWorldMatrix._33 };
        f32_t fSpeed = { 100.f };

        f32_t fSpread = min(m_iFireCnt / 3.f, 5.f);

        // 총알 확산
        XMStoreFloat3(&vDir,
            XMVector3TransformNormal(XMLoadFloat3(&vDir), XMMatrixRotationY(XMConvertToRadians(CGameInstance::Get().Random(-fSpread / 2.f, fSpread / 2.f)))));
        Fire(vPos, vDir, fSpeed);   //총알 발사
        m_fFireTimer += m_fFireinterval;
        ++m_iFireCnt;

        if (m_iCurAmmo > 0)
            --m_iCurAmmo;
        else if(false == m_isReloading)
        {
            m_fReloadTimer = 0.f;
            m_isReloading = true;
            m_bFire = false;
            static_pointer_cast<CLittle_Duck>(m_pParent.lock())->Set_DialogeBubbleType(CUI_DialogueBubble::BUBBLE_TYPE::RELOADING);
        }
    }
    else
        m_iFireCnt = 0;
}

void CWeapon_TargetDummy::Fire(const float3_t vPos, const float3_t& vDir, f32_t fSpeed)
{
    auto pBullet_Manager = m_pBullet_Manager.lock();
    if (nullptr == pBullet_Manager)
        return;

    f32_t fBulletDamage = { 5.f };
    if (m_pModelTag == Proto::Model_Weapon_AK47)
        fBulletDamage += 15.f;
    else if (m_pModelTag == Proto::Model_Weapon_M700)
        fBulletDamage += 20.f;
    else if (m_pModelTag == Proto::Model_Weapon_PM)
        fBulletDamage += 5.f;

    pBullet_Manager->Bullet_Active(vPos, vDir, fSpeed, static_pointer_cast<CGameObject>(m_pParent.lock()), fBulletDamage);
}

void CWeapon_TargetDummy::Update_Reload(f32_t fDeltaTime)
{
    if (false == m_isReloading)
        return;
    m_fReloadTimer += fDeltaTime;
    if (m_fReloadTimer >= m_fReloadTime)
    {
        m_isReloading = false;
        m_bFire = true;
        m_iCurAmmo = m_iMaxAmmo;
        m_fReloadTimer = 0.f;
    }
}

shared_ptr<CWeapon_TargetDummy> CWeapon_TargetDummy::Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    auto pInstance = shared_ptr<CWeapon_TargetDummy>(new CWeapon_TargetDummy(pDevice, pContext));

    if (FAILED(pInstance->Initialize_Prototype()))
    {
        MSG_BOX("Failed to Created : CWeapon_TargetDummy");
        pInstance.reset();
    }

    return pInstance;
}


shared_ptr<CPrototype> CWeapon_TargetDummy::Clone(void* pArg)
{
    shared_ptr<CWeapon_TargetDummy> pInstance = shared_ptr<CWeapon_TargetDummy>(new CWeapon_TargetDummy(*this));

    if (FAILED(pInstance->Initialize(pArg)))
    {
        MSG_BOX("Failed to Cloned : CWeapon_TargetDummy");
        pInstance.reset();
    }

    return pInstance;
}