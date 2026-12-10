#pragma once
#include "MapObject.h"
NS_BEGIN(Engine)
class ENGINE_DLL CStaticProp : public CMapObject
{
public:
    static constexpr const wchar_t* s_pPrototypeTag = L"Prototype_GameObject_StaticProp";
public:
    typedef struct tagStaticPropDesc : public MAPOBJECT_DESC
    {

    }STATICPROP_DESC;
private:
    CStaticProp(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
public:
    ~CStaticProp() = default;
public:
    virtual HRESULT Initialize_Prototype() override;
    virtual HRESULT Initialize(void* pArg) override;
    virtual	void	Priority_Update(f32_t fDeltaTime) override;
    virtual	void	Update(f32_t fDeltaTime) override;
    virtual	void	Late_Update(f32_t fDeltaTime) override;
    virtual HRESULT	Render() override;

    HRESULT Change_Model(const wstring_t& strModelPath);

private:
    shared_ptr<CModel>              m_pModelCom;
    shared_ptr<CVertexShader>       m_pVS;
    shared_ptr<CVertexShader>       m_pVSAnim;
    shared_ptr<CPixelShader>        m_pPS;

private:
    HRESULT Ready_Model();
    HRESULT Ready_Components();
    
    HRESULT Ready_ConstantBuffer();
    HRESULT Update_ConstantBuffer(const matrix_t& matWorld);

    HRESULT Bind_Shader(shared_ptr<CVertexShader> pVS, shared_ptr<CPixelShader> pPS);
    HRESULT Bind_ShaderResources(const matrix_t& matWorld);

    HRESULT Render_Mesh(const XMMATRIX& matWorld, shared_ptr<CPixelShader> pPS = nullptr);

public:
    static shared_ptr<CStaticProp> Create(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
    virtual shared_ptr<CPrototype> Clone(void* pArg) override;
};
NS_END