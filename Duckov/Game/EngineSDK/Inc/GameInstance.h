#pragma once
#include "Engine_Defines.h"
#include "Timer_Manager.h"
#include "Graphic_Device.h"
#include "Level_Manager.h"
#include "Prototype_Manager.h"
#include "Object_Manager.h"
#include "Camera_Manager.h"
#include "Light_Manager.h"
#include "Input_Device.h"
#include "Renderer.h"
#include "Transform.h"
#include "Texture.h"
#include "Pipeline.h"
#include "Sampler_Manager.h"
#include "RenderState_Manager.h"
#include "Navigation.h"
#include "Cell.h"

// 버퍼
#include "VIBuffer_Rect.h"
#include "VIBuffer_Cube.h"
#include "VIBuffer_SkyBox.h"
#include "VIBuffer_Pyramid.h"
#include "VIBuffer_Terrain.h"

// 상수 버퍼
#include "ConstantBuffer.h"

// 셰이더
#include "VertexShader.h"
#include "PixelShader.h"
#include "ComputeShader.h"

// 모델
#include "Model.h"

// Collider
#include "Cube_Collider.h"
#include "Collision_Manager.h"

// FontManager
#include "FontManager.h"

/*
1. 엔진의 기능을 클라이언트에 보여주는 객체.
2. 엔진에 정의되어있는 다양한 기능을 하는 객체를 모아서 보관한다.
3. 엔진의 업데이트와 렌더를 담당한다.
*/
NS_BEGIN(Engine)
class ENGINE_DLL CGameInstance final
{
	DECLARE_SINGLETON(CGameInstance)

private:
	CGameInstance();

public:
	~CGameInstance() = default;

public:/* 엔진의 초기화과정 : 여러 메니져를 미리 할당하여 사용 할 준비를 한다*/
	HRESULT			Initialize_Engine(const ENGINE_DESC& EngineDesc, 
									  _Out_ ComPtr<ID3D11Device>& pDevice, 
									  _Out_ ComPtr<ID3D11DeviceContext>& pContext);

public:
	f32_t			Random(f32_t fMin, f32_t fMax);
	HRESULT			Clear_BackBuffer_View(const float4_t* pClearColor);
	HRESULT			Clear_DepthStencil_View();
	HRESULT			Clear_Resources(int32_t iClearLevelIndex);
	void			Update_Engine(f32_t fDeltaTime);
	HRESULT			Draw();
	HRESULT			Present();

	HWND			GetHWND() { return m_hWND; }
	float2_t		Get_ViewportSize() { return m_vViewportSize; }

#pragma region PROTOTYPE_MANAGER
public:
	HRESULT Add_Prototype(uint32_t iLevelIndex, const wstring_t& strPrototypeTag, shared_ptr<CPrototype> pPrototype);
	shared_ptr<CPrototype> Clone_Prototype(uint32_t iLevelIndex, const wstring_t& strPrototypeTag, void* pArg = nullptr);
	bool_t	Has_Prototype(uint32_t iLevelIndex, const wstring_t& strPrototypeTag);
	vector<wstring_t>	Get_ModelTags(uint32_t iLevelIndex);
#pragma endregion

#pragma region LEVEL_MANAGER
public:
	HRESULT			Change_Level(int32_t iNewLevelIndex, shared_ptr<CLevel> pNewLevel);
	int32_t			Get_CurrentLevelIndex();
	void			ReserveChangeLevel(int32_t iNextLevelIndex, shared_ptr<CLevel> pNextLevel);
#pragma endregion

#pragma region TIMER_MANAGER
public:
	f32_t			Get_TimeDelta(const wstring_t& strTimerTag);
	HRESULT			Add_Timer(const wstring_t& strTimerTag);
	void			Update_TimeDelta(const wstring_t& strTimerTag);
#pragma endregion

#pragma region OBJECT_MANAGER
public:
	HRESULT	Add_GameObject(uint32_t iPrototypeLevelIndex, const wstring_t& strPrototypeTag,
		uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, const wstring_t& strGameObjectTag, void* pArg = nullptr);
	HRESULT Add_GameObject(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, const wstring_t& strGameObjectTag, shared_ptr<CGameObject> pGameObject);
	shared_ptr<CGameObject>			Find_GameObject(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, const wstring_t& strGameObjectTag);
	const map<const wstring_t, shared_ptr<CGameObject>>* Get_GameObjects(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag);
	void							Set_LayerActive(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, bool_t bActive); 
	void  Get_PartObjects(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, const wstring_t& strPartObjectTag, vector<shared_ptr<CGameObject>>& OutParts);

#pragma endregion

#pragma region CAMERA_MANAGER
public:
	void				Add_Camera(CAMERA eCameraID, shared_ptr<CCamera> pCamera);
	void				Set_MainCamera(CAMERA eCameraID);
	CAMERA				Get_MainCameraID();
	shared_ptr<CCamera> Get_MainCamera();
#pragma endregion

#pragma region LIGHT_MANAGER
	void	AddLight(const wstring_t& strLightTag, shared_ptr<CLight> pLight);
	shared_ptr<CLight> Find_Light(const wstring_t& strLightTag);
#pragma endregion

#pragma region RENDERER
	void	Add_RenderGroup(RENDERID eRenderID, shared_ptr<CGameObject> pGameObject);
	void	Set_DrawToBackBuffer(bool_t bDraw);
	ID3D11ShaderResourceView* Get_SceneSRV()const;
	void	SetBlurUse(bool_t bUseBlur);
	void	Set_Mirror(shared_ptr<CGameObject> pMirror);
	void	AddBlurField(f32_t fLeft, f32_t fTop, f32_t fWidth, f32_t fHeight);
#pragma endregion

#pragma region INPUT_DEVICE
	int8_t      Get_DIKeyState(uint8_t byKeyID);
	int8_t      Get_DIMouseState(DIM eMouse);
	int32_t     Get_DIMouseMove(DIMM eMouseState);

	bool_t      Key_Down(uint8_t byKey);
	bool_t      Key_Up(uint8_t byKey);
	bool_t      Key_Pressing(uint8_t byKey);
	bool_t      Mouse_Down(DIM eMouse);
	bool_t		Mouse_Up(DIM eMouse);
	bool_t      Mouse_Pressing(DIM eMouse);
	POINT       Get_MousePos();                 
#pragma endregion


#pragma region PIPELINE
	void Set_Perspective_Transform(D3DTS eState, fmatrix_t TransformMatrix);
	void Set_Ortho_Transform(D3DTS eState, fmatrix_t TransformMatrix);
	matrix_t Get_Perspective_Transform(D3DTS eState) const;
	matrix_t Get_Ortho_Transform(D3DTS eState) const;
	matrix_t Get_Perspective_Transform_Inverse(D3DTS eState) const;
	matrix_t Get_Ortho_Transform_Inverse(D3DTS eState) const;
	vector_t Get_CamPosition() const;

	HRESULT Bind_PipeLine_Vertex_ShaderResource(uint32_t iSlot);
	HRESULT Bind_PipeLine_Pixel_ShaderResource(uint32_t iSlot);
	HRESULT Bind_PipeLine_Geometry_ShaderResource(uint32_t iSlot);

	BoundingFrustum Get_CamFrustum();
#pragma endregion

#pragma region SAMPLER_MANAGER
	HRESULT Add_Sampler(const wstring_t& strSamplerTag, const D3D11_SAMPLER_DESC& SamplerDesc);
	HRESULT Bind_Sampler_Pixel_Shader(const wstring_t& strSamplerTag, uint32_t iSlot);
#pragma endregion

#pragma region COLLISION_MANAGER
	void Collision(shared_ptr<class CCollider> pDstCollider, shared_ptr<class CCollider> pSrcCollider);
#pragma endregion

#pragma region RENDERSTATE_MANAGER
	HRESULT Add_RasterizerState(const wstring_t& strRSTag, const D3D11_RASTERIZER_DESC& RSDesc);
	HRESULT Bind_RasterizerState(const wstring_t& strRSTag);

	HRESULT Add_DepthStencilState(const wstring_t& strDSSTag, const D3D11_DEPTH_STENCIL_DESC& DSSDesc);
	HRESULT Bind_DepthStencilState(const wstring_t& strDSSTag, uint32_t StencilRef = 0);

	HRESULT	Add_BlendState(const wstring_t& strBlendTag, const D3D11_BLEND_DESC& BlendDesc);
	HRESULT Bind_BlendState(const wstring_t& strBlendTag, f32_t* pBlendFactor = nullptr, uint32_t SampleMask = 0xffffffff);
#pragma endregion

#pragma region FONT_MANAGER
	HRESULT		Add_Font(const wstring_t& strFontTag, const tchar_t* pFontFilePath);
	void		Draw_Font(const wstring_t& strFontTag, const tchar_t* pText, fvector_t vPosition, fvector_t vColor);
	float2_t	Measure_Font(const wstring_t& strFontTag, const tchar_t* pText);
	float4_t	Measure_FontBounds(const wstring_t& strFontTag, const tchar_t* pText);	// 실제 글자 픽셀 범위 (left, top, right, bottom)
#pragma endregion


private:
	unique_ptr<CGraphic_Device>			m_pGraphic_Device = { nullptr };
	unique_ptr<CObject_Manager>			m_pObject_Manager = { nullptr };
	unique_ptr<CTimer_Manager>			m_pTimer_Manager = { nullptr };
	unique_ptr<CLevel_Manager>			m_pLevel_Manager = { nullptr };
	unique_ptr<CPrototype_Manager>		m_pPrototype_Manager = { nullptr };
	unique_ptr<CCamera_Manager>			m_pCamera_Manager = { nullptr };
	unique_ptr<CLight_Manager>			m_pLight_Manager = { nullptr };
	unique_ptr<CRenderer>				m_pRenderer = { nullptr };
	unique_ptr<CInput_Device>			m_pInput_Device = { nullptr };
	unique_ptr<CPipeLine>				m_pPipeLine = { nullptr };
	unique_ptr<CSampler_Manager>		m_pSampler_Manager = { nullptr };
	unique_ptr<CCollision_Manager>		m_pCollision_Manager = { nullptr };
	unique_ptr<CRenderState_Manager>	m_pRenderState_Manager = { nullptr };
	unique_ptr<CFontManager>			m_pFont_Manager = { nullptr };
	HWND								m_hWND = { nullptr };

private:
	float2_t						m_vViewportSize = {};

public:
	void			Release_Engine();

};
NS_END
