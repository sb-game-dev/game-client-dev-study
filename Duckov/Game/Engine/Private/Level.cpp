#include "Level.h"
#include "GameInstance.h"
#include "StaticProp.h"
#include "StaticProp_Instance.h"

CLevel::CLevel(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
	:m_pDevice{pDevice}
	,m_pContext{pContext}
{
}


HRESULT CLevel::Initialize()
{
	return S_OK;
}
void CLevel::Update(f32_t fDeltaTime)
{

}

HRESULT	CLevel::Render()
{
	return S_OK;
}

HRESULT CLevel::Load_Scene(const wstring& strPath, uint32_t iLevelIndex, wstring_t strLayerTag)
{
    vector<MAPFILE_ENTRY> Entries;
    if (FAILED(CMapFile::Load_Entries(strPath, Entries)))
        return E_FAIL;

    for (uint32_t i = 0; i < static_cast<uint32_t>(Entries.size()); ++i)
    {
        if (FAILED(Spawn_StaticProp(Entries[i], iLevelIndex, strLayerTag, L"Prop_" + to_wstring(i))))
            return E_FAIL;
    }
    return S_OK;
}

HRESULT CLevel::Load_Scene_Instanced(const wstring& strPath, uint32_t iLevelIndex, wstring_t strLayerTag, uint32_t iMinInstances)
{
    vector<MAPFILE_ENTRY> Entries;
    if (FAILED(CMapFile::Load_Entries(strPath, Entries)))
        return E_FAIL;
    
    // 같은 모델을 쓰는 객체끼리 묶기
    // 키 : 모델 경로
    // 값 : 그 모델을 쓰는 객체들의 포인터
    map<wstring_t, vector<const MAPFILE_ENTRY*>> Groups;
    for (const auto& Entry : Entries)
    {
        if (Spawn_Special(Entry, iLevelIndex, strLayerTag))
            continue;
        Groups[Normalize_AssetPath(Entry.strModelPath)].push_back(&Entry);
    }

    // 그룹 순회
    for (const auto& [strModelPath, Group] : Groups)
    {
        // 그룹의 크기가 최소 인스턴스 개수보다 작으면 인스턴스로 생성하지 않고 일반 객체로 생성
        if (Group.size() < iMinInstances)
        {
            for (const auto pEntry : Group)
                if (FAILED(Spawn_StaticProp(*pEntry, iLevelIndex, strLayerTag, L"Prop_" + to_wstring(m_iPropIndex++))))
                    return E_FAIL;
            continue;
        }

        // 인스턴스로 생성 -> 월드 행렬 채우기
        CStaticProp_Instance::STATICPROP_INSTANCE_DESC Desc = {};
        Desc.iLevelIndex = iLevelIndex;
        Desc.strModelPath = strModelPath;
        Desc.WorldMats.reserve(Group.size());
        for (const auto pEntry : Group)
        {
            float4x4_t WorldMat = {};
            XMStoreFloat4x4(&WorldMat, CMapFile::Compute_WorldMatrix(*pEntry));
            Desc.WorldMats.push_back(WorldMat);
        }
        // 원형 객체없이 바로 생성 + 바로 Add_GameObject에 넣기
        auto pInstance = CStaticProp_Instance::Create(m_pDevice, m_pContext, Desc);

        if (FAILED(CGameInstance::Get().Add_GameObject(iLevelIndex, strLayerTag,
            L"PropInst_" + to_wstring(m_iGroupIndex++), pInstance)))
            return E_FAIL;
    }
    return S_OK;
}

void CLevel::Process_Collision(const vector<shared_ptr<class CGameObject>>& vecObjects)
{
    for (auto& DstObject : vecObjects)
    {
        for (auto& SrcObject : vecObjects)
        {
            if (nullptr == DstObject || nullptr == SrcObject            // nullptr 검사
                || DstObject == SrcObject                               // 같은 오브젝트 검사
                || DstObject->Is_Dead() || SrcObject->Is_Dead()         // 죽은 오브젝트 검사
                || !DstObject->Is_Active() || !SrcObject->Is_Active())  // 바활성화 오브젝트 검사
                continue;
            
            vector<shared_ptr<CCollider>> DstColliders;
            DstObject->Get_Components(DstColliders);

            vector<shared_ptr<CCollider>> SrcColliders;
            SrcObject->Get_Components(SrcColliders);

            for (auto& DstCollider : DstColliders)
            {
                for (auto& SrcCollider : SrcColliders)
                {
                    if (DstCollider->Get_Active() && SrcCollider->Get_Active())
                        CGameInstance::Get().Collision(DstCollider, SrcCollider);
                }
            }


        }
    }
}

void CLevel::Process_Collision(const map<const wstring_t, shared_ptr<class CGameObject>>& vecDstObjects, const map<const wstring_t, shared_ptr<class CGameObject>>& vecSrcObjects)
{
    for (auto& [DstName, DstObject]: vecDstObjects)
    {
        for (auto& [Srcname, SrcObject] : vecSrcObjects)
        {
            if (nullptr == DstObject || nullptr == SrcObject            // nullptr 검사
                || DstObject == SrcObject                               // 같은 오브젝트 검사
                || DstObject->Is_Dead() || SrcObject->Is_Dead()         // 죽은 오브젝트 검사
                || !DstObject->Is_Active() || !SrcObject->Is_Active())  // 바활성화 오브젝트 검사
                continue;

            vector<shared_ptr<CCollider>> DstColliders;
            DstObject->Get_Components(DstColliders);

            vector<shared_ptr<CCollider>> SrcColliders;
            SrcObject->Get_Components(SrcColliders);

            for (auto& DstCollider : DstColliders)
            {
                for (auto& SrcCollider : SrcColliders)
                {
                    if (DstCollider->Get_Active() && SrcCollider->Get_Active())
                        CGameInstance::Get().Collision(DstCollider, SrcCollider);
                }
            }
        }
    }
}

HRESULT CLevel::Spawn_StaticProp(const MAPFILE_ENTRY& Entry, uint32_t iLevelIndex,
    const wstring_t& strLayerTag, const wstring_t& strObjTag)
{
    CStaticProp::STATICPROP_DESC Desc = {};
    Desc.strPrototypeTag = CStaticProp::s_pPrototypeTag;
    Desc.vPosition = Entry.vPosition;
    Desc.vQuaternion = Entry.vQuaternion;
    Desc.vScale = Entry.vScale;
    Desc.strModelPath = Entry.strModelPath;
    Desc.iLevelIndex = iLevelIndex;
    Desc.bEditorMode = false;

    return CGameInstance::Get().Add_GameObject(iLevelIndex, CStaticProp::s_pPrototypeTag,
        iLevelIndex, strLayerTag, strObjTag, &Desc);
}