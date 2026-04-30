#pragma once
#pragma once
#pragma once
#pragma once
#pragma once
#include "Entity.h"


namespace forest
{
class GameObject;
class Component;
class Script;

class Outliner : public Entity
{
private:
    ImGuiTreeNodeFlags m_defaultTreeNodeFlag;

public:
    void init();
    void render();

private:
    void DrawNode(GameObject* obj);
    void DrawDetails(GameObject* obj);

private:
    void DrawTransform(GameObject* obj);
    void DrawAnimator2D(GameObject* obj);
    void DrawAnimator(GameObject* obj);
    void DrawLight2D(GameObject* obj);
    void DrawLight(GameObject* obj);
    void DrawCamera(GameObject* obj);
    void DrawRigidbody2D(GameObject* obj);
    void DrawBoxCollider2D(GameObject* obj);
    void DrawCircleCollider2D(GameObject* obj);
    void DrawPolygonCollider2D(GameObject* obj);
    void DrawEdgeCollider2D(GameObject* obj);
    void DrawRigidbody(GameObject* obj);
    void DrawBoxCollider(GameObject* obj);
    void DrawSphereCollider(GameObject* obj);
    void DrawCapsuleCollider(GameObject* obj);
    void DrawMeshCollider(GameObject* obj);
    void DrawCharacterController(GameObject* obj);
    void DrawSoundListener(GameObject* obj);
    void DrawMeshRender(GameObject* obj);
    void DrawTileMap(GameObject* obj);
    void DrawParticlesystem(GameObject* obj);
    void DrawSkybox(GameObject* obj);
    void DrawDecal(GameObject* obj);
    void DrawLandscape(GameObject* obj);
    void DrawTextRender(GameObject* obj);
    void DrawScript(GameObject* obj);

private:
    template <typename T>
    void ComponentSettingsButton(T* comp);

    void ScriptSettingsButton(Script* script);

    CLONE_DISABLE(Outliner);

private:
    Outliner();
    virtual ~Outliner();

    friend class LevelEditor; // restrict construction to LevelEditor
};

template <typename T>
void Outliner::ComponentSettingsButton(T* comp)
{
    ImVec2 contentRegion = ImGui::GetWindowContentRegionMax() - ImGui::GetWindowContentRegionMin();
    float lineHeight = GImGui->Font->FontSize + GImGui->Style.FramePadding.y * 2.0f;

    ImGui::SameLine(contentRegion.x - lineHeight * 0.5f);
    string id = "+";
    id += "##";
    id += typeid(T).name();
    if (ImGui::Button(id.c_str(), ImVec2{lineHeight, lineHeight}))
    {
        ImGui::OpenPopup(typeid(T).name());
    }

    if (ImGui::BeginPopup(typeid(T).name()))
    {
        if (ImGui::MenuItem("Remove component"))
        {
            GamePlayStatic::RemoveComponent(comp->GetOwner(), comp->GetComponentType());
        }

        ImGui::EndPopup();
    }
}
} // namespace forest
