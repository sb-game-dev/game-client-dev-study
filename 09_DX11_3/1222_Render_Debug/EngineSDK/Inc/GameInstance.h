#pragma once

#include "Graphic_Device.h"
#include "Timer_Manager.h"
#include "Level_Manager.h"
#include "Prototype_Manager.h"
#include "Object_Manager.h"
#include "Renderer.h"
#include "Texture.h"
#include "Transform.h"
#include "VertexShader.h"
#include "PixelShader.h"
#include "VIBuffer_Rect.h"
#include "PipeLine.h"
#include "Sampler_Manager.h"
#include "VIBuffer_Terrain.h"
#include "VIBuffer_Cube.h"
#include "Input_Device.h"
#include "Light_Manager.h"
#include "Model.h"
#include "ConstantBuffer.h"
#include "RenderState_Manager.h"
#include "Font_Manager.h"
#include "Navigation.h"
#include "VIBuffer_Cell.h"
#include "Collider.h"
#include "VIBuffer_Instancing_Rect.h"
#include "VIBuffer_Instancing_Point.h"
#include "GeometryShader.h"
#include "Target_Manager.h"


/*
1. 엔진의 기능을 클라이언트에 보여주는 객체. 
2. 엔진에 정의되어 있는 다양한 기능을 하는 객체를 모아서 보관한다. 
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

public: /* 엔진의 초기화과정 : 여러 매니져를 미리 할당하여 사용 할 준비를 한다.*/
	HRESULT Initialize_Engine(const ENGINE_DESC& EngineDesc,
		_Out_ ComPtr<ID3D11Device>& pDevice, 
		_Out_ ComPtr<ID3D11DeviceContext>& pContext);

public:	
	f32_t Random(f32_t fMin, f32_t fMax);
	HRESULT Clear_BackBuffer_View(const float4_t* pClearColor);	
	HRESULT Clear_DepthStencil_View();	
	HRESULT Clear_Resources(int32_t iClearLevelIndex);
	void Update_Engine(f32_t fTimeDelta);
	HRESULT Draw();
	HRESULT Present();
	float2_t Get_ViewportSize() {
		return m_vViewportSize;
	}

#pragma region INPUT_DEVICE
	int8_t	Get_DIKeyState(uint8_t byKeyID);
	int8_t	Get_DIMouseState(DIMK eMouse);	
	int32_t Get_DIMouseMove(DIMM eMouseState);
#pragma endregion

#pragma region LEVEL_MANAGER
public:
	HRESULT Change_Level(int32_t iNewLevelIndex, shared_ptr<CLevel> pNewLevel);
#pragma endregion

#pragma region TIMER_MANAGER
public:
	f32_t			Get_TimeDelta(const wstring_t& strTimerTag);
	HRESULT			Add_Timer(const wstring_t& strTimerTag);
	void			Update_TimeDelta(const wstring_t& strTimerTag);
#pragma endregion

#pragma region PROTOTYPE_MANAGER
	HRESULT Add_Prototype(uint32_t iLevelIndex, const wstring_t& strPrototypeTag, shared_ptr<CPrototype> pPrototype);
	shared_ptr<CPrototype> Clone_Prototype(uint32_t iLevelIndex, const wstring_t& strPrototypeTag, void* pArg = nullptr);
#pragma endregion

#pragma region OBEJCT_MANAGER
	HRESULT Add_GameObject(uint32_t iPrototypeLevelIndex, const wstring_t& strPrototypeTag, uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, void* pArg = nullptr);
	shared_ptr<class CComponent> Get_Component(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, const wstring_t& strComponentTag, uint32_t iIndex = 0);
	shared_ptr<class CComponent> Get_Component(uint32_t iLayerLevelIndex, const wstring_t& strLayerTag, const wstring_t& strPartTag, const wstring_t& strComponentTag, uint32_t iIndex = 0);

#pragma endregion

#pragma region RENDERER
	HRESULT Add_RenderGroup(RENDERGROUP eGroupID, shared_ptr<class CGameObject> pRenderObject);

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
	HRESULT Bind_PipeLine_Geometry_ShaderResource(uint32_t iSlot);
	HRESULT Bind_PipeLine_Pixel_ShaderResource(uint32_t iSlot);

#pragma endregion

#pragma region SAMPLER_MANAGER
	HRESULT Add_Sampler(const wstring_t& strSamplerTag, const D3D11_SAMPLER_DESC& SamplerDesc);
	HRESULT Bind_Sampler_Pixel_Shader(const wstring_t& strSamplerTag, uint32_t iSlot);

#pragma endregion

#pragma region LIGHT_MANAGER
	HRESULT Add_Light(LIGHT eType, const LIGHT_DESC& LightDesc);
	HRESULT Bind_Light_Pixel_ShaderResource(uint32_t iIndex, uint32_t iSlot);
#pragma endregion

#pragma region RENDERSTATE_MANAGER
	HRESULT Add_RasterizerState(const wstring_t& strRSTag, const D3D11_RASTERIZER_DESC& RSDesc);
	HRESULT Add_DepthStencilState(const wstring_t& strDSSTag, const D3D11_DEPTH_STENCIL_DESC& DSSDesc);
	HRESULT Add_BlendState(const wstring_t& strBSTag, const D3D11_BLEND_DESC& BSDesc);
	HRESULT Bind_RasterizerState(const wstring_t& strRSTag);
	HRESULT Bind_DepthStencilState(const wstring_t& strDSSTag);
	HRESULT Bind_BlendState(const wstring_t& strBSTag, const float4_t* pBlendFactor = nullptr);
#pragma endregion

#pragma region FONT_MANAGER
	HRESULT Add_Font(const wstring_t& strFontTag, const tchar_t* pFontFilePath);
	void Draw_Font(const wstring_t& strFontTag, const tchar_t* pText, fvector_t vPosition = XMVectorSet(0.f, 0.f, 0.f, 1.f), fvector_t vColor = XMVectorSet(1.f, 1.f, 1.f, 1.f));

#pragma endregion

#pragma region TARGET_MANAGER
	HRESULT Add_RenderTarget(const wstring_t& strTargetTag, uint32_t iWidth, uint32_t iHeight, DXGI_FORMAT ePixelFormat, const float4_t& vClearColor);
	HRESULT Add_MRT(const wstring_t& strMRTTag, const wstring_t& strTargetTag);
	HRESULT Begin_MRT(const wstring_t& strMRTTag);
	HRESULT End_MRT();

#ifdef _DEBUG
public:
	HRESULT Ready_RT_Debug(const wstring_t& strTargetTag, f32_t fX, f32_t fY, f32_t fSizeX, f32_t fSizeY);
	HRESULT Render_RT_Debug(const wstring_t& strMRTTag, shared_ptr<CVIBuffer_Rect> pVIBuffer);
#endif


#pragma endregion


	

private:
	unique_ptr<CGraphic_Device>			m_pGraphic_Device = { nullptr };
	unique_ptr<CTimer_Manager>			m_pTimer_Manager = { nullptr };
	unique_ptr<CLevel_Manager>			m_pLevel_Manager = { nullptr };
	unique_ptr<CPrototype_Manager>		m_pPrototype_Manager = { nullptr };
	unique_ptr<CObject_Manager>			m_pObject_Manager = { nullptr };
	unique_ptr<CRenderer>				m_pRenderer = { nullptr };
	unique_ptr<CPipeLine>				m_pPipeLine = { nullptr };
	unique_ptr<CSampler_Manager>		m_pSampler_Manager = {nullptr};
	unique_ptr<CInput_Device>			m_pInput_Device = { nullptr };
	unique_ptr<CLight_Manager>			m_pLight_Manager = { nullptr };
	unique_ptr<CRenderState_Manager>	m_pRenderState_Manager = { nullptr };
	unique_ptr<CFont_Manager>			m_pFont_Manager = { nullptr };
	unique_ptr<CTarget_Manager>			m_pTarget_Manager = { nullptr };


private:
	float2_t							m_vViewportSize = {};

public:
	void Release_Engine();

};

NS_END

