#pragma once
#include "Panel.h"
#include "ImGuizmo.h"

NS_BEGIN(MapTool)
class CPanel_Scene final : public CPanel
{
public:
	enum class EDIT_MODE	{ OBJECT, NAVMESH, END };
	enum class NAV_MODE		{ ADD_POINT, SELECT_CELL, ERASE_CELL };
	enum class BRUSH_MODE	{ PAINT, ERASE };

private:
	explicit CPanel_Scene(EDITOR_CONTEXT& Context, ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext) 
		: CPanel{ Context }, m_pDevice{ pDevice }, m_pContext{ pContext } {
	}
public:
	virtual ~CPanel_Scene() = default;

public:
	virtual void	Render(const PANEL_RECT& tRect) override;
	void			Ready_Ray(vector_t& vRayOrigin, vector_t& vRayDir, const float2_t& vpSize);
	void			PickObject(vector_t vRayOrigin, vector_t vRayDir);
	void			PickTerrain_EditMode(vector_t vRayOrigin, vector_t vRayDir);
	void			PickTerrain_NavMode(vector_t vRayOrigin, vector_t vRayDir);
	void			Change_EditMode();
	void			Change_NaviMode();
	void			Change_BrushMode();
	void			Brush(vector_t vRayOrigin, vector_t vRayDir);
	void			Erase(vector_t vRayOrigin, vector_t vRayDir);
	void			Render_Guizmo();
	void			CopySelection();
	void			PasteAtPickPos(vector_t vRayOrigin, vector_t vRayDir);

private:
	ComPtr<ID3D11Device>			m_pDevice = { nullptr };
	ComPtr<ID3D11DeviceContext>		m_pContext = { nullptr };

private:
	ImGuizmo::OPERATION		m_eGizmoOp = ImGuizmo::TRANSLATE;
	float3_t m_vPickPos = {};

	EDIT_MODE   m_eEditMode = { EDIT_MODE::OBJECT };

	NAV_MODE    m_eNavMode = { NAV_MODE::ADD_POINT };
	BRUSH_MODE	m_eBrushMode = { BRUSH_MODE::PAINT };

	bool_t		m_bBrushing = { false };
	float3_t	m_vLastBrushPos = {};
	f32_t		m_fBrushSpacing = { 1.f };

private:
	void Add_NavPoint(float3_t vPosition);
	void Erase_PreCell();

private:
	void		Create_Object(const wstring_t& pPrototypeTag, float3_t vPickPos, const wstring_t& strModelTag = g_Models[0].strPrototypeTag);
	bool_t		Pick_TerrainPos(vector_t vRayOrigin, vector_t vRayDir, float3_t& vOutPos);
public:
	static unique_ptr<CPanel_Scene> Create(EDITOR_CONTEXT& Context, ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
};
NS_END
