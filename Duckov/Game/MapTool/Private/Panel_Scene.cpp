#include "EditorUI_Utils.h"
#include "Panel_Scene.h"
#include "Camera.h"
#include "Hill.h"
#include "Base_Terrain1.h"
#include "StaticProp.h"

namespace
{
    struct GIZMO_OP_ITEM
    {
        const char* pLabel;         // 글자
        ImGuizmo::OPERATION eOp;    // 바뀔 모드
    };

    static constexpr GIZMO_OP_ITEM g_GizmoOps[] =
    {
        { "Move",   ImGuizmo::TRANSLATE },
        { "Rotate", ImGuizmo::ROTATE    },
        { "Scale",  ImGuizmo::SCALE     },
    };
    struct EDIT_ITEM
    {
        const char* pLabel;         // 글자
        CPanel_Scene::EDIT_MODE eEditMode;
    };

    static constexpr EDIT_ITEM g_EditOps[] =
    {
        { "Object",  CPanel_Scene::EDIT_MODE::OBJECT },
        { "NavMesh",  CPanel_Scene::EDIT_MODE::NAVMESH },
    };
    struct NAV_ITEM
    {
        const char* pLabel;         // 글자
        CPanel_Scene::NAV_MODE eNavMode;
    };

    static constexpr NAV_ITEM g_NavOps[] =
    {
        { "Add_Point",  CPanel_Scene::NAV_MODE::ADD_POINT},
        { "Select_Cell",  CPanel_Scene::NAV_MODE::SELECT_CELL },
        { "Erase_PreCell",  CPanel_Scene::NAV_MODE::ERASE_CELL },
    };

    struct BRUSH_ITEM
    {
        const char* pLabel;         // 글자
        CPanel_Scene::BRUSH_MODE eBrushMode;
    };

    static constexpr BRUSH_ITEM g_BrushOps[] =
    {
        { "Paint",  CPanel_Scene::BRUSH_MODE::PAINT },
        { "Erase",  CPanel_Scene::BRUSH_MODE::ERASE },
    };
}

void CPanel_Scene::Render(const PANEL_RECT& tRect)
{
    // 창의 크기와 위치 지정
    Set_NextPanelRect(tRect);

    // 창 옵션
    constexpr ImGuiWindowFlags eSceneFlags = g_FixedPanelFlags
        | ImGuiWindowFlags_NoScrollbar
        | ImGuiWindowFlags_NoScrollWithMouse;

    // 스타일 스택 호출 -> 여백 없애기
    // 매개변수 1 -> ImGuiStyleVar idx : 바꿀 스타일 항목
    // ImGuiStyleVar_WindowPadding : 창 테두리와 그 안의 내용 사이 안쪽 여백을 바꾸겠다 (기본값은 8,8)
    // 매개변수 2 -> val : 새로운 값
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));

    // 스타일 스택이 호출된 창 열기
    // 두 번째 매개변수를 nullptr로 받아서 X 버튼을 생성하지 않는다.
    ImGui::Begin("Scene", nullptr, eSceneFlags);

    // 스타일 스택 복구
    ImGui::PopStyleVar();
    
    // 씬 텍스처의 가로세로 비율
    float2_t vpSize = CGameInstance::Get().Get_ViewportSize();
    const f32_t fAspect = static_cast<f32_t>(vpSize.x) / vpSize.y;

    ImVec2 vSize = { tRect.fW,tRect.fH };
    vSize.y = tRect.fW / fAspect;

    // 가운데 정렬
    // ImGui의 "커서"
    // 위젯을 커서 위치에 놓고, 놓을 때마다 커서를 다음 줄로 옮긴다.

    // 커서의 위치를 설정한다.
    // 왼쪽 위에서 y좌표만 아래로 내린다.
    const ImVec2 vCursor = ImVec2(0, (tRect.fH - vSize.y) * 0.5f);
    ImGui::SetCursorPos(vCursor);

    // 씬 텍스처 그리기
    // Renderer의 SRV를 가져와서 그린다
    ID3D11ShaderResourceView* pSRV = CGameInstance::Get().Get_SceneSRV();

    // (ImTextureID)pSRV -> 포인터를 ImGui의 텍스처 ID로 바꿔 담는다.
    // DX11 백엔드가 그릴 때 다시 ID3D11ShaderResourceView로 되돌려서 PS 0번 슬롯에 바인딩함.
    // vSize -> 화면에 그릴 크기
    // 실제로 그리는 것이 아닌 그리기 명령만 기록한다.
    // Image도 하나의 아이템으로 등록된다.
    ImGui::Image((ImTextureID)pSRV, vSize);

    // 나중에 쓸 정보 저장
    // Item 함수들은 바로 앞 아이템에대한 값을 준다. (다른 위젯을 넣으면 안됨)
    m_Context.vImageMin     = float2_t(ImGui::GetItemRectMin().x, ImGui::GetItemRectMin().y);  // 화면 기준 좌상단 좌표
    m_Context.vImageSize    = float2_t(vSize.x, vSize.y);   // 씬 화면 크기 -> 피킹에서 NDC로 바꿀 때 나누는 값
    m_Context.bSceneHovered = ImGui::IsItemHovered();       // 카메라 드래그 + 카메라 피킹에 사용
    m_Context.bSceneFocused = ImGui::IsWindowFocused();     // 마지막으로 클릭된 창일 때 true 카메라 조작 허용
                                                            // (Begin과 End 사이에서 불려야 이 창에 대한 값이 나옴)


    // 피킹 준비(레이 만들기)
    vector_t vRayOrigin, vRayDir;
    Ready_Ray(vRayOrigin, vRayDir, vpSize);
    
    // 지형 피킹
    ImGui::SetCursorPos({ 0,tRect.fY });
    // 에디터 모드 변경
    Change_EditMode();

    // 네비메시 모드 변경
    Change_NaviMode();

    // 브러시 모드 변경
    Change_BrushMode();

    switch (m_eEditMode)
    {
    case EDIT_MODE::OBJECT:
        PickTerrain_EditMode(vRayOrigin, vRayDir);
        Render_Guizmo();
        PickObject(vRayOrigin, vRayDir);
        CopySelection();
        PasteAtPickPos(vRayOrigin, vRayDir);
        if (m_eBrushMode == BRUSH_MODE::PAINT)
            Brush(vRayOrigin, vRayDir);
        else
            Erase(vRayOrigin, vRayDir);
        break;
    case EDIT_MODE::NAVMESH:
        m_Context.Clear_Selection();
        PickTerrain_NavMode(vRayOrigin, vRayDir);
        Erase_PreCell();
        break;
    }

    ImGui::End();
}

void CPanel_Scene::Ready_Ray(vector_t& vRayOrigin, vector_t& vRayDir, const float2_t& vpSize)
{
    // Scene 창에 그려진 이미지의 중심 (ImGui 화면 좌표)
    const float2_t vImageCenter = {
        m_Context.vImageMin.x + m_Context.vImageSize.x * 0.5f,
        m_Context.vImageMin.y + m_Context.vImageSize.y * 0.5f };

    // 실제 Level 화면(뷰포트)의 크기와 중심
    const float2_t vViewportCenter = { vpSize.x * 0.5f, vpSize.y * 0.5f };

    // 배율: Scene 창에서 1픽셀 움직이면 실제 Level에서는 몇 픽셀인가
    const f32_t fScaleX = vpSize.x / m_Context.vImageSize.x;
    const f32_t fScaleY = vpSize.y / m_Context.vImageSize.y;

    // 마우스가 이미지 중심에서 얼마나 떨어져 있나 (맵툴 상의 변화량)
    const ImVec2 vMouse = ImGui::GetIO().MousePos;
    const f32_t fDeltaX = vMouse.x - vImageCenter.x;
    const f32_t fDeltaY = vMouse.y - vImageCenter.y;

    // 실제 Level 좌표 = Level 중심 + 변화량 × 배율
    POINT ptPick{
        static_cast<LONG>(vViewportCenter.x + fDeltaX * fScaleX),
        static_cast<LONG>(vViewportCenter.y + fDeltaY * fScaleY) };
    if (auto pCamera = CGameInstance::Get().Get_MainCamera())
        pCamera->Compute_PickingRay(ptPick, vRayOrigin, vRayDir);
}

void CPanel_Scene::PickObject(vector_t vRayOrigin, vector_t vRayDir)
{
    if (m_Context.bSceneHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGuizmo::IsOver() && !ImGuizmo::IsUsing())
    {
        // 이 레이로 Layer_Map 객체 충돌 검사
        auto GameObjects = CGameInstance::Get().Get_GameObjects(ETOUI(LEVEL::MAPTOOL), L"Layer_Map");
        if (nullptr == GameObjects)
            return;
        
        f32_t fMinDist = D3D11_FLOAT32_MAX;
        wstring_t               strPickedTag = {};
        shared_ptr<CGameObject> pPicked = { nullptr };
        for (auto& [strTag, pObject] : *GameObjects)
        {
            if (nullptr == pObject || pObject->Is_Dead())
                continue;
            auto pModel = dynamic_pointer_cast<CModel>(pObject->Find_Component(L"Com_Model"));
            if (nullptr == pModel)
                continue;

            BoundingOrientedBox tWorldBox;
            BoundingOrientedBox::CreateFromBoundingBox(tWorldBox, pModel->GetBoundingBox());
            tWorldBox.Transform(tWorldBox, pObject->Get_Transform()->Get_World());

            f32_t fOutDist = {};
            if (tWorldBox.Intersects(vRayOrigin, vRayDir, fOutDist) && fMinDist > fOutDist)
            {
                fMinDist = fOutDist;
                strPickedTag = strTag;
                pPicked = pObject;
            }
        }
        if (nullptr != pPicked)
            m_Context.Select(strPickedTag, pPicked);
    }
}

void CPanel_Scene::PickTerrain_EditMode(vector_t vRayOrigin, vector_t vRayDir)
{
    if (m_Context.bSceneHovered && ImGui::IsMouseReleased(ImGuiMouseButton_Right))
    {
        auto pTerrain = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::MAPTOOL), L"Layer_Terrain", L"Terrain");
        if (nullptr == pTerrain)
            return;
        ImVec2 vDrag = ImGui::GetMouseDragDelta(ImGuiMouseButton_Right);
        if (vDrag.x * vDrag.x + vDrag.y * vDrag.y < 25.f)    // 5픽셀 미만 이동 = 클릭으로 판단
        {
            if (Pick_TerrainPos(vRayOrigin, vRayDir, m_vPickPos))
                ImGui::OpenPopup("SceneMenu");
        }
    }
    if (ImGui::BeginPopup("SceneMenu"))
    {
        if (ImGui::MenuItem(s_Placeables[0].pName))
            Create_Object(s_Placeables[0].pPrototypeTag, m_vPickPos, m_Context.strBrushModelTag);
        ImGui::EndPopup();
    }
}

void CPanel_Scene::PickTerrain_NavMode(vector_t vRayOrigin, vector_t vRayDir)
{
    if (m_Context.bSceneHovered && ImGui::IsMouseReleased(ImGuiMouseButton_Left))
    {
        auto pTerrain = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::MAPTOOL), L"Layer_Terrain", L"Terrain");
        if (nullptr == pTerrain)
            return;
        ImVec2 vDrag = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);
        if (vDrag.x * vDrag.x + vDrag.y * vDrag.y < 25.f)    // 5픽셀 미만 이동 = 클릭으로 판단
        {
            if (Pick_TerrainPos(vRayOrigin, vRayDir, m_vPickPos))   
                Add_NavPoint(m_vPickPos);
        }
    }

}

void CPanel_Scene::Change_EditMode()
{
    ImGui::BeginGroup();
    for (size_t i = 0; i < 2; ++i)
    {
        if (0 != i)
            ImGui::SameLine();

        const bool_t bActive = (m_eEditMode == g_EditOps[i].eEditMode);
        if (bActive)
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));

        // 버튼 그리기
        if (ImGui::Button(g_EditOps[i].pLabel))
            m_eEditMode = g_EditOps[i].eEditMode;
        // 스타일 복구
        if (bActive)
            ImGui::PopStyleColor();
    }
    ImGui::EndGroup();
}

void CPanel_Scene::Change_NaviMode()
{
    if (m_eEditMode != EDIT_MODE::NAVMESH)
        return;
    ImGui::BeginGroup();
    for (size_t i = 0; i < 3; ++i)
    {
        if (0 != i)
            ImGui::SameLine();

        const bool_t bActive = (m_eNavMode == g_NavOps[i].eNavMode);
        if (bActive)
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));

        // 버튼 그리기
        if (ImGui::Button(g_NavOps[i].pLabel))
            m_eNavMode = g_NavOps[i].eNavMode;
        // 스타일 복구
        if (bActive)
            ImGui::PopStyleColor();
    }
    ImGui::EndGroup();
}

void CPanel_Scene::Change_BrushMode()
{
    if (m_eEditMode != EDIT_MODE::OBJECT)
        return;
    ImGui::BeginGroup();
    for (size_t i = 0; i < 2; ++i)
    {
        if (0 != i)
            ImGui::SameLine();

        const bool_t bActive = (m_eBrushMode == g_BrushOps[i].eBrushMode);
        if (bActive)
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));

        // 버튼 그리기
        if (ImGui::Button(g_BrushOps[i].pLabel))
            m_eBrushMode = g_BrushOps[i].eBrushMode;
        // 스타일 복구
        if (bActive)
            ImGui::PopStyleColor();
    }

    if (m_Context.strBrushModelTag.empty())
        m_Context.SetBrushModelTag(g_Models[0].strPrototypeTag);
    if (m_eBrushMode == BRUSH_MODE::PAINT)
    {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(200.f);

        if (auto pPicked = Render_AssetCombo("BrushModels", g_Models, Normalize_AssetPath(m_Context.strBrushModelTag)))
            m_Context.SetBrushModelTag(pPicked);
    }
    ImGui::EndGroup();
}

void CPanel_Scene::Brush(vector_t vRayOrigin, vector_t vRayDir)
{

    if (!m_Context.bSceneHovered || !CGameInstance::Get().Get_DIMouseState(DIM::WHEEL))
    {
        m_bBrushing = false;
        return;
    }

    float3_t vMouseWorldPos = {};
    if (false == Pick_TerrainPos(vRayOrigin, vRayDir, vMouseWorldPos))
        return;

    if (m_bBrushing)
    {
        const f32_t fDX = vMouseWorldPos.x - m_vLastBrushPos.x;
        const f32_t fDZ = vMouseWorldPos.z - m_vLastBrushPos.z;
        if (fDX * fDX + fDZ * fDZ < m_fBrushSpacing * m_fBrushSpacing)
            return;
    }

    Create_Object(s_Placeables[0].pPrototypeTag, vMouseWorldPos, m_Context.strBrushModelTag);
    m_vLastBrushPos = vMouseWorldPos;
    m_bBrushing = true;
}

void CPanel_Scene::Erase(vector_t vRayOrigin, vector_t vRayDir)
{
    int32_t iMouseMoveX = CGameInstance::Get().Get_DIMouseMove(DIMM::X);
    int32_t iMouseMoveY = CGameInstance::Get().Get_DIMouseMove(DIMM::Y);

    if (m_Context.bSceneHovered &&
        CGameInstance::Get().Get_DIMouseState(DIM::WHEEL))
    {
        auto GameObjects = CGameInstance::Get().Get_GameObjects(ETOUI(LEVEL::MAPTOOL), L"Layer_Map");
        if (nullptr == GameObjects)
            return;

        f32_t fMinDist = D3D11_FLOAT32_MAX;
        wstring_t               strPickedTag = {};
        shared_ptr<CGameObject> pPicked = { nullptr };
        for (auto& [strTag, pObject] : *GameObjects)
        {
            if (nullptr == pObject || pObject->Is_Dead())
                continue;
            if (nullptr != dynamic_pointer_cast<CHill>(pObject))          // 지형 제외 (박스가 맵 전체)
                continue;
            auto pModel = dynamic_pointer_cast<CModel>(pObject->Find_Component(L"Com_Model"));
            if (nullptr == pModel)
                continue;

            BoundingOrientedBox tWorldBox;
            BoundingOrientedBox::CreateFromBoundingBox(tWorldBox, pModel->GetBoundingBox());
            tWorldBox.Transform(tWorldBox, pObject->Get_Transform()->Get_World());

            f32_t fOutDist = {};
            if (tWorldBox.Intersects(vRayOrigin, vRayDir, fOutDist) && fMinDist > fOutDist)
            {
                fMinDist = fOutDist;
                strPickedTag = strTag;
                pPicked = pObject;
            }
        }
        if (nullptr != pPicked)
            pPicked->Set_Dead();
    }
}

void CPanel_Scene::Render_Guizmo()
{    
    // 카메라 -> 원근투영
    ImGuizmo::SetOrthographic(false);

    // Scene에 기즈모를 그리게 한다.
    ImGuizmo::SetDrawlist();

    // 기즈모가 뷰포트로 생각할 화면 -> Scene의 Rect
    ImGuizmo::SetRect(m_Context.vImageMin.x, m_Context.vImageMin.y,
        m_Context.vImageSize.x, m_Context.vImageSize.y);

    ImGui::BeginGroup();
    for (size_t i = 0; i < 3; ++i)
    {
        if (0 != i)
            ImGui::SameLine();
        // 현재 그려야 하는 버튼이 선택된 기즈모 방식인지 확인 -> 스타일 변경 후 그리기
        const bool_t bActive = (m_eGizmoOp == g_GizmoOps[i].eOp);
        if (bActive)
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));

        // 버튼 그리기
        if (ImGui::Button(g_GizmoOps[i].pLabel))
            m_eGizmoOp = g_GizmoOps[i].eOp;
        // 스타일 복구
        if (bActive)
            ImGui::PopStyleColor();
    }
    ImGui::EndGroup();

    auto pObject = m_Context.pSelected.lock();
    if (nullptr != pObject && !dynamic_pointer_cast<CHill>(pObject))
    {
        float4x4_t ViewMatrix, ProjMatrix, WorldMatrix;
        XMStoreFloat4x4(&ViewMatrix, CGameInstance::Get().Get_Perspective_Transform(D3DTS::VIEW));
        XMStoreFloat4x4(&ProjMatrix, CGameInstance::Get().Get_Perspective_Transform(D3DTS::PROJ));
        WorldMatrix = *pObject->Get_Transform()->Get_WorldMatrixPtr();

        if (ImGuizmo::Manipulate(&ViewMatrix._11, &ProjMatrix._11,
            m_eGizmoOp, ImGuizmo::WORLD,
            &WorldMatrix._11))
        {
            vector_t vS, vQ, vT;
            if (XMMatrixDecompose(&vS, &vQ, &vT, XMLoadFloat4x4(&WorldMatrix)))
            {
                float3_t vPos, vScale;
                float4_t vQuat;
                XMStoreFloat3(&vPos, vT);
                XMStoreFloat3(&vScale, vS);
                XMStoreFloat4(&vQuat, vQ);
                pObject->Set_Transform(vPos, vQuat, vScale);
            }
        }
    }

}

void CPanel_Scene::CopySelection()
{
    if (!(CGameInstance::Get().Key_Pressing(DIK_LCONTROL) && CGameInstance::Get().Key_Down(DIK_C)))
        return;
    auto pSelected = m_Context.pSelected.lock();
    if (nullptr == pSelected)
        return;
    m_Context.pCopyObject = pSelected;
}

void CPanel_Scene::PasteAtPickPos(vector_t vRayOrigin, vector_t vRayDir)
{
    if (!(CGameInstance::Get().Key_Pressing(DIK_LCONTROL) && CGameInstance::Get().Key_Down(DIK_V)))
        return;
    auto pSrc = dynamic_pointer_cast<CMapObject>(m_Context.pCopyObject.lock());
    if (nullptr == pSrc)
        return;

    if (!Pick_TerrainPos(vRayOrigin, vRayDir, m_vPickPos))
        return;

    const float4_t vQuat = pSrc->Get_Quaternion();
    const float3_t vScale = pSrc->Get_Scale();
    
    auto ModelPath = pSrc->Get_ModelPath();
    Create_Object(s_Placeables[0].pPrototypeTag, m_vPickPos, ModelPath);

    if (auto pNew = dynamic_pointer_cast<CMapObject>(m_Context.pSelected.lock()))
        pNew->Set_Transform(m_vPickPos, vQuat, vScale);
}

void CPanel_Scene::Add_NavPoint(float3_t vPosition)
{
    float3_t vClosetPosition = vPosition;
    for (const auto& pPoint : m_Context.m_Points)
    {
        if (XMVectorGetX(XMVector3LengthSq(XMLoadFloat3(&pPoint) - XMLoadFloat3(&vClosetPosition))) <= 0.3f * 0.3f)
        {
            vClosetPosition = pPoint;
            break;
        }
    }
    m_Context.m_Points.push_back(vClosetPosition);

    // 삼각형 3개가 만들어졌다면
    if (m_Context.m_Points.size() % 3 == 0)
    {
        auto pNewCell = CCell::Create(m_pDevice, m_pContext, m_Context.m_Points.data() + m_Context.m_Points.size() - 3, ETOUI(m_Context.m_Cells.size()));
        if (nullptr == pNewCell)
            return;

        vector_t vNewA = pNewCell->Get_Point(CCell::POINT::A);
        vector_t vNewB = pNewCell->Get_Point(CCell::POINT::B);
        vector_t vNewC = pNewCell->Get_Point(CCell::POINT::C);

        for (auto& pSourCell : m_Context.m_Cells)
        {
            vector_t vSrcA = pSourCell->Get_Point(CCell::POINT::A);
            vector_t vSrcB = pSourCell->Get_Point(CCell::POINT::B);
            vector_t vSrcC = pSourCell->Get_Point(CCell::POINT::C);

            if (true == pNewCell->Compare_Points(vSrcA, vSrcB))
            {
                pSourCell->Set_NeighborIndex(CCell::LINE::AB, pNewCell->Get_Index());

                if(pSourCell->Compare_Points(vNewA, vNewB)) pNewCell->Set_NeighborIndex(CCell::LINE::AB, pSourCell->Get_Index());
                if(pSourCell->Compare_Points(vNewB, vNewC)) pNewCell->Set_NeighborIndex(CCell::LINE::BC, pSourCell->Get_Index());
                if(pSourCell->Compare_Points(vNewC, vNewA)) pNewCell->Set_NeighborIndex(CCell::LINE::CA, pSourCell->Get_Index());
            }

            if (true == pNewCell->Compare_Points(vSrcB, vSrcC))
            {
                pSourCell->Set_NeighborIndex(CCell::LINE::BC, pNewCell->Get_Index());

                if (pSourCell->Compare_Points(vNewA, vNewB)) pNewCell->Set_NeighborIndex(CCell::LINE::AB, pSourCell->Get_Index());
                if (pSourCell->Compare_Points(vNewB, vNewC)) pNewCell->Set_NeighborIndex(CCell::LINE::BC, pSourCell->Get_Index());
                if (pSourCell->Compare_Points(vNewC, vNewA)) pNewCell->Set_NeighborIndex(CCell::LINE::CA, pSourCell->Get_Index());
            }

            if (true == pNewCell->Compare_Points(vSrcC, vSrcA))
            {
                pSourCell->Set_NeighborIndex(CCell::LINE::CA, pNewCell->Get_Index());

                if (pSourCell->Compare_Points(vNewA, vNewB)) pNewCell->Set_NeighborIndex(CCell::LINE::AB, pSourCell->Get_Index());
                if (pSourCell->Compare_Points(vNewB, vNewC)) pNewCell->Set_NeighborIndex(CCell::LINE::BC, pSourCell->Get_Index());
                if (pSourCell->Compare_Points(vNewC, vNewA)) pNewCell->Set_NeighborIndex(CCell::LINE::CA, pSourCell->Get_Index());
            }
        }
        m_Context.Add_Cell(pNewCell);

        auto pTerrain = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::MAPTOOL), L"Layer_Terrain", L"Terrain");
        if (nullptr == pTerrain || pTerrain->Is_Dead())
            return;

        if (auto BaseTerrain = dynamic_pointer_cast<CBase_Terrain1>(pTerrain))  
            static_pointer_cast<CNavigation>(BaseTerrain->Find_Component(TEXT("Com_Navigation")))->Add_Cell(pNewCell);

        else if (auto ZeroZoneTerrain = dynamic_pointer_cast<CHill>(pTerrain))  
            static_pointer_cast<CNavigation>(ZeroZoneTerrain->Find_Component(TEXT("Com_Navigation")))->Add_Cell(pNewCell);
    }
}

void CPanel_Scene::Erase_PreCell()
{
    if (m_Context.m_Cells.empty())
        return;
    if (m_eNavMode != NAV_MODE::ERASE_CELL || nullptr == m_Context.m_pNavigation.lock())
    {
        m_eNavMode = NAV_MODE::ADD_POINT;
        return;
    }
    m_Context.m_Cells.pop_back();
    for (uint32_t i = 0; i < 3; ++i) 
        m_Context.m_Points.pop_back();
    m_Context.m_pNavigation.lock()->Delete_PreCell();
    m_eNavMode = NAV_MODE::ADD_POINT;
}

void CPanel_Scene::Create_Object(const wstring_t& strPrototypeTag, float3_t vPickPos, const wstring_t& strModelTag)
{
    wstring_t strTag;

    do {
        if (m_Context.iNumObject < 10)
            strTag = L"Prop_0" + to_wstring(m_Context.iNumObject++);
        else
            strTag = L"Prop_" + to_wstring(m_Context.iNumObject++);
    } while (nullptr != CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::MAPTOOL), TEXT("Layer_Map"), strTag));

    CStaticProp::STATICPROP_DESC Desc{};
    Desc.iLevelIndex = ETOUI(LEVEL::MAPTOOL);
    Desc.strModelPath = strModelTag;
    Desc.bEditorMode = true;
    Desc.strPrototypeTag = strPrototypeTag;
    Desc.vPosition = vPickPos;

    if (FAILED(CGameInstance::Get().Add_GameObject(ETOUI(LEVEL::MAPTOOL), strPrototypeTag,
        ETOUI(LEVEL::MAPTOOL), TEXT("Layer_Map"), strTag, &Desc)))
    {
        MSG_BOX("Create Failed");
        return;
    }

    // 만든 객체를 바로 선택
    m_Context.Select(strTag, CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::MAPTOOL), TEXT("Layer_Map"), strTag));
}

bool_t CPanel_Scene::Pick_TerrainPos(vector_t vRayOrigin, vector_t vRayDir, float3_t& vOutPos)
{
    auto pTerrain = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::MAPTOOL), L"Layer_Terrain", L"Terrain");
    if (nullptr == pTerrain || pTerrain->Is_Dead())
        return false;

    f32_t fDist = {};
    return pTerrain->Raycast(vRayOrigin, vRayDir, vOutPos, fDist);
}



unique_ptr<CPanel_Scene> CPanel_Scene::Create(EDITOR_CONTEXT& Context,ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    return unique_ptr<CPanel_Scene>(new CPanel_Scene(Context, pDevice, pContext));
}
