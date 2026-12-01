#include "EditorUI_Utils.h"
#include "Panel_Inspector.h"
#include "StaticProp.h"
#include "Hill.h"
#include "Base_Terrain1.h"

HRESULT CPanel_Inspector::Initialize()
{
    auto ModelTags = CGameInstance::Get().Get_ModelTags(ETOUI(LEVEL::MAPTOOL));

    for (auto& ModelTag : ModelTags)
    {
        // 장식 폴더(MapProps) 모델만 목록에 넣는다 (지형 모델 등은 제외)
        if (0 != ModelTag.rfind(L"mapprops/", 0))
            continue;

        wchar_t szFileName[MAX_PATH] = {};
        _wsplitpath_s(ModelTag.c_str(), nullptr, 0, nullptr, 0, szFileName, MAX_PATH, nullptr, 0);
        g_Models.push_back({ To_UTF8(szFileName), ModelTag });
    }
    return S_OK;
}

void CPanel_Inspector::Render(const PANEL_RECT& tRect)
{
    Set_NextPanelRect(tRect);
    if (ImGui::Begin("Inspector", nullptr, g_FixedPanelFlags))
    {
        // 선택된 부분이 있는지 확인
        // 선택된 부분이 없다면 "No object selected"만 출력하고 선택된 부분이 있는 경우만 토글목록 출력
        m_Context.Validate_Selection();
        auto pSelected = m_Context.pSelected.lock();
        if (nullptr == pSelected)
            ImGui::TextDisabled("No object selected");
        else
        {
            // 이름
            ImGui::TextUnformatted(To_UTF8(m_Context.strSelectedTag).c_str());
            ImGui::Separator();
            if (ImGui::Button("SnapToTerrain"))
            {
                auto pTerrain = CGameInstance::Get().Find_GameObject(ETOUI(LEVEL::MAPTOOL), L"Layer_Terrain", L"Terrain");
                if (auto ZeroZone_Terrain = dynamic_pointer_cast<CHill>(pTerrain))
                {
                    f32_t fY = ZeroZone_Terrain->GetHeight(pSelected->Get_Position().x, pSelected->Get_Position().z);
                    pSelected->Set_Position(float3_t(pSelected->Get_Position().x, fY, pSelected->Get_Position().z));
                }
                else if (dynamic_pointer_cast<CBase_Terrain1>(pTerrain))
                {
                    pSelected->Set_Position(float3_t(pSelected->Get_Position().x, 0.f, pSelected->Get_Position().z));
                }
            }

            // Transform
            // CollapsingHeader: 토글창 생성
            // 반환값 : 펼쳐져 있으면 true -> 펼쳐져 있을 때만 아래 위젯을 그린다.
            // 첫 번째 매개변수는 label
            // 두 번째 매개변수는 flag -> 기본값으로 펼쳐진 것을 사용한다.
            if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
            {
                float3_t vPos = pSelected->Get_Position();
                if (ImGui::DragFloat3("Position", &vPos.x, 0.1f))
                    pSelected->Set_Position(vPos);

                float3_t vRot = pSelected->Get_EulerHint();
                if (ImGui::DragFloat3("Rotation", &vRot.x, 1.f))
                    pSelected->Set_RotationEuler(vRot);

                float3_t vScale = pSelected->Get_Scale();
                if (ImGui::DragFloat3("Scale", &vScale.x, 0.05f, 0.01f, 100.f))
                    pSelected->Set_Scale(vScale);
            }

            if (auto pProp = dynamic_pointer_cast<CStaticProp>(pSelected))
            {
                if (ImGui::CollapsingHeader("Components", ImGuiTreeNodeFlags_DefaultOpen))
                {

                    if (auto pPath = Render_AssetCombo("Model", g_Models, pProp->Get_ModelPath()))
                    {
                        if (FAILED(pProp->Change_Model(pPath)))
                            MSG_BOX("Mesh Change Failed");
                    }
                }
            }
        }
    }
    ImGui::End();
}

unique_ptr<CPanel_Inspector> CPanel_Inspector::Create(EDITOR_CONTEXT& Context)
{
    auto pInstance = unique_ptr<CPanel_Inspector>(new CPanel_Inspector(Context));

    if (FAILED(pInstance->Initialize()))
    {
        MSG_BOX("Failed to Create : CPanel_Instance");
        pInstance.reset();
    }
    return pInstance;
}
