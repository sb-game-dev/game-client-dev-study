#include "GameInstance.h"
#include "RenderState_Manager.h"

CGameInstance::CGameInstance()
{
}

HRESULT CGameInstance::Initialize_Engine(const ENGINE_DESC& EngineDesc, _Out_ ComPtr<ID3D11Device>& pDevice, _Out_ ComPtr<ID3D11DeviceContext>& pContext)
{
	m_pGraphic_Device = CGraphic_Device::Create(EngineDesc.hWnd, EngineDesc.eWinMode, EngineDesc.iWinSizeX, EngineDesc.iWinSizeY, pDevice, pContext);
	if (nullptr == m_pGraphic_Device)
		return E_FAIL;

	m_vViewportSize = m_pGraphic_Device->Compute_ViewportSize();

	m_pInput_Device = CInput_Device::Create(EngineDesc.hInstance, EngineDesc.hWnd);
	if (nullptr == m_pInput_Device)
		return E_FAIL;

	m_pTimer_Manager = CTimer_Manager::Create();
	if (nullptr == m_pTimer_Manager)
		return E_FAIL;

	m_pLevel_Manager = CLevel_Manager::Create();
	if (nullptr == m_pLevel_Manager)
		return E_FAIL;

	m_pPrototype_Manager = CPrototype_Manager::Create(EngineDesc.iNumLevels);
	if (nullptr == m_pPrototype_Manager)
		return E_FAIL;

	m_pObject_Manager = CObject_Manager::Create(EngineDesc.iNumLevels);
	if (nullptr == m_pObject_Manager)
		return E_FAIL;

	m_pTarget_Manager = CTarget_Manager::Create(pDevice, pContext);
	if (nullptr == m_pTarget_Manager)
		return E_FAIL;

	m_pRenderer = CRenderer::Create(pDevice, pContext);
	if (nullptr == m_pRenderer)
		return E_FAIL;

	m_pPipeLine = CPipeLine::Create(pDevice, pContext);
	if (nullptr == m_pPipeLine)
		return E_FAIL;

	m_pSampler_Manager = CSampler_Manager::Create(pDevice, pContext);
	if (nullptr == m_pSampler_Manager)
		return E_FAIL;

	m_pLight_Manager = CLight_Manager::Create(pDevice, pContext);
	if (nullptr == m_pLight_Manager)
		return E_FAIL;

	m_pRenderState_Manager = CRenderState_Manager::Create(pDevice, pContext);
	if (nullptr == m_pRenderState_Manager)
		return E_FAIL;

	m_pFont_Manager = CFont_Manager::Create(pDevice, pContext);
	if (nullptr == m_pFont_Manager)
		return E_FAIL;



	return S_OK;
}

f32_t CGameInstance::Random(f32_t fMin, f32_t fMax)
{
	return fMin + (static_cast<f32_t>(rand()) / RAND_MAX) * (fMax - fMin);	
}

HRESULT CGameInstance::Clear_BackBuffer_View(const float4_t* pClearColor)
{
	return m_pGraphic_Device->Clear_BackBuffer_View(pClearColor);
}

HRESULT CGameInstance::Clear_DepthStencil_View()
{
	return m_pGraphic_Device->Clear_DepthStencil_View();
}

HRESULT CGameInstance::Clear_Resources(int32_t iClearLevelIndex)
{
	/* 매니져의 iClearLevelIndex용 자원들을 정리해준다. */
	m_pObject_Manager->Clear(iClearLevelIndex);
	m_pPrototype_Manager->Clear(iClearLevelIndex);

	

	return S_OK;
}

void CGameInstance::Update_Engine(f32_t fTimeDelta)
{
	m_vViewportSize = m_pGraphic_Device->Compute_ViewportSize();

	m_pInput_Device->Update();

	m_pObject_Manager->Priority_Update(fTimeDelta);

	/* 이전에 이용할 View, Proj에 대한 셋팅을 끝낸다. */
	m_pPipeLine->Update();

	m_pObject_Manager->Update(fTimeDelta);
	m_pObject_Manager->Late_Update(fTimeDelta);

	m_pLevel_Manager->Update(fTimeDelta);
}

HRESULT CGameInstance::Draw()
{

	m_pRenderer->Draw();

	m_pLevel_Manager->Render();

	return S_OK;
}

HRESULT CGameInstance::Present()
{
	return m_pGraphic_Device->Present();
}

#pragma region INPUT_DEVICE

int8_t CGameInstance::Get_DIKeyState(uint8_t byKeyID)
{
	return m_pInput_Device->Get_DIKeyState(byKeyID);
}

int8_t CGameInstance::Get_DIMouseState(DIMK eMouse)
{
	return m_pInput_Device->Get_DIMouseState(eMouse);
}

int32_t CGameInstance::Get_DIMouseMove(DIMM eMouseState)
{
	return m_pInput_Device->Get_DIMouseMove(eMouseState);
}

#pragma endregion

#pragma region LEVEL_MANAGER

HRESULT CGameInstance::Change_Level(int32_t iNewLevelIndex, shared_ptr<CLevel> pNewLevel)
{
	return m_pLevel_Manager->Change_Level(iNewLevelIndex, pNewLevel);
}

#pragma endregion

#pragma region TIMER_MANAGER


f32_t CGameInstance::Get_TimeDelta(const wstring_t& strTimerTag)
{
	return m_pTimer_Manager->Get_TimeDelta(strTimerTag);
}

HRESULT CGameInstance::Add_Timer(const wstring_t& strTimerTag)
{
	return m_pTimer_Manager->Add_Timer(strTimerTag);
}

void CGameInstance::Update_TimeDelta(const wstring_t& strTimerTag)
{
	m_pTimer_Manager->Update_TimeDelta(strTimerTag);
}
#pragma endregion

#pragma region PROTOTYPE_MANAGER
HRESULT CGameInstance::Add_Prototype(uint32_t iLevelIndex, const wstring_t& strPrototypeTag, shared_ptr<CPrototype> pPrototype)
{
	return m_pPrototype_Manager->Add_Prototype(iLevelIndex, strPrototypeTag, pPrototype);
}

shared_ptr<CPrototype> CGameInstance::Clone_Prototype(uint32_t iLevelIndex, const wstring_t& strPrototypeTag, void* pArg)
{
	return m_pPrototype_Manager->Clone_Prototype(iLevelIndex, strPrototypeTag, pArg);
}

#pragma endregion

#pragma region OBEJCT_MANAGER

HRESULT CGameInstance::Add_GameObject(uint32_t iPrototypeLevelIndex, const wstring_t& strPrototypeTag, uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, void* pArg)
{
	return m_pObject_Manager->Add_GameObject(iPrototypeLevelIndex, strPrototypeTag, iLayerLevelIndex, strLayerTag, pArg);
}

shared_ptr<class CComponent> CGameInstance::Get_Component(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, const wstring_t& strComponentTag, uint32_t iIndex)
{
	return m_pObject_Manager->Get_Component(iLayerLevelIndex, strLayerTag, strComponentTag, iIndex);
}

shared_ptr<class CComponent> CGameInstance::Get_Component(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, const wstring_t& strPartTag, const wstring_t& strComponentTag, uint32_t iIndex)
{
	return m_pObject_Manager->Get_Component(iLayerLevelIndex, strLayerTag, strPartTag, strComponentTag, iIndex);
}


#pragma endregion

#pragma region RENDERER

HRESULT CGameInstance::Add_RenderGroup(RENDERGROUP eGroupID, shared_ptr<class CGameObject> pRenderObject)
{
	return m_pRenderer->Add_RenderGroup(eGroupID, pRenderObject);
}

void CGameInstance::Set_Perspective_Transform(D3DTS eState, fmatrix_t TransformMatrix)
{
	m_pPipeLine->Set_Perspective_Transform(eState, TransformMatrix);
}

void CGameInstance::Set_Ortho_Transform(D3DTS eState, fmatrix_t TransformMatrix)
{
	m_pPipeLine->Set_Ortho_Transform(eState, TransformMatrix);
}

matrix_t CGameInstance::Get_Perspective_Transform(D3DTS eState) const
{
	return m_pPipeLine->Get_Perspective_Transform(eState);
}

matrix_t CGameInstance::Get_Ortho_Transform(D3DTS eState) const
{
	return m_pPipeLine->Get_Ortho_Transform(eState);
}

matrix_t CGameInstance::Get_Perspective_Transform_Inverse(D3DTS eState) const
{
	return m_pPipeLine->Get_Perspective_Transform_Inverse(eState);
}

matrix_t CGameInstance::Get_Ortho_Transform_Inverse(D3DTS eState) const
{
	return m_pPipeLine->Get_Ortho_Transform_Inverse(eState);
}

vector_t CGameInstance::Get_CamPosition() const
{
	return m_pPipeLine->Get_CamPosition();
}

HRESULT CGameInstance::Bind_PipeLine_Vertex_ShaderResource(uint32_t iSlot)
{
	return m_pPipeLine->Bind_Vertex_ShaderResource(iSlot);
}

HRESULT CGameInstance::Bind_PipeLine_Geometry_ShaderResource(uint32_t iSlot)
{
	return m_pPipeLine->Bind_Geometry_ShaderResource(iSlot);
}

HRESULT CGameInstance::Bind_PipeLine_Pixel_ShaderResource(uint32_t iSlot)
{
	return m_pPipeLine->Bind_Pixel_ShaderResource(iSlot);
}

HRESULT CGameInstance::Add_Sampler(const wstring_t& strSamplerTag, const D3D11_SAMPLER_DESC& SamplerDesc)
{
	return m_pSampler_Manager->Add_Sampler(strSamplerTag, SamplerDesc);
}

HRESULT CGameInstance::Bind_Sampler_Pixel_Shader(const wstring_t& strSamplerTag, uint32_t iSlot)
{
	return m_pSampler_Manager->Bind_Sampler_Pixel_Shader(strSamplerTag, iSlot);
}
#pragma endregion

#pragma region LIGHT_MANAGER
HRESULT CGameInstance::Add_Light(LIGHT eType, const LIGHT_DESC& LightDesc)
{
	return m_pLight_Manager->Add_Light(eType, LightDesc);
}

HRESULT CGameInstance::Bind_Light_Pixel_ShaderResource(uint32_t iIndex, uint32_t iSlot)
{
	return m_pLight_Manager->Bind_Pixel_ShaderResource(iIndex, iSlot);
}
#pragma endregion

#pragma region RENDERSTATE_MANAGER
HRESULT CGameInstance::Add_RasterizerState(const wstring_t& strRSTag, const D3D11_RASTERIZER_DESC& RSDesc)
{
	return m_pRenderState_Manager->Add_RasterizerState(strRSTag, RSDesc);
}

HRESULT CGameInstance::Add_DepthStencilState(const wstring_t& strDSSTag, const D3D11_DEPTH_STENCIL_DESC& DSSDesc)
{
	return m_pRenderState_Manager->Add_DepthStencilState(strDSSTag, DSSDesc);
}

HRESULT CGameInstance::Add_BlendState(const wstring_t& strBSTag, const D3D11_BLEND_DESC& BSDesc)
{
	return m_pRenderState_Manager->Add_BlendState(strBSTag, BSDesc);
}


HRESULT CGameInstance::Bind_RasterizerState(const wstring_t& strRSTag)
{
	return m_pRenderState_Manager->Bind_RasterizerState(strRSTag);
}

HRESULT CGameInstance::Bind_DepthStencilState(const wstring_t& strDSSTag)
{
	return m_pRenderState_Manager->Bind_DepthStencilState(strDSSTag);
}

HRESULT CGameInstance::Bind_BlendState(const wstring_t& strBSTag, const float4_t* pBlendFactor)
{
	return m_pRenderState_Manager->Bind_BlendState(strBSTag, pBlendFactor);
}

#pragma endregion

#pragma region FONT_MANAGER

HRESULT CGameInstance::Add_Font(const wstring_t& strFontTag, const tchar_t* pFontFilePath)
{
	return m_pFont_Manager->Add_Font(strFontTag, pFontFilePath);
}

void CGameInstance::Draw_Font(const wstring_t& strFontTag, const tchar_t* pText, fvector_t vPosition, fvector_t vColor)
{
	return m_pFont_Manager->Draw_Font(strFontTag, pText, vPosition, vColor);
}
#pragma endregion

#pragma region TARGET_MANAGER
HRESULT CGameInstance::Add_RenderTarget(const wstring_t& strTargetTag, uint32_t iWidth, uint32_t iHeight, DXGI_FORMAT ePixelFormat, const float4_t& vClearColor)
{
	return m_pTarget_Manager->Add_RenderTarget(strTargetTag, iWidth, iHeight,ePixelFormat, vClearColor);
}

HRESULT CGameInstance::Add_MRT(const wstring_t& strMRTTag, const wstring_t& strTargetTag)
{
	return m_pTarget_Manager->Add_MRT(strMRTTag, strTargetTag);
}

HRESULT CGameInstance::Begin_MRT(const wstring_t& strMRTTag)
{
	return m_pTarget_Manager->Begin_MRT(strMRTTag);
}

HRESULT CGameInstance::End_MRT()
{
	return m_pTarget_Manager->End_MRT();
}


#ifdef _DEBUG
HRESULT CGameInstance::Ready_RT_Debug(const wstring_t& strTargetTag, f32_t fX, f32_t fY, f32_t fSizeX, f32_t fSizeY)
{
	return m_pTarget_Manager->Ready_Debug(strTargetTag, fX, fY, fSizeX, fSizeY);
}
HRESULT CGameInstance::Render_RT_Debug(const wstring_t& strMRTTag, shared_ptr<CVIBuffer_Rect> pVIBuffer)
{
	return m_pTarget_Manager->Render_Debug(strMRTTag, pVIBuffer);
}
#endif

#pragma endregion

void CGameInstance::Release_Engine()
{
	m_pTarget_Manager.reset();
	m_pFont_Manager.reset();
	m_pRenderState_Manager.reset();
	m_pLight_Manager.reset();
	m_pSampler_Manager.reset();
	m_pPipeLine.reset();
	m_pRenderer.reset();
	m_pObject_Manager.reset();
	m_pPrototype_Manager.reset();
	m_pLevel_Manager.reset();
	m_pTimer_Manager.reset();
	m_pGraphic_Device.reset();
}
