#include "pch.h"
#include "Physics2DMaterialEditor.h"


namespace forest
{
Physics2DMaterialEditor::Physics2DMaterialEditor()
    : Editor(EDITOR_TYPE::PHYSICS2D_MATERIAL)
{
}

Physics2DMaterialEditor::~Physics2DMaterialEditor()
{
}

void Physics2DMaterialEditor::render(bool* open)
{
    // =====================================
    // DockSpace
    // =====================================
    ImGuiWindowClass window_class;
    window_class.ClassId = ImGui::GetMainViewport()->ID;
    window_class.DockNodeFlagsOverrideSet = ImGuiDockNodeFlags_NoDockingSplitOther;
    window_class.DockingAllowUnclassed = true;
    ImGui::SetNextWindowClass(&window_class);

    if (!ImGui::Begin(ToString(GetName()).c_str(), open))
    {
        ImGui::End();
        return;
    }

    ImGuiID dockSpace = ImGui::GetID("Physics2D Material Editor DockSpace");
    ImGui::DockSpace(dockSpace);

    // =====================================
    // Material Editor Render
    // =====================================
    render();

    ImGui::End();
}

void Physics2DMaterialEditor::render()
{
    if (nullptr == m_mtrl.Get())
        return;

    ImGui_SetWindowClass(GetEditorType());
    DrawDetails();
}

void Physics2DMaterialEditor::DrawDetails()
{
    ImGui::Begin("Details##Physics2DMaterialEditor");
    ImGui_InputText("Material Name", ToString(m_mtrl->GetName()));

    float Friction = m_mtrl->GetFriction();
    if (ImGui::DragFloat(ImGui_LabelPrefix("Friction").c_str(), &Friction, 0.001f, 0.f, 1.f))
        m_mtrl->SetFriction(Friction);

    float Bounciness = m_mtrl->GetBounciness();
    if (ImGui::DragFloat(ImGui_LabelPrefix("Bounciness").c_str(), &Bounciness, 0.001f, 0.f, 1.f))
        m_mtrl->SetBounciness(Bounciness);

    ImGui::End();
}

} // namespace forest
