#include "GameInstance.h"
#include "Camera.h"
CGameInstance::CGameInstance()
{
}

HRESULT CGameInstance::Initialize_Engine(const ENGINE_DESC& EngineDesc, _Out_ ComPtr<ID3D11Device>& pDevice, _Out_ ComPtr<ID3D11DeviceContext>& pContext)
{
	m_hWND = EngineDesc.hWnd;
	m_pGraphic_Device = CGraphic_Device::Create(EngineDesc.hWnd, EngineDesc.eWinMode, EngineDesc.iWinSizeX, EngineDesc.iWinSizeY, pDevice, pContext);
	if (m_pGraphic_Device == nullptr)
		return E_FAIL;

	m_pTimer_Manager = CTimer_Manager::Create();
	if (m_pTimer_Manager == nullptr)
		return E_FAIL;

	m_pLevel_Manager = CLevel_Manager::Create();
	if (m_pLevel_Manager == nullptr)
		return E_FAIL;

	m_pPrototype_Manager = CPrototype_Manager::Create(EngineDesc.iNumLevels);
	if (m_pPrototype_Manager == nullptr)
		return E_FAIL;

	m_pObject_Manager = CObject_Manager::Create(EngineDesc.iNumLevels);
	if (m_pObject_Manager == nullptr)
		return E_FAIL;

	m_pCamera_Manager = CCamera_Manager::Create();
	if (m_pCamera_Manager == nullptr)
		return E_FAIL;

	m_pLight_Manager = CLight_Manager::Create();
	if (m_pLight_Manager == nullptr)
		return E_FAIL;

	m_pRenderer = CRenderer::Create(pDevice, pContext, EngineDesc.iWinSizeX, EngineDesc.iWinSizeY);
	if (m_pRenderer == nullptr)
		return E_FAIL;

	m_pInput_Device = CInput_Device::Create(EngineDesc.hInstance, EngineDesc.hWnd);
	if (nullptr == m_pInput_Device)
		return E_FAIL;

	m_pPipeLine = CPipeLine::Create(pDevice, pContext);
	if (nullptr == m_pPipeLine)
		return E_FAIL;

	m_pSampler_Manager = CSampler_Manager::Create(pDevice, pContext);
	if (nullptr == m_pSampler_Manager)
		return E_FAIL;

	m_pCollision_Manager = CCollision_Manager::Create();
	if (nullptr == m_pCollision_Manager)
		return E_FAIL;

	m_pRenderState_Manager = CRenderState_Manager::Create(pDevice, pContext);
	if (nullptr == m_pRenderState_Manager)
		return E_FAIL;

	m_pFont_Manager = CFontManager::Create(pDevice, pContext);
	if (nullptr == m_pFont_Manager)
		return E_FAIL;
	
	m_vViewportSize = m_pGraphic_Device->Compute_ViewportSize();
	return S_OK;
}

f32_t CGameInstance::Random(f32_t fMin, f32_t fMax)
{
	return fMin + static_cast<f32_t>(rand()) / RAND_MAX * (fMax - fMin);
}

HRESULT CGameInstance::Clear_BackBuffer_View(const float4_t* pClearColor)
{
	return m_pGraphic_Device->Clear_BackBuffer_View(pClearColor);
}
HRESULT CGameInstance::Clear_DepthStencil_View()
{
	return m_pGraphic_Device->Clear_DepthStencil_View();
}

HRESULT CGameInstance::Clear_Resources(int32_t iCurrentLevel)
{
	m_pPrototype_Manager->Clear(iCurrentLevel);
	m_pObject_Manager->Clear(iCurrentLevel);
	return S_OK;
}

void CGameInstance::Update_Engine(f32_t fDeltaTime)
{
	m_vViewportSize = m_pGraphic_Device->Compute_ViewportSize();
	m_pInput_Device->Update();

	m_pObject_Manager->Priority_Update(fDeltaTime);
	m_pLight_Manager->Priority_Update(fDeltaTime);

	m_pObject_Manager->Update(fDeltaTime);
	m_pLight_Manager->Update(fDeltaTime);

	m_pObject_Manager->Late_Update(fDeltaTime);
	m_pLight_Manager->Late_Update(fDeltaTime);

	m_pLevel_Manager->Update(fDeltaTime);
}

HRESULT CGameInstance::Draw()
{	
	m_pRenderer->Render_GameObject();

	if (FAILED(m_pLevel_Manager->Render()))
		return E_FAIL;

	return S_OK;
}

HRESULT CGameInstance::Present()
{
	return m_pGraphic_Device->Present();
}

#pragma region LEVEL_MANAGER

HRESULT CGameInstance::Change_Level(int32_t iNewLevelIndex, shared_ptr<CLevel> pNewLevel)
{
	return m_pLevel_Manager->Change_Level(iNewLevelIndex, pNewLevel);
}

int32_t CGameInstance::Get_CurrentLevelIndex()
{
	return m_pLevel_Manager->Get_CurrentLevelIndex();
}

void CGameInstance::ReserveChangeLevel(int32_t iNextLevelIndex, shared_ptr<CLevel> pNextLevel)
{
	return m_pLevel_Manager->ReserveChangeLevel(iNextLevelIndex, pNextLevel);
}

#pragma endregion

#pragma region TIMER_MANAGER

f32_t CGameInstance::Get_TimeDelta(const wstring_t& strTimerTag)
{
	return m_pTimer_Manager->Get_TimeDelta(strTimerTag);
}

HRESULT CGameInstance::Add_Timer(const wstring_t& strTimerTag)
{
	if (FAILED(m_pTimer_Manager->Add_Timer(strTimerTag)))
		return E_FAIL;
	return S_OK;
}
void CGameInstance::Update_TimeDelta(const wstring_t& strTimerTag)
{
	m_pTimer_Manager->Update_TimeDelta(strTimerTag);
}

#pragma endregion

#pragma region PROTOTYPE_MANAGER

HRESULT CGameInstance::Add_Prototype(uint32_t iLevelIndex, const wstring_t& strPrototypeTag, shared_ptr<CPrototype> pPrototype)
{
	if (FAILED(m_pPrototype_Manager->Add_Prototype(iLevelIndex, strPrototypeTag, pPrototype)))
		return E_FAIL;
	return S_OK;
}
shared_ptr<CPrototype> CGameInstance::Clone_Prototype(uint32_t iLevelIndex, const wstring_t& strPrototypeTag, void* pArg)
{
	return m_pPrototype_Manager->Clone_Prototype(iLevelIndex, strPrototypeTag, pArg);
}

bool_t CGameInstance::Has_Prototype(uint32_t iLevelIndex, const wstring_t& strPrototypeTag)
{
	return m_pPrototype_Manager->Has_Prototype(iLevelIndex, strPrototypeTag);
}

vector<wstring_t> CGameInstance::Get_ModelTags(uint32_t iLevelIndex)
{
	return m_pPrototype_Manager->Get_ModelTags(iLevelIndex);
}

#pragma endregion

#pragma region OBJECT_MANAGER

HRESULT CGameInstance::Add_GameObject(uint32_t iPrototypeLevelIndex, const wstring_t& strPrototypeTag, uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, const wstring_t& strGameObjectTag, void* pArg)
{
	if (FAILED(m_pObject_Manager->Add_GameObject(iPrototypeLevelIndex, strPrototypeTag, iLayerLevelIndex, strLayerTag, strGameObjectTag, pArg)))
		return E_FAIL;
	return S_OK;
}

HRESULT CGameInstance::Add_GameObject(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, const wstring_t& strGameObjectTag, shared_ptr<CGameObject> pGameObject)
{
	return m_pObject_Manager->Add_GameObject(iLayerLevelIndex, strLayerTag, strGameObjectTag, pGameObject);
}

shared_ptr<CGameObject> CGameInstance::Find_GameObject(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, const wstring_t& strGameObjectTag)
{
	return m_pObject_Manager->Find_GameObject(iLayerLevelIndex,strLayerTag,strGameObjectTag);
}

const map<const wstring_t, shared_ptr<CGameObject>>* CGameInstance::Get_GameObjects(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag)
{
	return m_pObject_Manager->Get_GameObjects(iLayerLevelIndex,strLayerTag);
}

void CGameInstance::Set_LayerActive(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, bool_t bActive)
{
	m_pObject_Manager->Set_LayerActive(iLayerLevelIndex, strLayerTag, bActive);
}

void CGameInstance::Get_PartObjects(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, const wstring_t& strPartObjectTag, vector<shared_ptr<CGameObject>>& OutParts)
{
	m_pObject_Manager->Get_PartObjects(iLayerLevelIndex, strLayerTag, strPartObjectTag, OutParts);
}

#pragma endregion

#pragma region CAMERA_MANAGER
void CGameInstance::Add_Camera(CAMERA eCameraID, shared_ptr<CCamera> pCamera)
{
	m_pCamera_Manager->Add_Camera(eCameraID, pCamera);
}
void CGameInstance::Set_MainCamera(CAMERA eCameraID)
{
	m_pCamera_Manager->Set_MainCamera(eCameraID);
}
CAMERA CGameInstance::Get_MainCameraID()
{
	return m_pCamera_Manager->Get_MainCameraID();
}
shared_ptr<CCamera> CGameInstance::Get_MainCamera()
{
	return m_pCamera_Manager->Get_MainCamera();
}
#pragma endregion

#pragma region LIGHT_MANGER
void CGameInstance::AddLight(const wstring_t& strLightTag, shared_ptr<CLight> pLight)
{
	m_pLight_Manager->AddLight(strLightTag, pLight);
}
shared_ptr<CLight> CGameInstance::Find_Light(const wstring_t& strLightTag)
{
	return m_pLight_Manager->Find_Light(strLightTag);
}

#pragma endregion

#pragma region RENDERER
void CGameInstance::Add_RenderGroup(RENDERID eRenderID, shared_ptr<CGameObject> pGameObject)
{
	m_pRenderer->Add_RenderGroup(eRenderID, pGameObject);
}
void CGameInstance::Set_DrawToBackBuffer(bool_t bDraw)
{
	m_pRenderer->Set_DrawToBackBuffer(bDraw);
}
ID3D11ShaderResourceView* CGameInstance::Get_SceneSRV() const
{
	return m_pRenderer->Get_SceneSRV();
}
void CGameInstance::SetBlurUse(bool_t bUseBlur)
{
	m_pRenderer->SetBlurUse(bUseBlur);
}
void CGameInstance::Set_Mirror(shared_ptr<CGameObject> pMirror)
{
	m_pRenderer->Set_Mirror(pMirror);
}

void CGameInstance::AddBlurField(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight)
{
	m_pRenderer->AddBlurField(fLeft, fTop, fWidth, fHeight);
}

#pragma endregion

#pragma region INPUTDEVICE
int8_t CGameInstance::Get_DIKeyState(uint8_t byKeyID)
{
	return m_pInput_Device->Get_DIKeyState(byKeyID);
}
int8_t CGameInstance::Get_DIMouseState(DIM eMouse)
{
	return m_pInput_Device->Get_DIMouseState(eMouse);
}
int32_t CGameInstance::Get_DIMouseMove(DIMM eMouseState)
{
	return m_pInput_Device->Get_DIMouseMove(eMouseState);
}
bool_t CGameInstance::Key_Down(uint8_t byKey)
{
	return m_pInput_Device->Key_Down(byKey);
}
bool_t CGameInstance::Key_Up(uint8_t byKey)
{
	return m_pInput_Device->Key_Up(byKey);
}
bool_t CGameInstance::Key_Pressing(uint8_t byKey)
{
	return m_pInput_Device->Key_Pressing(byKey);
}
bool_t CGameInstance::Mouse_Down(DIM eMouse)
{
	return m_pInput_Device->Mouse_Down(eMouse);
}
bool_t CGameInstance::Mouse_Up(DIM eMouse)
{
	return m_pInput_Device->Mouse_Up(eMouse);
}
bool_t CGameInstance::Mouse_Pressing(DIM eMouse)
{
	return m_pInput_Device->Mouse_Pressing(eMouse);
}
POINT CGameInstance::Get_MousePos()
{
	return m_pInput_Device->Get_MousePos();
}

#pragma endregion


#pragma region PIPELINE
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

HRESULT CGameInstance::Bind_PipeLine_Pixel_ShaderResource(uint32_t iSlot)
{
	return m_pPipeLine->Bind_Pixel_ShaderResource(iSlot);
}

HRESULT CGameInstance::Bind_PipeLine_Geometry_ShaderResource(uint32_t iSlot)
{
	return m_pPipeLine->Bind_Geometry_ShaderResource(iSlot);
}

BoundingFrustum CGameInstance::Get_CamFrustum()
{
	auto pCam = CGameInstance::Get().Get_MainCamera();
	const matrix_t matInvView = CGameInstance::Get().Get_Perspective_Transform_Inverse(D3DTS::VIEW);

	// 절두체: 뷰 공간 -> 월드
	BoundingFrustum tWorldFrustum;
	pCam->Get_ViewFrustum().Transform(tWorldFrustum, matInvView);
	return tWorldFrustum;
}

#pragma endregion

#pragma region SAMPLER_MANAGER
HRESULT CGameInstance::Add_Sampler(const wstring_t& strSamplerTag, const D3D11_SAMPLER_DESC& SamplerDesc)
{
	return m_pSampler_Manager->Add_Sampler(strSamplerTag, SamplerDesc);
}

HRESULT CGameInstance::Bind_Sampler_Pixel_Shader(const wstring_t& strSamplerTag, uint32_t iSlot)
{
	return m_pSampler_Manager->Bind_Sampler_Pixel_Shader(strSamplerTag, iSlot);
}
#pragma endregion

#pragma region COLLISION_MANAGER
void CGameInstance::Collision(shared_ptr<class CCollider> pDstCollider, shared_ptr<class CCollider> pSrcCollider)
{
	m_pCollision_Manager->Collision(pDstCollider, pSrcCollider);
}
#pragma endregion

#pragma region RENDERSTATE_MANAGER
HRESULT CGameInstance::Add_RasterizerState(const wstring_t& strRSTag, const D3D11_RASTERIZER_DESC& RSDesc)
{
	return m_pRenderState_Manager->Add_RasterizerState(strRSTag,RSDesc);
}
HRESULT CGameInstance::Bind_RasterizerState(const wstring_t& strRSTag)
{
	return m_pRenderState_Manager->Bind_RasterizerState(strRSTag);
}
HRESULT CGameInstance::Add_DepthStencilState(const wstring_t& strDSSTag, const D3D11_DEPTH_STENCIL_DESC& DSSDesc)
{
	return m_pRenderState_Manager->Add_DepthStencilState(strDSSTag, DSSDesc);
}
HRESULT CGameInstance::Bind_DepthStencilState(const wstring_t& strDSSTag, uint32_t StencilRef)
{
	return m_pRenderState_Manager->Bind_DepthStencilState(strDSSTag, StencilRef);
}
HRESULT CGameInstance::Add_BlendState(const wstring_t& strBlendTag, const D3D11_BLEND_DESC& BlendDesc)
{
	return m_pRenderState_Manager->Add_BlendState(strBlendTag, BlendDesc);
}
HRESULT CGameInstance::Bind_BlendState(const wstring_t& strBlendTag, f32_t* pBlendFactor, uint32_t SampleMask)
{
	return m_pRenderState_Manager->Bind_BlendState(strBlendTag, pBlendFactor, SampleMask);
}
HRESULT CGameInstance::Add_Font(const wstring_t& strFontTag, const tchar_t* pFontFilePath)
{
	return m_pFont_Manager->Add_Font(strFontTag,pFontFilePath);
}
void CGameInstance::Draw_Font(const wstring_t& strFontTag, const tchar_t* pText, fvector_t vPosition, fvector_t vColor)
{
	m_pFont_Manager->Draw_Font(strFontTag, pText, vPosition, vColor);
}
float2_t CGameInstance::Measure_Font(const wstring_t& strFontTag, const tchar_t* pText)
{
	return m_pFont_Manager->Measure_Font(strFontTag, pText);
}
float4_t CGameInstance::Measure_FontBounds(const wstring_t& strFontTag, const tchar_t* pText)
{
	return m_pFont_Manager->Measure_FontBounds(strFontTag, pText);
}
#pragma endregion



void CGameInstance::Release_Engine()
{
	m_pFont_Manager.reset();
	m_pRenderState_Manager.reset();
	m_pCollision_Manager.reset();
	m_pSampler_Manager.reset();
	m_pPipeLine.reset();
	m_pInput_Device.reset();
	m_pLevel_Manager.reset();
	m_pRenderer.reset();
	m_pLight_Manager.reset();
	m_pCamera_Manager.reset();
	m_pObject_Manager.reset();
	m_pPrototype_Manager.reset();
	m_pTimer_Manager.reset();
	m_pGraphic_Device.reset();
}


