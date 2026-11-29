#pragma once
#include "GameObject.h"
NS_BEGIN(Engine)
class ENGINE_DLL CStaticProp_Instance :public CGameObject
{
public:
    typedef struct tagStaticPropInstanceDesc : public GAMEOBJECT_DESC
    {
        uint32_t           iLevelIndex = {};   // 모델 원형을 찾을 레벨
        wstring_t          strModelPath = {};   // 정규화된 경로 = 모델 원형 태그
        vector<float4x4_t> WorldMats;          // 인스턴스마다 월드 행렬
    }STATICPROP_INSTANCE_DESC;

private:
    CStaticProp_Instance(ComPtr<ID3D11Device>pDevice, ComPtr<ID3D11DeviceContext>pContext);
public:
    ~CStaticProp_Instance() = default;

public:
    virtual HRESULT Initialize_Prototype() override;
    virtual HRESULT Initialize(void* pArg) override;
    virtual void    Late_Update(f32_t fDeltaTime) override;
    virtual HRESULT Render() override;

    uint32_t        Get_NumInstances() const { return static_cast<uint32_t>(m_WorldMats.size()); }

private:
    HRESULT Ready_Components(uint32_t iLevelIndex, const wstring_t& strModelPath);
    HRESULT Ready_InstanceBuffer();
    void    Cull_Instances();

private:
    shared_ptr<CModel>          m_pModelCom;
    shared_ptr<CVertexShader>   m_pVS;
    shared_ptr<CPixelShader>    m_pPS;

    vector<float4x4_t>          m_WorldMats;
    ComPtr<ID3D11Buffer>        m_pInstanceVB;
    uint32_t                    m_iVisibleCnt = {};

public:
    // 원형 없이 바로 사본을 만든다.
    static shared_ptr<CStaticProp_Instance> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext, STATICPROP_INSTANCE_DESC& Desc);
    virtual shared_ptr<CPrototype> Clone(void* pArg)override; //사용하지 않음
};

NS_END