#include "pch.h"
#include "Outliner.h"

#include "LevelMgr.h"
#include "AssetMgr.h"
#include "RenderMgr.h"
#include "EditorMgr.h"
#include "Physics2DMgr.h"
#include <Scripts/ScriptMgr.h>

#include "Engine.h"
#include "Level.h"
#include "Layer.h"

#include "GameObject.h"
#include "components.h"
#include "Script.h"

#include "Texture.h"
#include "Anim2D.h"
#include "Material.h"

#include "KeyMgr.h"


namespace forest
{
Outliner::Outliner()
    : m_defaultTreeNodeFlag(ImGuiTreeNodeFlags_None)
{
}

Outliner::~Outliner()
{
}

void Outliner::init()
{
    m_defaultTreeNodeFlag = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth |
                            ImGuiTreeNodeFlags_AllowItemOverlap | ImGuiTreeNodeFlags_FramePadding;
}

void Outliner::render()
{
    // ===================
    // Outliner
    // ===================
    ImGui_SetWindowClass(EDITOR_TYPE::LEVEL);
    ImGui::Begin("Outliner");

    static ImGuiTextFilter Filter;
    Filter.Draw("##OutlinerFilter", ImGui::GetContentRegionAvail().x);

    ImGui::Separator();

    // Editor Camera
    GameObject* pSelectedObj = EditorMgr::GetInst()->GetSelectedObject();
    GameObject* pEditorCam = RenderMgr::GetInst()->GetEditorCamera()->GetOwner();
    ImGuiTreeNodeFlags EditCamflags =
        ((pSelectedObj == pEditorCam) ? ImGuiTreeNodeFlags_Selected : 0) | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen;

    ImGui::TreeNodeEx((void*)(intptr_t)pEditorCam->GetID(), EditCamflags, ToString(pEditorCam->GetName()).c_str());

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
        EditorMgr::GetInst()->SetSelectedObject(pEditorCam);

    ImGui::Separator();

    for (UINT i = 0; i < LAYER_MAX; i++)
    {
        Layer* layer = LevelMgr::GetInst()->GetCurrentLevel()->GetLayer(i);
        const vector<GameObject*>& objs = layer->GetParentObjects();

        for (size_t i = 0; i < objs.size(); i++)
        {
            if (!Filter.PassFilter(ToString(objs[i]->GetName()).c_str()))
                continue;

            DrawNode(objs[i]);
        }
    }

    // clear selection on left-click in Outliner empty area
    if (ImGui::IsMouseDown(ImGuiPopupFlags_MouseButtonLeft) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered())
        EditorMgr::GetInst()->SetSelectedObject(nullptr);

    // =====================
    // Popup
    // =====================
    if (ImGui::BeginPopupContextWindow(0, ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems))
    {
        int Dirtyflag = 0;

        if (ImGui::MenuItem("Create Empty Object"))
        {
            Dirtyflag = 1;
        }

        if (ImGui::BeginMenu("2D Object"))
        {
            if (ImGui::MenuItem("Rect"))
                Dirtyflag = 10;

            if (ImGui::MenuItem("Circle"))
                Dirtyflag = 11;

            if (ImGui::BeginMenu("Light"))
            {
                if (ImGui::MenuItem("Directional"))
                    Dirtyflag = 20;
                if (ImGui::MenuItem("Point"))
                    Dirtyflag = 21;
                if (ImGui::MenuItem("Spot"))
                    Dirtyflag = 22;

                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Physics"))
            {
                if (ImGui::MenuItem("Box"))
                    Dirtyflag = 30;
                if (ImGui::MenuItem("Circle"))
                    Dirtyflag = 31;
                if (ImGui::MenuItem("Polygon"))
                    Dirtyflag = 32;
                if (ImGui::MenuItem("Edge"))
                    Dirtyflag = 33;

                ImGui::EndMenu();
            }

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("3D Object"))
        {
            if (ImGui::MenuItem("Box"))
                Dirtyflag = 40;

            if (ImGui::MenuItem("Sphere"))
                Dirtyflag = 41;

            if (ImGui::MenuItem("Capsule"))
                Dirtyflag = 42;

            if (ImGui::BeginMenu("Light"))
            {
                if (ImGui::MenuItem("Directional"))
                    Dirtyflag = 50;
                if (ImGui::MenuItem("Point"))
                    Dirtyflag = 51;
                if (ImGui::MenuItem("Spot"))
                    Dirtyflag = 52;

                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Physics"))
            {
                if (ImGui::MenuItem("Box"))
                    Dirtyflag = 60;
                if (ImGui::MenuItem("Sphere"))
                    Dirtyflag = 61;
                if (ImGui::MenuItem("Capsule"))
                    Dirtyflag = 62;

                ImGui::EndMenu();
            }

            ImGui::EndMenu();
        }

        if (Dirtyflag > 0)
        {
            GameObject* pObj = new GameObject;
            pObj->SetName(L"Object");
            pObj->AddComponent(new Transform);

            if (10 == Dirtyflag)
            {
                pObj->SetName(L"Rect");
                pObj->AddComponent(new MeshRender);
                pObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
                pObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"Std2DMtrl"), 0);
            }
            else if (11 == Dirtyflag)
            {
                pObj->SetName(L"Circle");
                pObj->AddComponent(new MeshRender);
                pObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"CircleMesh"));
                pObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"Std2DMtrl"), 0);
            }
            else if (20 == Dirtyflag)
            {
                pObj->SetName(L"Directional Light2D");
                pObj->AddComponent(new Light2D);
                pObj->GetLight2D()->SetLightType(LIGHT_TYPE::DIRECTIONAL);
            }
            else if (21 == Dirtyflag)
            {
                pObj->SetName(L"Point Light2D");
                pObj->AddComponent(new Light2D);
                pObj->GetLight2D()->SetLightType(LIGHT_TYPE::POINT);
            }
            else if (22 == Dirtyflag)
            {
                pObj->SetName(L"Spot Light2D");
                pObj->AddComponent(new Light2D);
                pObj->GetLight2D()->SetLightType(LIGHT_TYPE::SPOT);
            }
            else if (30 == Dirtyflag)
            {
                pObj->SetName(L"Physics2D Box Object");
                pObj->AddComponent(new Rigidbody2D);
                pObj->AddComponent(new MeshRender);
                pObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
                pObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"Std2DMtrl"), 0);
                pObj->AddComponent(new BoxCollider2D);
            }
            else if (31 == Dirtyflag)
            {
                pObj->SetName(L"Physics2D Circle Object");
                pObj->AddComponent(new Rigidbody2D);
                pObj->AddComponent(new MeshRender);
                pObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"CircleMesh"));
                pObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"Std2DMtrl"), 0);
                pObj->AddComponent(new CircleCollider2D);
            }
            else if (32 == Dirtyflag)
            {
                pObj->SetName(L"Physics2D Polygon Object");
                pObj->AddComponent(new Rigidbody2D);
                pObj->AddComponent(new PolygonCollider2D);
            }
            else if (33 == Dirtyflag)
            {
                pObj->SetName(L"Physics2D Edge Object");
                pObj->AddComponent(new Rigidbody2D);
                pObj->AddComponent(new EdgeCollider2D);
            }
            else if (40 == Dirtyflag)
            {
                pObj->SetName(L"Box");
                pObj->AddComponent(new MeshRender);
                pObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"BoxMesh"));
                pObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredMtrl"), 0);
            }
            else if (41 == Dirtyflag)
            {
                pObj->SetName(L"Sphere");
                pObj->AddComponent(new MeshRender);
                pObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"SphereMesh"));
                pObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredMtrl"), 0);
            }
            else if (42 == Dirtyflag)
            {
                pObj->SetName(L"Capsule");
                pObj->AddComponent(new MeshRender);
                pObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"CapsuleMesh"));
                pObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredMtrl"), 0);
            }
            else if (50 == Dirtyflag)
            {
                pObj->SetName(L"Directional Light");
                pObj->AddComponent(new Light);
                pObj->GetLight()->SetLightType(LIGHT_TYPE::DIRECTIONAL);
            }
            else if (51 == Dirtyflag)
            {
                pObj->SetName(L"Point Light");
                pObj->AddComponent(new Light);
                pObj->GetLight()->SetLightType(LIGHT_TYPE::POINT);
            }
            else if (52 == Dirtyflag)
            {
                pObj->SetName(L"Spot Light");
                pObj->AddComponent(new Light);
                pObj->GetLight()->SetLightType(LIGHT_TYPE::SPOT);
            }
            else if (60 == Dirtyflag)
            {
                pObj->SetName(L"Physics Box Object");
                pObj->AddComponent(new Rigidbody);
                pObj->AddComponent(new MeshRender);
                pObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"BoxMesh"));
                pObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredMtrl"), 0);
                pObj->AddComponent(new BoxCollider);
            }
            else if (61 == Dirtyflag)
            {
                pObj->SetName(L"Physics Sphere Object");
                pObj->AddComponent(new Rigidbody);
                pObj->AddComponent(new MeshRender);
                pObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"SphereMesh"));
                pObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredMtrl"), 0);
                pObj->AddComponent(new SphereCollider);
            }
            else if (62 == Dirtyflag)
            {
                pObj->SetName(L"Physics Capsule Object");
                pObj->AddComponent(new Rigidbody);
                pObj->AddComponent(new MeshRender);
                pObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"CapsuleMesh"));
                pObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredMtrl"), 0);
                pObj->AddComponent(new CapsuleCollider);
            }

            // spawn in front of the camera
            Camera* pCam = RenderMgr::GetInst()->GetMainCamera();
            Vec3 pos = pCam->GetTransform()->GetWorldPos();
            Vec3 dir = pCam->GetTransform()->GetWorldDir(DIR_TYPE::FRONT);
            pos += dir.Normalize() * 5.f * PhysicsMgr::GetInst()->GetPPM();
            pObj->GetTransform()->SetLocalPos(pos);

            GamePlayStatic::SpawnGameObject(pObj, 0);
        }

        ImGui::EndPopup();
    }

    // Drag & Drop
    ImRect inner_rect = ImGui::GetCurrentWindow()->InnerRect;
    if (ImGui::BeginDragDropTargetCustom(inner_rect, ImGui::GetID("Outliner")))
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_COUTLINER"))
        {
            DWORD_PTR data = *((DWORD_PTR*)payload->Data);
            GameObject* pChild = (GameObject*)data;
            GamePlayStatic::AddChildObject(nullptr, pChild);
        }

        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
        {
            string AssetStr = (char*)payload->Data;
            AssetStr.resize(payload->DataSize);
            std::filesystem::path AssetPath = AssetStr;

            GameObject* pObj = nullptr;

            // Prefab
            if (L".pref" == AssetPath.extension())
            {
                Ptr<Prefab> pPrefab = AssetMgr::GetInst()->Load<Prefab>(AssetPath, AssetPath);
                pObj = pPrefab->Instantiate();
            }
            else if (L".mdat" == AssetPath.extension())
            {
                Ptr<MeshData> pMeshData = AssetMgr::GetInst()->Load<MeshData>(AssetPath, AssetPath);
                pObj = pMeshData->Instantiate();
            }

            if (nullptr != pObj)
            {
                // spawn in front of the camera
                Camera* pCam = RenderMgr::GetInst()->GetMainCamera();
                Vec3 pos = pCam->GetTransform()->GetWorldPos();
                Vec3 dir = pCam->GetTransform()->GetWorldDir(DIR_TYPE::FRONT);
                pos += dir.Normalize() * 5.f * PhysicsMgr::GetInst()->GetPPM();
                pObj->GetTransform()->SetLocalPos(pos);

                GamePlayStatic::SpawnGameObject(pObj, pObj->GetLayerIdx());
            }
        }

        ImGui::EndDragDropTarget();
    }

    ImGui::End();

    // ===================
    // Details
    // ===================
    ImGui_SetWindowClass(EDITOR_TYPE::LEVEL);
    ImGui::Begin("Details##Outliner");
    if (nullptr != EditorMgr::GetInst()->GetSelectedObject())
        DrawDetails(EditorMgr::GetInst()->GetSelectedObject());
    ImGui::End();
}

void Outliner::DrawNode(GameObject* obj)
{
    GameObject* pSelectedObj = EditorMgr::GetInst()->GetSelectedObject();

    ImGuiTreeNodeFlags flags = ((pSelectedObj == obj) ? ImGuiTreeNodeFlags_Selected : 0) | ImGuiTreeNodeFlags_OpenOnArrow;

    string name = ToString(obj->GetName());

    if (nullptr != pSelectedObj && pSelectedObj->IsAncestor(obj))
    {
        ImGui::SetNextItemOpen(true);
    }

    LEVEL_STATE LevelState = LevelMgr::GetInst()->GetCurrentLevel()->GetState();
    if (LEVEL_STATE::STOP == LevelState)
    {
        if (obj->IsActive())
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_Text));
        }
        else
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.403f, 0.403f, 0.403f, 1.f));
        }
    }
    else
    {
        if (obj->IsActive())
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.933f, 0.886f, 0.650f, 1.f));
        }
        else
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.403f, 0.403f, 0.403f, 1.f));
        }
    }
    bool opened = ImGui::TreeNodeEx((void*)(intptr_t)obj->GetID(), flags, name.c_str());
    ImGui::PopStyleColor();

    // Drag & Drop
    if (ImGui::BeginDragDropSource())
    {
        ImGui::Text("%s", ToString(obj->GetName()).c_str());

        ImGui::SetDragDropPayload("LEVEL_EDITOR_COUTLINER", &obj, sizeof(DWORD_PTR));
        ImGui::EndDragDropSource();
    }

    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_COUTLINER"))
        {
            DWORD_PTR data = *((DWORD_PTR*)payload->Data);
            GameObject* pChild = (GameObject*)data;

            Vec3 pos = pChild->GetTransform()->GetWorldPos();
            Vec3 rot = pChild->GetTransform()->GetWorldRotation();
            Vec3 scale = pChild->GetTransform()->GetWorldScale();

            obj->AddChild(pChild);

            // recompute transform with new parent applied
            pChild->GetTransform()->finaltick();

            // restore original world SRT
            pChild->GetTransform()->SetWorldPos(pos);
            pChild->GetTransform()->SetWorldRotation(rot);
            pChild->GetTransform()->SetWorldScale(scale);
        }

        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
        {
            string AssetStr = (char*)payload->Data;
            AssetStr.resize(payload->DataSize);
            GameObject* pChild = nullptr;
            std::filesystem::path AssetPath = AssetStr;
            if (L".pref" == AssetPath.extension())
            {
                Ptr<Prefab> pPrefab = AssetMgr::GetInst()->Load<Prefab>(AssetPath, AssetPath);
                pChild = pPrefab->Instantiate();
            }
            else if (L".mdat" == AssetPath.extension())
            {
                Ptr<MeshData> pMeshData = AssetMgr::GetInst()->Load<MeshData>(AssetPath, AssetPath);
                pChild = pMeshData->Instantiate();
            }

            if (nullptr != pChild)
            {
                Vec3 pos = pChild->GetTransform()->GetWorldPos();
                Vec3 rot = pChild->GetTransform()->GetWorldRotation();
                Vec3 scale = pChild->GetTransform()->GetWorldScale();

                obj->AddChild(pChild);

                EditorMgr::GetInst()->SetSelectedObject(pChild);

                // recompute transform with new parent applied
                pChild->GetTransform()->finaltick();

                // restore original world SRT
                pChild->GetTransform()->SetWorldPos(pos);
                pChild->GetTransform()->SetWorldRotation(rot);
                pChild->GetTransform()->SetWorldScale(scale);
            }
        }

        ImGui::EndDragDropTarget();
    }

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
    {
        EditorMgr::GetInst()->SetSelectedObject(obj);
    }

    // Outliner_PopUp
    string PopUpID = "Outliner_PopUp##";
    PopUpID += std::to_string(obj->GetID());

    ImGui::OpenPopupOnItemClick(PopUpID.c_str(), ImGuiPopupFlags_MouseButtonRight);

    if (ImGui::BeginPopup(PopUpID.c_str()))
    {
        if (ImGui::MenuItem("Create Prefab"))
        {
            wstring path = L"prefab/" + obj->GetName() + L".pref";
            if (nullptr != AssetMgr::GetInst()->FindAsset<Prefab>(path))
            {
                int value = MessageBox(nullptr, L"A prefab with the same name already exists.\nReplace it?", L"Prefab Replacement Warning",
                                       MB_YESNO | MB_ICONQUESTION);
                if (value == IDYES)
                {
                    Ptr<Prefab> pPrefab = new Prefab(obj->Clone());
                    AssetMgr::GetInst()->ReplacePrefab(pPrefab, path);
                    pPrefab->Save(path);
                }
            }
            else
            {
                Ptr<Prefab> pPrefab = new Prefab(obj->Clone());
                AssetMgr::GetInst()->AddAsset<Prefab>(path, pPrefab.Get());
                LOG(Log, "Prefab Creation Was Successful!")
                pPrefab->Save(path);
            }
        }

        ImGui::EndPopup();
    }

    if (opened)
    {
        const vector<GameObject*>& objs = obj->GetChildObject();

        // BoneSocket
        if (nullptr != obj->GetAnimator() && obj->GetAnimator()->IsValid())
        {
            // build Bone Socket matrices
            const vector<tBoneSocket*>& vecBoneSocket = obj->GetAnimator()->GetSkeletalMesh()->GetvecBoneSocket();
            for (tBoneSocket* BoneSocket : vecBoneSocket)
            {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6667f, 0.6667f, 1.f, 1.f));
                bool BoneSocketOpened =
                    ImGui::TreeNodeEx((void*)(intptr_t)BoneSocket, ImGuiTreeNodeFlags_OpenOnArrow, ToString(BoneSocket->SoketName).c_str());
                ImGui::PopStyleColor();

                if (ImGui::BeginDragDropTarget())
                {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_COUTLINER"))
                    {
                        DWORD_PTR data = *((DWORD_PTR*)payload->Data);
                        GameObject* pChild = (GameObject*)data;
                        GamePlayStatic::AddChildObject(obj, pChild, BoneSocket);
                    }

                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
                    {
                        string AssetStr = (char*)payload->Data;
                        AssetStr.resize(payload->DataSize);
                        std::filesystem::path AssetPath = AssetStr;
                        GameObject* pInstObj = nullptr;
                        if (L".pref" == AssetPath.extension())
                        {
                            pInstObj = AssetMgr::GetInst()->Load<Prefab>(AssetPath, AssetPath)->Instantiate();
                        }
                        else if (L".mdat" == AssetPath.extension())
                        {
                            pInstObj = AssetMgr::GetInst()->Load<MeshData>(AssetPath, AssetPath)->Instantiate();
                        }

                        if (nullptr != pInstObj)
                        {
                            GamePlayStatic::AddChildObject(obj, pInstObj, BoneSocket);
                        }
                    }

                    ImGui::EndDragDropTarget();
                }

                if (BoneSocketOpened)
                {
                    for (UINT i = 0; i < (UINT)objs.size(); ++i)
                    {
                        // draw children attached to this BoneSocket here
                        if (objs[i]->GetBoneSocket() == BoneSocket)
                        {
                            DrawNode(objs[i]);
                        }
                    }

                    ImGui::TreePop();
                }
            }
        }

        // draw remaining child objects
        for (UINT i = 0; i < (UINT)objs.size(); ++i)
        {
            // skip BoneSocket-attached children (drawn above)
            if (nullptr != objs[i]->GetBoneSocket())
                continue;

            DrawNode(objs[i]);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawDetails(GameObject* obj)
{
    // Tag
    {
        string name = ToString(obj->GetName());
        char buffer[256];
        memset(buffer, 0, sizeof(buffer));
        strcpy_s(buffer, sizeof(buffer), name.c_str());
        if (ImGui::InputText("##Tag", buffer, sizeof(buffer), ImGuiInputTextFlags_EnterReturnsTrue))
        {
            obj->SetName(ToWstring(buffer));
        }
    }

    // AddComponent
    ImGui::SameLine();
    ImGui::PushItemWidth(-1);

    if (ImGui::Button("Add Component"))
        ImGui::OpenPopup("AddComponent");

    if (ImGui::BeginPopup("AddComponent"))
    {
        static ImGuiTextFilter filter;
        filter.Draw("##Outliner Add Component Filter", 200.f);
        ImGui::Separator();

        for (UINT i = 0; i < (UINT)COMPONENT_TYPE::END; i++)
        {
            if (!filter.PassFilter(COMPONENT_TYPE_STRING[i]))
                continue;

            if (ImGui::MenuItem(COMPONENT_TYPE_STRING[i], NULL, false, nullptr == obj->GetComponent((COMPONENT_TYPE)i)))
            {
                GamePlayStatic::AddComponent(obj, (COMPONENT_TYPE)i);
            }
        }

        if (ImGui::BeginMenu("Script"))
        {
            vector<wstring> vecScriptName;
            ScriptMgr::GetScriptInfo(vecScriptName);

            for (size_t i = 0; i < vecScriptName.size(); i++)
            {
                if (!filter.PassFilter(ToString(vecScriptName[i]).c_str()))
                    continue;

                if (ImGui::MenuItem(ToString(vecScriptName[i]).c_str()))
                {
                    obj->AddComponent(ScriptMgr::GetScript(vecScriptName[i]));
                }
            }

            ImGui::EndMenu();
        }

        ImGui::EndPopup();
    }

    ImGui::PopItemWidth();

    // Layer
    {
        Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();

        vector<string> LayerNames;

        for (int i = 0; i < LAYER_MAX; i++)
        {
            LayerNames.push_back(ToString(pCurLevel->GetLayer(i)->GetName()));
        }

        int LayerIdx = obj->GetLayerIdx();
        if (LayerIdx >= 0)
        {
            string name = LayerNames[LayerIdx];

            if (ImGui_ComboUI(ImGui_LabelPrefix("Layer").c_str(), name, LayerNames))
            {
                GamePlayStatic::LayerChange(obj, pCurLevel->GetLayer(ToWstring(name))->GetLayerIdx());
            }
        }
    }

    bool bActive = obj->IsActive();
    if (ImGui::Checkbox(ImGui_LabelPrefix("Active").c_str(), &bActive))
    {
        obj->SetActive(bActive);
    }

    DrawTransform(obj);
    DrawAnimator2D(obj);
    DrawAnimator(obj);
    DrawLight2D(obj);
    DrawLight(obj);
    DrawCamera(obj);
    DrawRigidbody2D(obj);
    DrawBoxCollider2D(obj);
    DrawCircleCollider2D(obj);
    DrawPolygonCollider2D(obj);
    DrawEdgeCollider2D(obj);
    DrawRigidbody(obj);
    DrawBoxCollider(obj);
    DrawSphereCollider(obj);
    DrawCapsuleCollider(obj);
    DrawMeshCollider(obj);
    DrawCharacterController(obj);
    DrawSoundListener(obj);
    DrawMeshRender(obj);
    DrawTileMap(obj);
    DrawParticlesystem(obj);
    DrawSkybox(obj);
    DrawDecal(obj);
    DrawLandscape(obj);
    DrawTextRender(obj);
    DrawScript(obj);
}

void Outliner::DrawTransform(GameObject* obj)
{
    Transform* pTr = obj->GetTransform();
    if (nullptr == pTr)
        return;

    bool open =
        ImGui::TreeNodeEx((void*)typeid(Transform).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::TRANSFORM]);

    ComponentSettingsButton(pTr);

    if (open)
    {
        Vec3 pos = pTr->GetLocalPos();
        ImGui_DrawVec3Control("Position", pos, 1.f);
        pTr->SetLocalPos(pos);

        Vec3 rot = pTr->GetLocalRotation();
        rot.ToDegree();
        ImGui_DrawVec3Control("Rotation", rot, DirectX::XMConvertToRadians(15.f));
        rot.ToRadian();
        pTr->SetLocalRotation(rot);

        Vec3 scale = pTr->GetLocalScale();
        ImGui_DrawVec3Control("Scale", scale, 1.f, 1.f, D3D11_FLOAT32_MAX, 1.f);
        pTr->SetLocalScale(scale);

        ImGui::Spacing();

        // Mobility
        static vector<string> MobilityTypes = {
            "Static",
            "Movable",
        };

        MOBILITY_TYPE MobilityType = pTr->GetMobilityType();

        static string CurMobility = string();

        switch (MobilityType)
        {
        case MOBILITY_TYPE::STATIC:
            CurMobility = MobilityTypes[0];
            break;
        case MOBILITY_TYPE::MOVABLE:
            CurMobility = MobilityTypes[1];
            break;
        }

        if (ImGui_ComboUI(ImGui_LabelPrefix("Mobility").c_str(), CurMobility, MobilityTypes))
        {
            if (MobilityTypes[0] == CurMobility)
                pTr->SetMobilityType(MOBILITY_TYPE::STATIC);
            else if (MobilityTypes[1] == CurMobility)
                pTr->SetMobilityType(MOBILITY_TYPE::MOVABLE);
        }

        bool bAbsolute = pTr->IsAbsolute();
        ImGui::Checkbox(ImGui_LabelPrefix("Absolute Scale").c_str(), &bAbsolute);
        pTr->SetAbsolute(bAbsolute);

        ImGui::TreePop();
    }
}

void Outliner::DrawAnimator2D(GameObject* obj)
{
    // Animator2D
    Animator2D* pAnimator = obj->GetAnimator2D();
    if (nullptr == pAnimator)
        return;

    bool open =
        ImGui::TreeNodeEx((void*)typeid(Animator2D).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::ANIMATOR2D]);

    ComponentSettingsButton(pAnimator);

    if (open)
    {
        const map<wstring, Anim2D*>& mapAnim = pAnimator->GetmapAnim();
        Anim2D* pCurAnim = pAnimator->GetCurAnim();

        // =====================
        // Animation Select
        // =====================
        string curAnimName = string();
        if (nullptr != pCurAnim)
            curAnimName = ToString(pCurAnim->GetName());

        ImGui::Text("Animations");
        if (ImGui_ComboUI("##Anim", curAnimName, mapAnim))
        {
            pAnimator->Play(ToWstring(curAnimName), true);
        }

        // =====================
        // Animation Info
        // =====================
        if (nullptr != pCurAnim)
        {
            pCurAnim = pAnimator->GetCurAnim();

            Ptr<Texture> pTex = pCurAnim->GetAtlasTex();
            Vec2 TexSize = Vec2((float)pTex->GetWidth(), (float)pTex->GetHeight());
            const vector<tAnim2DFrm>& vecFrm = pCurAnim->GetVecFrm();

            // Frame Index
            int Frmidx = pCurAnim->GetCurFrmIdx();
            if (ImGui::SliderInt(ImGui_LabelPrefix("Frame Index").c_str(), &Frmidx, 0, (int)vecFrm.size() - 1))
                pCurAnim->m_curFrmIdx = Frmidx;

            // Frame Infomation
            ImGui::Text("Frame Infomation");
            static ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersOuter | ImGuiTableFlags_BordersV |
                                           ImGuiTableFlags_Reorderable | ImGuiTableFlags_Hideable | ImGuiTableFlags_SizingFixedSame;
            if (ImGui::BeginTable("##AnimFrame", 3, flags, ImVec2(450.f, 200.f)))
            {
                const tAnim2DFrm& frm = vecFrm[Frmidx];

                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("Frame", ImGuiTableColumnFlags_None);
                ImGui::TableSetupColumn("X", ImGuiTableColumnFlags_None);
                ImGui::TableSetupColumn("Y", ImGuiTableColumnFlags_None);
                ImGui::TableHeadersRow();

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("Frame Count");
                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%d", vecFrm.size());

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("LeftTop");
                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%.3f", frm.vLeftTop.x * TexSize.x);
                ImGui::TableSetColumnIndex(2);
                ImGui::Text("%.3f", frm.vLeftTop.y * TexSize.y);

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("Slice");
                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%.3f", frm.vSlice.x * TexSize.x);
                ImGui::TableSetColumnIndex(2);
                ImGui::Text("%.3f", frm.vSlice.y * TexSize.y);

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("Offset");
                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%.3f", frm.vOffset.x * TexSize.x);
                ImGui::TableSetColumnIndex(2);
                ImGui::Text("%.3f", frm.vOffset.y * TexSize.y);

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("Background Size");
                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%.3f", frm.vBackground.x * TexSize.x);
                ImGui::TableSetColumnIndex(2);
                ImGui::Text("%.3f", frm.vBackground.y * TexSize.y);

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("Duration");
                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%.3f", frm.Duration);

                ImGui::EndTable();
            }

            // Atlas Texture
            ID3D11ShaderResourceView* pSRV = nullptr;
            pSRV = pTex->GetSRV().Get();
            ImGui_InputText("Atlas Texture", ToString(pTex->GetKey()));
            ImGui::Image((void*)pSRV, ImVec2(TexSize.x, TexSize.y));
        }

        ImGui::Separator();

        if (ImGui_AlignButton("Load Animation", 0.f))
        {
            vector<wstring> vec;
            OpenFileDialog(vec, L"AnimData");

            for (size_t i = 0; i < vec.size(); i++)
            {
                std::filesystem::path filePath = vec[i];
                pAnimator->LoadAnimation(filePath.lexically_relative(PathMgr::GetContentPath()));
            }
        }

        ImGui::SameLine();

        if (ImGui_AlignButton("Delete Current Animation", 1.f))
        {
            if (pAnimator->GetCurAnim())
                pAnimator->DeleteAnim(pAnimator->GetCurAnim()->GetName());
        }

        if (ImGui_AlignButton("Sprite Editor", 1.f))
        {
            EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::SPRITE, true);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawAnimator(GameObject* obj)
{
    Animator* pAnimator = obj->GetAnimator();
    if (nullptr == pAnimator)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(Animator).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::ANIMATOR]);

    ComponentSettingsButton(pAnimator);

    if (open)
    {
        Ptr<Mesh> pSkeletalMesh = pAnimator->GetSkeletalMesh();

        // Skeletal Mesh
        if (ImGui::TreeNodeEx("Skeletal Mesh##Outliner Animator", m_defaultTreeNodeFlag))
        {
            string name;
            if (nullptr != pSkeletalMesh)
                name = ToString(pSkeletalMesh->GetName());

            ImGui_InputText("Skeletal Mesh", name);

            ImGui::TreePop();
        }

        // Animation
        if (nullptr != pSkeletalMesh && pAnimator->IsValid())
        {
            if (ImGui::TreeNodeEx("Animation##Outliner Animator", m_defaultTreeNodeFlag))
            {
                // =====================
                // Animations
                // =====================
                const vector<tMTAnimClip>* vecAnimClip = pSkeletalMesh->GetAnimClip();

                int CurClipIdx = pAnimator->GetCurClipIdx();
                const tMTAnimClip& CurClip = vecAnimClip->at(CurClipIdx);

                string CurClipName = ToString(CurClip.strAnimName);

                static ImGuiTextFilter filter;
                int ChangedClipIdx = -1;
                ImGui::Text("Animations");
                if (ImGui::BeginCombo("##Anim", CurClipName.c_str()))
                {
                    filter.Draw(ImGui_LabelPrefix("Filter").c_str());
                    ImGui::Separator();

                    for (int i = 0; i < vecAnimClip->size(); i++)
                    {
                        string ClipName = ToString(vecAnimClip->at(i).strAnimName);
                        bool is_selected = (CurClipName == ClipName);

                        if (!filter.PassFilter(ClipName.c_str()))
                            continue;

                        if (ImGui::Selectable(ClipName.c_str(), is_selected))
                        {
                            CurClipName = ClipName;
                            ChangedClipIdx = i;
                        }

                        if (is_selected)
                        {
                            ImGui::SetItemDefaultFocus();
                        }
                    }
                    ImGui::EndCombo();
                }

                if (ChangedClipIdx >= 0)
                {
                    pAnimator->SetCurClipIdx(ChangedClipIdx);
                }

                // Frame Index
                int ClipFrameIdx = pAnimator->GetClipFrameIndex();
                if (ImGui::SliderInt(ImGui_LabelPrefix("Frame Index").c_str(), &ClipFrameIdx, 0, CurClip.iFrameLength - 1))
                {
                    pAnimator->SetClipFrameIndex(ClipFrameIdx);
                }

                bool bPlaying = pAnimator->IsPlaying();
                if (ImGui::Checkbox(ImGui_LabelPrefix("Play").c_str(), &bPlaying))
                    pAnimator->SetPlay(bPlaying);

                bool bRepeat = pAnimator->IsRepeat();
                if (ImGui::Checkbox(ImGui_LabelPrefix("Repeat").c_str(), &bRepeat))
                    pAnimator->SetRepeat(bRepeat);

                bool bReverse = pAnimator->IsReverse();
                if (ImGui::Checkbox(ImGui_LabelPrefix("Reverse").c_str(), &bReverse))
                    pAnimator->SetReverse(bReverse);

                float PlaySpeed = pAnimator->GetPlaySpeed();
                if (ImGui::DragFloat(ImGui_LabelPrefix("Play Speed").c_str(), &PlaySpeed, 0.01f, 0.f, 100.f))
                    pAnimator->SetPlaySpeed(PlaySpeed);

                // =====================
                // Animation Clip Info
                // =====================
                ImGui::Text("Clip Infomation");
                static ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersOuter | ImGuiTableFlags_BordersV |
                                               ImGuiTableFlags_Reorderable | ImGuiTableFlags_Hideable | ImGuiTableFlags_SizingFixedSame;
                if (ImGui::BeginTable("##AnimClip", 3, flags, ImVec2(600.f, 150.f)))
                {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("Animation Name");
                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%s", ToString(CurClip.strAnimName).c_str());

                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("Clip Index");
                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%d", CurClipIdx);

                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("Frame Rate");
                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%d", (int)pAnimator->GetFrameRate());

                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("Frame Range");
                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%d", CurClip.iStartFrame);
                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%d", CurClip.iEndFrame);

                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("Frame Length");
                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%d", CurClip.iFrameLength);

                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("Time Range");
                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%.3f", CurClip.dStartTime);
                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%.3f", CurClip.dEndTime);

                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("Time Length");
                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%.3f", CurClip.dTimeLength);

                    ImGui::EndTable();
                }

                ImGui::TreePop();
            }
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawLight2D(GameObject* obj)
{
    Light2D* pLight = obj->GetLight2D();
    if (nullptr == pLight)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(Light2D).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::LIGHT2D]);

    ComponentSettingsButton(pLight);

    if (open)
    {
        const char* LightTypeStrings[] = {"Directional Light", "Point Light", "Spot Light"};
        const char* currentLightTypeStrings = LightTypeStrings[(int)pLight->GetLightType()];
        if (ImGui::BeginCombo(ImGui_LabelPrefix("Light Type").c_str(), currentLightTypeStrings))
        {
            for (int i = 0; i < (UINT)LIGHT_TYPE::END; i++)
            {
                bool isSelected = currentLightTypeStrings == LightTypeStrings[i];
                if (ImGui::Selectable(LightTypeStrings[i], isSelected))
                {
                    currentLightTypeStrings = LightTypeStrings[i];
                    pLight->SetLightType((LIGHT_TYPE)i);
                }

                if (isSelected)
                    ImGui::SetItemDefaultFocus();
            }

            ImGui::EndCombo();
        }

        Vec4 radiance = pLight->GetLightRadiance();
        if (ImGui::ColorEdit3(ImGui_LabelPrefix("Radiance").c_str(), &radiance.x))
            pLight->SetLightRadiance(radiance);

        float fRadius = pLight->GetRadius();
        float fangle = pLight->GetAngle();

        if (ImGui::DragFloat(ImGui_LabelPrefix("Radius").c_str(), &fRadius, 1.f, 0.0f, D3D11_FLOAT32_MAX))
            pLight->SetRadius(fRadius);

        if (ImGui::SliderFloat(ImGui_LabelPrefix("Angle").c_str(), &fangle, 0.0f, 180.f))
            pLight->SetAngle(fangle);

        float FallOffStart = pLight->GetFallOffStart();
        float FallOffEnd = pLight->GetFallOffEnd();
        float offset = 1.f;

        if (ImGui::SliderFloat(ImGui_LabelPrefix("FallOffStart").c_str(), &FallOffStart, 0.0f, FallOffEnd - offset))
            pLight->SetFallOffStart(FallOffStart);

        if (ImGui::SliderFloat(ImGui_LabelPrefix("FallOffEnd").c_str(), &FallOffEnd, FallOffStart + offset, 50000.f))
            pLight->SetFallOffEnd(FallOffEnd);

        float spotPower = pLight->GetSpotPower();
        if (ImGui::SliderFloat(ImGui_LabelPrefix("Spot Power").c_str(), &spotPower, 1.f, 256.f))
            pLight->SetSpotPower(spotPower);

        ImGui::TreePop();
    }
}

void Outliner::DrawLight(GameObject* obj)
{
    Light* pLight = obj->GetLight();
    if (nullptr == pLight)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(Light).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::LIGHT]);

    ComponentSettingsButton(pLight);

    if (open)
    {
        const char* LightTypeStrings[] = {"Directional Light", "Point Light", "Spot Light"};
        const char* currentLightTypeStrings = LightTypeStrings[(int)pLight->GetLightType()];
        if (ImGui::BeginCombo(ImGui_LabelPrefix("Light Type").c_str(), currentLightTypeStrings))
        {
            for (int i = 0; i < (UINT)LIGHT_TYPE::END; i++)
            {
                bool isSelected = currentLightTypeStrings == LightTypeStrings[i];
                if (ImGui::Selectable(LightTypeStrings[i], isSelected))
                {
                    currentLightTypeStrings = LightTypeStrings[i];
                    pLight->SetLightType((LIGHT_TYPE)i);
                }

                if (isSelected)
                    ImGui::SetItemDefaultFocus();
            }

            ImGui::EndCombo();
        }

        Vec4 radiance = pLight->GetLightRadiance();
        if (ImGui::ColorEdit3(ImGui_LabelPrefix("Radiance").c_str(), &radiance.x, ImGuiColorEditFlags_HDR))
            pLight->SetLightRadiance(radiance);

        float fRadius = pLight->GetRadius();
        if (ImGui::SliderFloat(ImGui_LabelPrefix("Radius").c_str(), &fRadius, 0.f, 10.f))
            pLight->SetRadius(fRadius);

        float fangle = pLight->GetAngle();
        if (ImGui::SliderFloat(ImGui_LabelPrefix("Angle").c_str(), &fangle, 0.f, XM_PI))
            pLight->SetAngle(fangle);

        float FallOffStart = pLight->GetFallOffStart();
        float FallOffEnd = pLight->GetFallOffEnd();
        float offset = 1e-3f;

        if (ImGui::SliderFloat(ImGui_LabelPrefix("FallOffStart").c_str(), &FallOffStart, 0.f, FallOffEnd - offset))
            pLight->SetFallOffStart(FallOffStart);

        if (ImGui::SliderFloat(ImGui_LabelPrefix("FallOffEnd").c_str(), &FallOffEnd, FallOffStart + offset, 5000.f))
            pLight->SetFallOffEnd(FallOffEnd);

        float spotPower = pLight->GetSpotPower();
        if (ImGui::SliderFloat(ImGui_LabelPrefix("Spot Power").c_str(), &spotPower, 1.f, 256.f))
            pLight->SetSpotPower(spotPower);

        float HaloRadius = pLight->GetHaloRadius();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Halo Radius").c_str(), &HaloRadius, 1.f, 0.f, 5000.f))
            pLight->SetHaloRadius(HaloRadius);

        float HaloStrength = pLight->GetHaloStrength();
        if (ImGui::SliderFloat(ImGui_LabelPrefix("Halo Strength").c_str(), &HaloStrength, 0.f, 1.f))
            pLight->SetHaloStrength(HaloStrength);

        int ShadowIdx = pLight->GetShadowIdx();
        if (ImGui::InputInt(ImGui_LabelPrefix("Shadow Index").c_str(), &ShadowIdx, 1, 100, ImGuiInputTextFlags_ReadOnly))
            pLight->SetShadowIdx(ShadowIdx);

        Ptr<Texture> pDepthMapTex = pLight->GetDepthMapTex();
        void* TextureID = nullptr;

        if (nullptr != pDepthMapTex)
            TextureID = pDepthMapTex->GetSRV().Get();
        else
            TextureID = AssetMgr::GetInst()->Load<Texture>(L"Texture/missing_texture.png", L"Texture/missing_texture.png")->GetSRV().Get();

        ImGui::Text("ShadowMap Texture");
        ImGui::Image(TextureID, ImVec2(256.f, 256.f));

        ImGui::TreePop();
    }
}

void Outliner::DrawCamera(GameObject* obj)
{
    Camera* pCam = obj->GetCamera();
    if (nullptr == pCam)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(Camera).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::CAMERA]);

    ComponentSettingsButton(pCam);

    if (open)
    {
        const char* projectionTypeStrings[] = {"Orthographic", "Perspective"};
        const char* currentProjectionTypeString = projectionTypeStrings[(int)pCam->GetProjType()];
        if (ImGui::BeginCombo(ImGui_LabelPrefix("Projection").c_str(), currentProjectionTypeString))
        {
            for (int i = 0; i < 2; i++)
            {
                bool isSelected = currentProjectionTypeString == projectionTypeStrings[i];
                if (ImGui::Selectable(projectionTypeStrings[i], isSelected))
                {
                    currentProjectionTypeString = projectionTypeStrings[i];
                    pCam->SetProjType((PROJ_TYPE)i);

                    // reset rotation on projection change
                    obj->GetTransform()->SetLocalRotation(Vec3(0.f, 0.f, 0.f));
                }

                if (isSelected)
                    ImGui::SetItemDefaultFocus();
            }

            ImGui::EndCombo();
        }

        if (pCam->GetProjType() == PROJ_TYPE::PERSPECTIVE)
        {
            float fov = pCam->GetFOV();
            float Degree = XMConvertToDegrees(fov);
            if (ImGui::DragFloat(ImGui_LabelPrefix("FOV").c_str(), &Degree, XM_PI / 18.f)) // step: 10 deg
                pCam->SetFOV(XMConvertToRadians(Degree));
        }

        if (pCam->GetProjType() == PROJ_TYPE::ORTHOGRAPHIC)
        {
            float scale = pCam->GetScale();
            if (ImGui::DragFloat(ImGui_LabelPrefix("Scale").c_str(), &scale, 0.01f, 1e-5f, 1000.f))
                pCam->SetScale(scale);
        }

        // Near Far
        float Near = pCam->GetNear();
        float Far = pCam->GetFar();
        float offset = 0.1f;

        if (ImGui::DragFloat(ImGui_LabelPrefix("Near").c_str(), &Near, 1.f, 1.f, Far - offset))
        {
            if (Near >= Far)
                Near = Far - offset;

            pCam->SetNear(Near);
        }

        if (ImGui::DragFloat(ImGui_LabelPrefix("Far").c_str(), &Far, 1.f, Near + offset, 10000.f))
        {
            if (Far <= Near)
                Far = Near + offset;

            pCam->SetFar(Far);
        }

        // Layer Check
        UINT LayerMask = pCam->GetLayerMask();
        if (ImGui::BeginCombo(ImGui_LabelPrefix("Layer Mask").c_str(), "Select"))
        {
            Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();

            for (int i = 0; i < LAYER_MAX; i++)
            {
                bool bCheck = LayerMask & (1 << i);

                if (ImGui::Checkbox(ToString(pCurLevel->GetLayer(i)->GetName()).c_str(), &bCheck))
                {
                    pCam->LayerMask(i, bCheck);
                }
            }

            ImGui::EndCombo();
        }

        // priority
        int priority = pCam->GetCameraPriority();
        if (ImGui::InputInt(ImGui_LabelPrefix("Camera Pritority").c_str(), &priority))
            pCam->SetCameraPriority(priority);

        // HDRI
        bool bHDRI = pCam->IsHDRI();
        if (ImGui::Checkbox(ImGui_LabelPrefix("HDRI").c_str(), &bHDRI))
            pCam->SetHDRI(bHDRI);

        ImGui::TreePop();
    }
}

void Outliner::DrawRigidbody2D(GameObject* obj)
{
    Rigidbody2D* pRigidbody = obj->GetRigidbody2D();
    if (nullptr == pRigidbody)
        return;

    bool open =
        ImGui::TreeNodeEx((void*)typeid(Rigidbody2D).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::RIGIDBODY2D]);

    ComponentSettingsButton(pRigidbody);

    if (open)
    {
        // =======================
        // Type
        // =======================
        static vector<string> bodyTypes = {
            "Dynamic",
            "Kinematic",
            "Static",
        };

        static string CurbodyType = bodyTypes[(UINT)pRigidbody->GetBodyType()];

        CurbodyType = bodyTypes[(UINT)pRigidbody->GetBodyType()];

        if (ImGui_ComboUI(ImGui_LabelPrefix("Body Type").c_str(), CurbodyType, bodyTypes))
        {
            if (bodyTypes[0] == CurbodyType)
                pRigidbody->SetBodyType(BODY_TYPE::Dynamic);
            else if (bodyTypes[1] == CurbodyType)
                pRigidbody->SetBodyType(BODY_TYPE::Kinematic);
            else if (bodyTypes[2] == CurbodyType)
                pRigidbody->SetBodyType(BODY_TYPE::Static);
        }

        bool bSimulated = pRigidbody->IsSimulated();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Simulated").c_str(), &bSimulated))
            pRigidbody->SetSimulated(bSimulated);

        bool bAutoMass = pRigidbody->IsUseAutoMass();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Use Auto Mass").c_str(), &bAutoMass))
            pRigidbody->SetAutoMass(bAutoMass);

        float Mass = pRigidbody->GetMass();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Mass").c_str(), &Mass, 0.01f))
            pRigidbody->SetMass(Mass);

        float LinearDrag = pRigidbody->GetLinearDrag();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Linear Drag").c_str(), &LinearDrag, 0.01f))
            pRigidbody->SetLinearDrag(LinearDrag);

        float AngularDrag = pRigidbody->GetAngularDrag();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Angular Drag").c_str(), &AngularDrag, 0.01f))
            pRigidbody->SetAngularDrag(AngularDrag);

        float GravityScale = pRigidbody->GetGravityScale();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Gravity Scale").c_str(), &GravityScale, 0.01f))
            pRigidbody->SetGravityScale(GravityScale);

        bool bFreezeRotation = pRigidbody->IsFreezeRotation();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Freeze Rotation Z").c_str(), &bFreezeRotation))
            pRigidbody->SetFreezeRotation(bFreezeRotation);

        ImGui::TreePop();
    }
}

void Outliner::DrawBoxCollider2D(GameObject* obj)
{
    BoxCollider2D* pBoxCol = obj->GetBoxCollider2D();
    if (nullptr == pBoxCol)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(BoxCollider2D).hash_code(), m_defaultTreeNodeFlag,
                                  COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::BOXCOLLIDER2D]);

    ComponentSettingsButton(pBoxCol);

    if (open)
    {
        // Physics2D Material
        string MtrlName = string();
        Ptr<Physics2DMaterial> pMtrl = pBoxCol->GetMaterial();

        if (nullptr != pMtrl)
            MtrlName = ToString(pMtrl->GetName());

        ImGui_InputText("Material", MtrlName);

        // Drag & Drop
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
            {
                string name = (char*)payload->Data;
                name.resize(payload->DataSize);
                pBoxCol->SetMaterial(AssetMgr::GetInst()->FindAsset<Physics2DMaterial>(ToWstring(name)));
            }

            ImGui::EndDragDropTarget();
        }

        bool bTrigger = pBoxCol->IsTrigger();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Is Trigger").c_str(), &bTrigger))
            pBoxCol->SetTrigger(bTrigger);

        Vec2 Offset = pBoxCol->GetOffset();
        if (ImGui::DragFloat2(ImGui_LabelPrefix("Offset").c_str(), &Offset.x, 0.01f))
            pBoxCol->SetOffset(Offset);

        Vec2 Size = pBoxCol->GetSize();
        if (ImGui::DragFloat2(ImGui_LabelPrefix("Size").c_str(), &Size.x, 0.01f, 1e-3f, D3D11_FLOAT32_MAX))
            pBoxCol->SetSize(Size);

        ImGui::Separator();

        if (ImGui_AlignButton("Physics2D Material Editor", 1.f))
        {
            EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::PHYSICS2D_MATERIAL, true);
            EditorMgr::GetInst()->GetPhysics2DMaterialEditor()->SetMaterial(pMtrl);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawCircleCollider2D(GameObject* obj)
{
    CircleCollider2D* pCircleCol = obj->GetCircleCollider2D();
    if (nullptr == pCircleCol)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(CircleCollider2D).hash_code(), m_defaultTreeNodeFlag,
                                  COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::CIRCLECOLLIDER2D]);

    ComponentSettingsButton(pCircleCol);

    if (open)
    {
        // Physics2D Material
        string MtrlName = string();
        Ptr<Physics2DMaterial> pMtrl = pCircleCol->GetMaterial();

        if (nullptr != pMtrl)
            MtrlName = ToString(pMtrl->GetName());

        ImGui_InputText("Material", MtrlName);

        // Drag & Drop
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
            {
                string name = (char*)payload->Data;
                name.resize(payload->DataSize);
                pCircleCol->SetMaterial(AssetMgr::GetInst()->FindAsset<Physics2DMaterial>(ToWstring(name)));
            }

            ImGui::EndDragDropTarget();
        }

        bool bTrigger = pCircleCol->IsTrigger();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Is Trigger").c_str(), &bTrigger))
            pCircleCol->SetTrigger(bTrigger);

        Vec2 Offset = pCircleCol->GetOffset();
        if (ImGui::DragFloat2(ImGui_LabelPrefix("Offset").c_str(), &Offset.x, 0.01f))
            pCircleCol->SetOffset(Offset);

        float Radius = pCircleCol->GetRadius();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Radius").c_str(), &Radius, 0.01f, 1e-3f, D3D11_FLOAT32_MAX))
            pCircleCol->SetRadius(Radius);

        ImGui::Separator();

        if (ImGui_AlignButton("Physics2D Material Editor", 1.f))
        {
            EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::PHYSICS2D_MATERIAL, true);
            EditorMgr::GetInst()->GetPhysics2DMaterialEditor()->SetMaterial(pMtrl);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawPolygonCollider2D(GameObject* obj)
{
    PolygonCollider2D* pPloyCol = obj->GetPolygonCollider2D();
    if (nullptr == pPloyCol)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(PolygonCollider2D).hash_code(), m_defaultTreeNodeFlag,
                                  COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::POLYGONCOLLIDER2D]);

    ComponentSettingsButton(pPloyCol);

    if (open)
    {
        // Physics2D Material
        string MtrlName = string();
        Ptr<Physics2DMaterial> pMtrl = pPloyCol->GetMaterial();

        if (nullptr != pMtrl)
            MtrlName = ToString(pMtrl->GetName());

        ImGui_InputText("Material", MtrlName);

        // Drag & Drop
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
            {
                string name = (char*)payload->Data;
                name.resize(payload->DataSize);
                pPloyCol->SetMaterial(AssetMgr::GetInst()->FindAsset<Physics2DMaterial>(ToWstring(name)));
            }

            ImGui::EndDragDropTarget();
        }

        bool bTrigger = pPloyCol->IsTrigger();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Is Trigger").c_str(), &bTrigger))
            pPloyCol->SetTrigger(bTrigger);

        Vec2 Offset = pPloyCol->GetOffset();
        if (ImGui::DragFloat2(ImGui_LabelPrefix("Offset").c_str(), &Offset.x, 0.01f))
            pPloyCol->SetOffset(Offset);

        const vector<Vec2>& points = pPloyCol->GetPoints();

        int size = (int)points.size();
        if (ImGui::InputInt(ImGui_LabelPrefix("Size").c_str(), &size))
            pPloyCol->PointReSize(size);

        for (size_t i = 0; i < points.size(); i++)
        {
            Vec2 Point = points[i];
            string Label = "Element ";
            Label += std::to_string(i);
            if (ImGui::DragFloat2(ImGui_LabelPrefix(Label.c_str()).c_str(), &Point.x, 0.01f))
                pPloyCol->SetPoint((int)i, Point);
        }

        ImGui::Separator();

        if (ImGui_AlignButton("Physics2D Material Editor", 1.f))
        {
            EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::PHYSICS2D_MATERIAL, true);
            EditorMgr::GetInst()->GetPhysics2DMaterialEditor()->SetMaterial(pMtrl);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawEdgeCollider2D(GameObject* obj)
{
    EdgeCollider2D* pEdgeCol = obj->GetEdgeCollider2D();
    if (nullptr == pEdgeCol)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(EdgeCollider2D).hash_code(), m_defaultTreeNodeFlag,
                                  COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::EDGECOLLIDER2D]);

    ComponentSettingsButton(pEdgeCol);

    if (open)
    {
        // Physics2D Material
        string MtrlName = string();
        Ptr<Physics2DMaterial> pMtrl = pEdgeCol->GetMaterial();

        if (nullptr != pMtrl)
            MtrlName = ToString(pMtrl->GetName());

        ImGui_InputText("Material", MtrlName);

        // Drag & Drop
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
            {
                string name = (char*)payload->Data;
                name.resize(payload->DataSize);
                pEdgeCol->SetMaterial(AssetMgr::GetInst()->FindAsset<Physics2DMaterial>(ToWstring(name)));
            }

            ImGui::EndDragDropTarget();
        }

        bool bTrigger = pEdgeCol->IsTrigger();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Is Trigger").c_str(), &bTrigger))
            pEdgeCol->SetTrigger(bTrigger);

        Vec2 Offset = pEdgeCol->GetOffset();
        if (ImGui::DragFloat2(ImGui_LabelPrefix("Offset").c_str(), &Offset.x, 0.01f))
            pEdgeCol->SetOffset(Offset);

        float EdgeRadius = pEdgeCol->GetEdgeRadius();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Edge Radius").c_str(), &EdgeRadius, 0.01f))
            pEdgeCol->SetEdgeRadius(EdgeRadius);

        Vec2 StartPoint = pEdgeCol->GetStartPoint();
        if (ImGui::DragFloat2(ImGui_LabelPrefix("Start Point").c_str(), &StartPoint.x, 0.01f))
            pEdgeCol->SetStartPoint(StartPoint);

        Vec2 EndPoint = pEdgeCol->GetEndPoint();
        if (ImGui::DragFloat2(ImGui_LabelPrefix("End Point").c_str(), &EndPoint.x, 0.01f))
            pEdgeCol->SetEndPoint(EndPoint);

        bool bUseAdjacentStartPoint = pEdgeCol->IsUseAdjacentStartPoint();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Use Adjacent Start Point").c_str(), &bUseAdjacentStartPoint))
            pEdgeCol->SetUseAdjacentStartPoint(bUseAdjacentStartPoint);

        if (bUseAdjacentStartPoint)
        {
            Vec2 AdjacentStartPoint = pEdgeCol->GetAdjacentStartPoint();
            if (ImGui::DragFloat2(ImGui_LabelPrefix("Adjacent Start Point").c_str(), &AdjacentStartPoint.x, 0.01f))
                pEdgeCol->SetAdjacentStartPoint(AdjacentStartPoint);
        }

        bool bUseAdjacentEndPoint = pEdgeCol->IsUseAdjacentEndPoint();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Use Adjacent End Point").c_str(), &bUseAdjacentEndPoint))
            pEdgeCol->SetUseAdjacentEndPoint(bUseAdjacentStartPoint);

        if (bUseAdjacentEndPoint)
        {
            Vec2 AdjacentEndPoint = pEdgeCol->GetAdjacentEndPoint();
            if (ImGui::DragFloat2(ImGui_LabelPrefix("Adjacent End Point").c_str(), &AdjacentEndPoint.x, 0.01f))
                pEdgeCol->SetAdjacentEndPoint(AdjacentEndPoint);
        }

        ImGui::Separator();

        if (ImGui_AlignButton("Physics2D Material Editor", 1.f))
        {
            EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::PHYSICS2D_MATERIAL, true);
            EditorMgr::GetInst()->GetPhysics2DMaterialEditor()->SetMaterial(pMtrl);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawRigidbody(GameObject* obj)
{
    Rigidbody* pRigidbody = obj->GetRigidbody();
    if (nullptr == pRigidbody)
        return;

    bool open =
        ImGui::TreeNodeEx((void*)typeid(Rigidbody).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::RIGIDBODY]);

    ComponentSettingsButton(pRigidbody);

    if (open)
    {
        float Mass = pRigidbody->GetMass();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Mass").c_str(), &Mass, 0.01f, 0.01f, D3D11_FLOAT32_MAX))
            pRigidbody->SetMass(Mass);

        float Drag = pRigidbody->GetDrag();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Drag").c_str(), &Drag, 0.01f, 0.f, D3D11_FLOAT32_MAX))
            pRigidbody->SetDrag(Drag);

        float AngularDrag = pRigidbody->GetAngularDrag();
        if (ImGui::DragFloat(ImGui_LabelPrefix("AngularDrag").c_str(), &AngularDrag, 0.01f, 0.f, D3D11_FLOAT32_MAX))
            pRigidbody->SetAngularDrag(AngularDrag);

        bool bGravity = pRigidbody->IsUseGravity();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Use Gravity").c_str(), &bGravity))
            pRigidbody->SetUseGravity(bGravity);

        bool bKinematic = pRigidbody->IsKinematic();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Kinematic").c_str(), &bKinematic))
            pRigidbody->SetKinematic(bKinematic);

        static vector<string> vecCollisionDetection = {
            "Discrete",
            "Continuous",
            "Continuous Specutive",
        };

        static string CurCollisionDetection = vecCollisionDetection[(UINT)pRigidbody->GetCollisionDetectionType()];

        CurCollisionDetection = vecCollisionDetection[(UINT)pRigidbody->GetCollisionDetectionType()];

        if (ImGui_ComboUI(ImGui_LabelPrefix("Collision Detection").c_str(), CurCollisionDetection, vecCollisionDetection))
        {
            if (vecCollisionDetection[0] == CurCollisionDetection)
                pRigidbody->SetCollisionDetectionType(CollisionDetection_TYPE::Discrete);
            else if (vecCollisionDetection[1] == CurCollisionDetection)
                pRigidbody->SetCollisionDetectionType(CollisionDetection_TYPE::Continuous);
            else if (vecCollisionDetection[2] == CurCollisionDetection)
                pRigidbody->SetCollisionDetectionType(CollisionDetection_TYPE::ContinuousSpecutive);
        }

        // Constraints
        if (ImGui::TreeNodeEx("##RigidbodyConstraints", m_defaultTreeNodeFlag, "Constraints"))
        {
            // Rotation
            ImGui_LabelPrefix("Freeze Position");
            ImGui::SameLine();

            bool bFreezePositionX = pRigidbody->IsFreezePosition(AXIS_TYPE::X);
            if (ImGui::Checkbox("X##FreezePosition", &bFreezePositionX))
                pRigidbody->SetFreezePosition(AXIS_TYPE::X, bFreezePositionX);

            ImGui::SameLine();

            bool bFreezePositionY = pRigidbody->IsFreezePosition(AXIS_TYPE::Y);
            if (ImGui::Checkbox("Y##FreezePosition", &bFreezePositionY))
                pRigidbody->SetFreezePosition(AXIS_TYPE::Y, bFreezePositionY);

            ImGui::SameLine();

            bool bFreezePositionZ = pRigidbody->IsFreezePosition(AXIS_TYPE::Z);
            if (ImGui::Checkbox("Z##FreezePosition", &bFreezePositionZ))
                pRigidbody->SetFreezePosition(AXIS_TYPE::Z, bFreezePositionZ);

            // Rotation
            ImGui_LabelPrefix("Freeze Rotation");
            ImGui::SameLine();

            bool bFreezeRotationX = pRigidbody->IsFreezeRotation(AXIS_TYPE::X);
            if (ImGui::Checkbox("X##FreezeRotation", &bFreezeRotationX))
                pRigidbody->SetFreezeRotation(AXIS_TYPE::X, bFreezeRotationX);

            ImGui::SameLine();

            bool bFreezeRotationY = pRigidbody->IsFreezeRotation(AXIS_TYPE::Y);
            if (ImGui::Checkbox("Y##FreezeRotation", &bFreezeRotationY))
                pRigidbody->SetFreezeRotation(AXIS_TYPE::Y, bFreezeRotationY);

            ImGui::SameLine();

            bool bFreezeRotationZ = pRigidbody->IsFreezeRotation(AXIS_TYPE::Z);
            if (ImGui::Checkbox("Z##FreezeRotation", &bFreezeRotationZ))
                pRigidbody->SetFreezeRotation(AXIS_TYPE::Z, bFreezeRotationZ);

            ImGui::TreePop();
        }

        // Info
        if (ImGui::TreeNodeEx("##RigidbodyInfo", m_defaultTreeNodeFlag, "Info"))
        {
            float Speed = pRigidbody->GetSpeed();
            ImGui::InputFloat(ImGui_LabelPrefix("Speed").c_str(), &Speed, 0.f, 0.f, "%.3f", ImGuiInputTextFlags_ReadOnly);

            Vec3 Vel = pRigidbody->GetVelocity();
            ImGui::InputFloat3(ImGui_LabelPrefix("Velocity").c_str(), &Vel.x, "%.3f", ImGuiInputTextFlags_ReadOnly);

            Vec3 AngularVel = pRigidbody->GetAngularVelocity();
            ImGui::InputFloat3(ImGui_LabelPrefix("Angular Velocity").c_str(), &AngularVel.x, "%.3f", ImGuiInputTextFlags_ReadOnly);

            Vec3 InertiaTensor = pRigidbody->GetInertiaTensor();
            ImGui::InputFloat3(ImGui_LabelPrefix("Inertia Tensor").c_str(), &InertiaTensor.x, "%.3f", ImGuiInputTextFlags_ReadOnly);

            Vec3 LocalCenterOfMass = pRigidbody->GetLocalCenterOfMass();
            ImGui::InputFloat3(ImGui_LabelPrefix("Local Center Of Mass").c_str(), &LocalCenterOfMass.x, "%.3f", ImGuiInputTextFlags_ReadOnly);

            string SleepStr = pRigidbody->IsSleeping() ? "Asleep" : "Awake";
            ImGui_InputText("Sleep State", SleepStr);

            ImGui::TreePop();
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawBoxCollider(GameObject* obj)
{
    BoxCollider* pBoxCol = obj->GetBoxCollider();
    if (nullptr == pBoxCol)
        return;

    bool open =
        ImGui::TreeNodeEx((void*)typeid(BoxCollider).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::BOXCOLLIDER]);

    ComponentSettingsButton(pBoxCol);

    if (open)
    {
        bool bTrigger = pBoxCol->IsTrigger();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Is Trigger").c_str(), &bTrigger))
            pBoxCol->SetTrigger(bTrigger);

        // Physic Material
        string MtrlName = string();
        Ptr<PhysicMaterial> pMtrl = pBoxCol->GetMaterial();

        if (nullptr != pMtrl)
            MtrlName = ToString(pMtrl->GetName());

        ImGui_InputText("Material", MtrlName);

        // Drag & Drop
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
            {
                string name = (char*)payload->Data;
                name.resize(payload->DataSize);
                pBoxCol->SetMaterial(AssetMgr::GetInst()->FindAsset<PhysicMaterial>(ToWstring(name)));
            }

            ImGui::EndDragDropTarget();
        }

        Vec3 Center = pBoxCol->GetCenter();
        if (ImGui::DragFloat3(ImGui_LabelPrefix("Center").c_str(), &Center.x, 0.01f))
            pBoxCol->SetCenter(Center);

        Vec3 Size = pBoxCol->GetSize();
        if (ImGui::DragFloat3(ImGui_LabelPrefix("Size").c_str(), &Size.x, 0.01f))
            pBoxCol->SetSize(Size);

        ImGui::Separator();

        if (ImGui_AlignButton("Physic Material Editor", 1.f))
        {
            EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::PHYSIC_MATERIAL, true);
            EditorMgr::GetInst()->GetPhysicMaterialEditor()->SetMaterial(pMtrl);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawSphereCollider(GameObject* obj)
{
    SphereCollider* pSphereCol = obj->GetSphereCollider();
    if (nullptr == pSphereCol)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(SphereCollider).hash_code(), m_defaultTreeNodeFlag,
                                  COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::SPHERECOLLIDER]);

    ComponentSettingsButton(pSphereCol);

    if (open)
    {
        bool bTrigger = pSphereCol->IsTrigger();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Is Trigger").c_str(), &bTrigger))
            pSphereCol->SetTrigger(bTrigger);

        // Physic Material
        string MtrlName = string();
        Ptr<PhysicMaterial> pMtrl = pSphereCol->GetMaterial();

        if (nullptr != pMtrl)
            MtrlName = ToString(pMtrl->GetName());

        ImGui_InputText("Material", MtrlName);

        // Drag & Drop
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
            {
                string name = (char*)payload->Data;
                name.resize(payload->DataSize);
                pSphereCol->SetMaterial(AssetMgr::GetInst()->FindAsset<PhysicMaterial>(ToWstring(name)));
            }

            ImGui::EndDragDropTarget();
        }

        Vec3 Center = pSphereCol->GetCenter();
        if (ImGui::DragFloat3(ImGui_LabelPrefix("Center").c_str(), &Center.x, 0.01f))
            pSphereCol->SetCenter(Center);

        float Radius = pSphereCol->GetRadius();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Radius").c_str(), &Radius, 0.01f, 0.f, D3D11_FLOAT32_MAX))
            pSphereCol->SetRadius(Radius);

        ImGui::Separator();

        if (ImGui_AlignButton("Physic Material Editor", 1.f))
        {
            EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::PHYSIC_MATERIAL, true);
            EditorMgr::GetInst()->GetPhysicMaterialEditor()->SetMaterial(pMtrl);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawCapsuleCollider(GameObject* obj)
{
    CapsuleCollider* pCapsuleCollider = obj->GetCapsuleCollider();
    if (nullptr == pCapsuleCollider)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(CapsuleCollider).hash_code(), m_defaultTreeNodeFlag,
                                  COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::CAPSULECOLLIDER]);

    ComponentSettingsButton(pCapsuleCollider);

    if (open)
    {
        bool bTrigger = pCapsuleCollider->IsTrigger();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Is Trigger").c_str(), &bTrigger))
            pCapsuleCollider->SetTrigger(bTrigger);

        // Physic Material
        string MtrlName = string();
        Ptr<PhysicMaterial> pMtrl = pCapsuleCollider->GetMaterial();

        if (nullptr != pMtrl)
            MtrlName = ToString(pMtrl->GetName());

        ImGui_InputText("Material", MtrlName);

        // Drag & Drop
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
            {
                string name = (char*)payload->Data;
                name.resize(payload->DataSize);
                pCapsuleCollider->SetMaterial(AssetMgr::GetInst()->FindAsset<PhysicMaterial>(ToWstring(name)));
            }

            ImGui::EndDragDropTarget();
        }

        Vec3 Center = pCapsuleCollider->GetCenter();
        if (ImGui::DragFloat3(ImGui_LabelPrefix("Center").c_str(), &Center.x, 0.01f))
            pCapsuleCollider->SetCenter(Center);

        float Radius = pCapsuleCollider->GetRadius();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Radius").c_str(), &Radius, 0.01f, 0.f, D3D11_FLOAT32_MAX))
            pCapsuleCollider->SetRadius(Radius);

        float Height = pCapsuleCollider->GetHeight();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Height").c_str(), &Height, 0.01f, 0.f, D3D11_FLOAT32_MAX))
            pCapsuleCollider->SetHeight(Height);

        static vector<string> vecAxis = {
            "X-Axis",
            "Y-Axis",
            "Z-Axis",
        };

        static string CurAxis = vecAxis[(UINT)pCapsuleCollider->GetAxisDirection()];

        CurAxis = vecAxis[(UINT)pCapsuleCollider->GetAxisDirection()];

        if (ImGui_ComboUI(ImGui_LabelPrefix("Direction").c_str(), CurAxis, vecAxis))
        {
            if (vecAxis[0] == CurAxis)
                pCapsuleCollider->SetAxisDirection(AXIS_TYPE::X);
            else if (vecAxis[1] == CurAxis)
                pCapsuleCollider->SetAxisDirection(AXIS_TYPE::Y);
            else if (vecAxis[2] == CurAxis)
                pCapsuleCollider->SetAxisDirection(AXIS_TYPE::Z);
        }

        ImGui::Separator();

        if (ImGui_AlignButton("Physic Material Editor", 1.f))
        {
            EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::PHYSIC_MATERIAL, true);
            EditorMgr::GetInst()->GetPhysicMaterialEditor()->SetMaterial(pMtrl);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawMeshCollider(GameObject* obj)
{
    MeshCollider* pMeshCollider = obj->GetMeshCollider();
    if (nullptr == pMeshCollider)
        return;

    bool open =
        ImGui::TreeNodeEx((void*)typeid(MeshCollider).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::MESHCOLLIDER]);

    ComponentSettingsButton(pMeshCollider);

    if (open)
    {
        // Convex
        bool bConvex = pMeshCollider->IsConvex();
        ImGui::Checkbox(ImGui_LabelPrefix("Convex").c_str(), &bConvex);
        pMeshCollider->SetConvex(bConvex);

        // Trigger
        bool bTrigger = pMeshCollider->IsTrigger();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Is Trigger").c_str(), &bTrigger))
            pMeshCollider->SetTrigger(bTrigger);

        // Physic Material
        string MtrlName = string();
        Ptr<PhysicMaterial> pMtrl = pMeshCollider->GetMaterial();

        if (nullptr != pMtrl)
            MtrlName = ToString(pMtrl->GetName());

        ImGui_InputText("Material", MtrlName);

        // Drag & Drop
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
            {
                string name = (char*)payload->Data;
                name.resize(payload->DataSize);
                pMeshCollider->SetMaterial(AssetMgr::GetInst()->FindAsset<PhysicMaterial>(ToWstring(name)));
            }

            ImGui::EndDragDropTarget();
        }

        // Mesh
        string MeshName = string();
        Ptr<Mesh> pMesh = pMeshCollider->GetMesh();

        if (nullptr != pMesh)
            MeshName = ToString(pMesh->GetName());

        ImGui_InputText("Mesh", MeshName);

        // Drag & Drop
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
            {
                string name = (char*)payload->Data;
                name.resize(payload->DataSize);
                pMeshCollider->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(ToWstring(name)));
            }

            ImGui::EndDragDropTarget();
        }

        ImGui::Separator();

        if (ImGui_AlignButton("Physic Material Editor", 1.f))
        {
            EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::PHYSIC_MATERIAL, true);
            EditorMgr::GetInst()->GetPhysicMaterialEditor()->SetMaterial(pMtrl);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawCharacterController(GameObject* obj)
{
    CharacterController* pCharacterController = obj->GetCharacterController();
    if (nullptr == pCharacterController)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(CharacterController).hash_code(), m_defaultTreeNodeFlag,
                                  COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::CHARACTERCONTROLLER]);

    ComponentSettingsButton(pCharacterController);

    if (open)
    {
        float SlopeLimit = pCharacterController->GetSlopeLimit();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Slope Limit").c_str(), &SlopeLimit, 0.1f, 0.f, 90.f))
            pCharacterController->SetSlopeLimit(SlopeLimit);

        float StepOffset = pCharacterController->GetStepOffset();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Step Offset").c_str(), &StepOffset, 0.01f, 0.f, D3D11_FLOAT32_MAX))
        {
            if (StepOffset > pCharacterController->GetHeight())
                StepOffset = pCharacterController->GetHeight();

            pCharacterController->SetStepOffset(StepOffset);
        }

        float SkinWitdh = pCharacterController->GetSkinWidth();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Skin Witdh").c_str(), &SkinWitdh, 0.01f, 0.01f, D3D11_FLOAT32_MAX))
            pCharacterController->SetSkinWidth(SkinWitdh);

        float MinMoveDistance = pCharacterController->GetMinMoveDistance();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Min Move Distance").c_str(), &MinMoveDistance, 0.01f, 0.f, D3D11_FLOAT32_MAX))
            pCharacterController->SetMinMoveDistance(MinMoveDistance);

        Vec3 Center = pCharacterController->GetCenter();
        if (ImGui::DragFloat3(ImGui_LabelPrefix("Center").c_str(), &Center.x, 0.01f))
            pCharacterController->SetCenter(Center);

        float Radius = pCharacterController->GetRadius();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Radius").c_str(), &Radius, 0.01f, 0.01f, D3D11_FLOAT32_MAX))
            pCharacterController->SetRadius(Radius);

        float Height = pCharacterController->GetHeight();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Height").c_str(), &Height, 0.01f, 0.01f, D3D11_FLOAT32_MAX))
            pCharacterController->SetHeight(Height);

        ImGui::TreePop();
    }
}

void Outliner::DrawSoundListener(GameObject* obj)
{
    SoundListener* pSoundListener = obj->GetSoundListener();
    if (nullptr == pSoundListener)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(SoundListener).hash_code(), m_defaultTreeNodeFlag,
                                  COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::SOUNDLISTENER]);

    ComponentSettingsButton(pSoundListener);

    if (open)
    {
        ImGui::TreePop();
    }
}

void Outliner::DrawMeshRender(GameObject* obj)
{
    // MeshRender
    MeshRender* pMeshRender = obj->GetMeshRender();
    if (nullptr == pMeshRender)
        return;

    bool open =
        ImGui::TreeNodeEx((void*)typeid(MeshRender).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::MESHRENDER]);

    ComponentSettingsButton(pMeshRender);

    if (open)
    {
        // Enabled
        bool bEnabled = pMeshRender->IsEnabled();
        ImGui::Checkbox(ImGui_LabelPrefix("Enabled").c_str(), &bEnabled);
        pMeshRender->SetEnabled(bEnabled);

        // Use Frustum Check
        bool bFrustumCheck = pMeshRender->IsFrustumCheck();
        ImGui::Checkbox(ImGui_LabelPrefix("Use Frustum Check").c_str(), &bFrustumCheck);
        pMeshRender->SetFrustumCheck(bFrustumCheck);

        // Bounding Radius
        float BoundingRadius = pMeshRender->GetBoundingRadius();
        ImGui::DragFloat(ImGui_LabelPrefix("Bounding Radius").c_str(), &BoundingRadius, 1.f, 0.f, D3D11_FLOAT32_MAX);
        pMeshRender->SetBoundingRadius(BoundingRadius);

        // Cast Shadow
        bool bCastShadow = pMeshRender->IsCastShadow();
        ImGui::Checkbox(ImGui_LabelPrefix("Cast Shadows").c_str(), &bCastShadow);
        pMeshRender->SetCastShadow(bCastShadow);

        // Motion Blur
        bool bMotionBlur = pMeshRender->IsUseMotionBlur();
        ImGui::Checkbox(ImGui_LabelPrefix("Motion Blur").c_str(), &bMotionBlur);
        pMeshRender->SetUseMotionBlur(bMotionBlur);

        Ptr<Mesh> pMesh = pMeshRender->GetMesh();

        // Mesh
        if (ImGui::TreeNodeEx((void*)typeid(Mesh).hash_code(), m_defaultTreeNodeFlag, "Mesh"))
        {
            string name;
            if (nullptr != pMesh)
                name = ToString(pMesh->GetName());

            ImGui_InputText("Mesh", name);

            // Drag & Drop
            if (ImGui::BeginDragDropTarget())
            {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
                {
                    string name = (char*)payload->Data;
                    name.resize(payload->DataSize);
                    std::filesystem::path AssetPath = name;

                    if (L".mdat" == AssetPath.extension())
                    {
                        pMeshRender->SetMeshData(AssetMgr::GetInst()->FindAsset<MeshData>(ToWstring(name)));
                    }
                    else
                    {
                        pMeshRender->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(ToWstring(name)));
                    }

                    pMesh = pMeshRender->GetMesh();
                }

                ImGui::EndDragDropTarget();
            }

            // Delete Mesh Popup
            ImGui::OpenPopupOnItemClick("Mesh##OutlinerMeshRender", ImGuiPopupFlags_MouseButtonRight);

            if (ImGui::BeginPopup("Mesh##OutlinerMeshRender"))
            {
                if (ImGui::MenuItem("Delete Mesh"))
                {
                    pMeshRender->SetMesh(nullptr);
                    pMesh = nullptr;
                }

                ImGui::EndPopup();
            }

            ImGui::TreePop();
        }

        if (nullptr != pMesh)
        {
            // Material
            if (ImGui::TreeNodeEx((void*)typeid(Material).hash_code(), m_defaultTreeNodeFlag, "Material"))
            {
                for (UINT i = 0; i < pMesh->GetSubsetCount(); ++i)
                {
                    Ptr<Material> pCurMtrl = pMeshRender->GetMaterial(i);

                    string CurMtrlname;
                    if (nullptr != pCurMtrl)
                    {
                        CurMtrlname = ToString(pCurMtrl->GetName());
                    }

                    ImGui_InputText(ToString(pMesh->GetIBName(i)).c_str(), CurMtrlname);

                    // Drag & Drop
                    if (ImGui::BeginDragDropSource())
                    {
                        ImGui::Text("%s", CurMtrlname.c_str(), CurMtrlname.size());

                        ImGui::SetDragDropPayload("MESHRENDER_MATERIAL", CurMtrlname.c_str(), CurMtrlname.size());
                        ImGui::EndDragDropSource();
                    }

                    // Drag & Drop
                    if (ImGui::BeginDragDropTarget())
                    {
                        const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS");
                        if (!payload)
                            payload = ImGui::AcceptDragDropPayload("MESHRENDER_MATERIAL");

                        if (payload)
                        {
                            string name = (char*)payload->Data;
                            name.resize(payload->DataSize);
                            pMeshRender->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(ToWstring(name)), i);
                        }

                        ImGui::EndDragDropTarget();
                    }

                    // Delete Material Popup
                    string MtrlPopupStr = "Material";
                    MtrlPopupStr += to_string(i);
                    MtrlPopupStr += "##OutlinerMeshRender";
                    ImGui::OpenPopupOnItemClick(MtrlPopupStr.c_str(), ImGuiPopupFlags_MouseButtonRight);

                    if (ImGui::BeginPopup(MtrlPopupStr.c_str()))
                    {
                        if (ImGui::MenuItem("Delete Material"))
                        {
                            pMeshRender->SetMaterial(nullptr, i);
                        }

                        ImGui::EndPopup();
                    }

                    string MtrlEditorStr = "Material ";
                    MtrlEditorStr += std::to_string(i);
                    MtrlEditorStr += " Editor";
                    if (ImGui_AlignButton(MtrlEditorStr.c_str(), 1.f))
                    {
                        EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::MATERIAL, true);
                        EditorMgr::GetInst()->GetMaterialEditor()->SetMaterial(pCurMtrl);
                    }
                }

                ImGui::TreePop();
            }
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawTileMap(GameObject* obj)
{
    TileMap* pTilemap = obj->GetTileMap();
    if (nullptr == pTilemap)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(TileMap).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::TILEMAP]);

    ComponentSettingsButton(pTilemap);

    if (open)
    {
        Ptr<Mesh> pMesh = pTilemap->GetMesh();
        Ptr<Material> pMaterial = pTilemap->GetMaterial(0);

        // Mesh
        if (ImGui::TreeNodeEx((void*)typeid(Mesh).hash_code(), m_defaultTreeNodeFlag, "Mesh"))
        {
            string name;
            if (nullptr != pMesh)
                name = ToString(pMesh->GetName());

            ImGui_InputText("Mesh", name);

            ImGui::TreePop();
        }

        // Material
        if (ImGui::TreeNodeEx((void*)typeid(Material).hash_code(), m_defaultTreeNodeFlag, "Material"))
        {
            string name;
            if (nullptr != pMaterial)
                name = ToString(pMaterial->GetName());

            ImGui_InputText("Material", name);

            ImGui::TreePop();
        }

        // TileMap
        if (ImGui::TreeNodeEx("TileMap Info", m_defaultTreeNodeFlag, "TileMap Info"))
        {
            int TileCountX = pTilemap->GetTileCountX();
            int TileCountY = pTilemap->GetTileCountY();
            Vec2 TileRenderSize = pTilemap->GetTileRenderSize();
            Ptr<Texture> pTileAtlas = pTilemap->GetTileAtlas();
            Vec2 TilePixelSize = pTilemap->GetTilePixelSize();

            ImGui::InputInt(ImGui_LabelPrefix("Tile Count X").c_str(), &TileCountX, 1, 100, ImGuiInputTextFlags_ReadOnly);
            ImGui::InputInt(ImGui_LabelPrefix("Tile Count Y").c_str(), &TileCountY, 1, 100, ImGuiInputTextFlags_ReadOnly);
            ImGui::DragFloat2(ImGui_LabelPrefix("Tile Render Size").c_str(), &TileRenderSize.x, 0.f, 0.f, 0.f, "%.3f", ImGuiInputTextFlags_ReadOnly);

            if (nullptr != pTileAtlas)
            {
                char buffer[256];
                memset(buffer, 0, sizeof(buffer));
                string name = ToString(pTileAtlas->GetKey());
                strcpy_s(buffer, sizeof(buffer), name.c_str());
                ImGui::InputText(ImGui_LabelPrefix("Tile Atlas Name").c_str(), buffer, sizeof(buffer), ImGuiInputTextFlags_ReadOnly);

                ImGui::DragFloat2(ImGui_LabelPrefix("Tile Pixel Size").c_str(), &TilePixelSize.x, 0.f, 0.f, 0.f, "%.3f",
                                  ImGuiInputTextFlags_ReadOnly);
            }

            ImGui::TreePop();
        }

        ImGui::Separator();

        if (ImGui_AlignButton("TileMap Editor", 1.f))
        {
            EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::TILEMAP, true);
            EditorMgr::GetInst()->GetTileMapEditor()->SetTileMap(pTilemap);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawParticlesystem(GameObject* obj)
{
    ParticleSystem* pParticleSystem = obj->GetParticleSystem();
    if (nullptr == pParticleSystem)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(ParticleSystem).hash_code(), m_defaultTreeNodeFlag,
                                  COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::PARTICLESYSTEM]);

    ComponentSettingsButton(pParticleSystem);

    if (open)
    {
        Ptr<Mesh> pMesh = pParticleSystem->GetMesh();
        Ptr<Material> pMaterial = pParticleSystem->GetMaterial(0);

        // Mesh
        if (ImGui::TreeNodeEx((void*)typeid(Mesh).hash_code(), m_defaultTreeNodeFlag, "Mesh"))
        {
            string name;
            if (nullptr != pMesh)
                name = ToString(pMesh->GetName());

            ImGui_InputText("Mesh", name);

            ImGui::TreePop();
        }

        // Material
        if (ImGui::TreeNodeEx((void*)typeid(Material).hash_code(), m_defaultTreeNodeFlag, "Material"))
        {
            string CurMtrlname;
            if (nullptr != pMaterial)
                CurMtrlname = ToString(pMaterial->GetName());

            ImGui_InputText("Material", CurMtrlname);

            // Drag & Drop
            if (ImGui::BeginDragDropTarget())
            {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
                {
                    string name = (char*)payload->Data;
                    name.resize(payload->DataSize);
                    pParticleSystem->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(ToWstring(name)), 0);
                }

                ImGui::EndDragDropTarget();
            }

            ImGui::Separator();

            if (ImGui_AlignButton("Material Editor", 1.f))
            {
                EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::MATERIAL, true);
                EditorMgr::GetInst()->GetMaterialEditor()->SetMaterial(pMaterial);
            }

            ImGui::TreePop();
        }

        // Particle Module
        if (ImGui::TreeNodeEx((void*)typeid(tParticleModule).hash_code(), m_defaultTreeNodeFlag, "Particle Module"))
        {
            // ============================================
            // Max Count
            // ============================================
            int MaxParticleCount = pParticleSystem->m_maxParticleCount;
            if (ImGui::InputInt(ImGui_LabelPrefix("Max Particle Count").c_str(), &MaxParticleCount, 1, 100, ImGuiInputTextFlags_EnterReturnsTrue))
            {
                if (MaxParticleCount < 0)
                    MaxParticleCount = 0;

                // clamp particle count to hard cap
                if (MaxParticleCount > 1'000'000)
                    MaxParticleCount = 1'000'000;

                // grow buffer when capacity increases
                if ((int)pParticleSystem->m_maxParticleCount < MaxParticleCount)
                {
                    pParticleSystem->m_particleBuffer->Create(sizeof(tParticle), MaxParticleCount, SB_TYPE::READ_WRITE, true);
                }

                pParticleSystem->m_maxParticleCount = MaxParticleCount;
            };

            // ============================================
            // RadioButton
            // ============================================
            tParticleModule& Module = pParticleSystem->m_module;

            if (ImGui::RadioButton("Spawn", Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SPAWN] == 1))
            {
                if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SPAWN] > 0)
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SPAWN] = 0;
                else
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SPAWN] = 1;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("Drag", Module.arrModuleCheck[(UINT)PARTICLE_MODULE::DRAG] == 1))
            {
                if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::DRAG] > 0)
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::DRAG] = 0;
                else
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::DRAG] = 1;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("Scale", Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SCALE] == 1))
            {
                if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SCALE] > 0)
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SCALE] = 0;
                else
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SCALE] = 1;
            }

            if (ImGui::RadioButton("Add Veclocity", Module.arrModuleCheck[(UINT)PARTICLE_MODULE::ADD_VELOCITY] == 1))
            {
                if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::ADD_VELOCITY] > 0)
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::ADD_VELOCITY] = 0;
                else
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::ADD_VELOCITY] = 1;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("Spiral Velocity", Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SPIRAL_VELOCITY] == 1))
            {
                if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SPIRAL_VELOCITY] > 0)
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SPIRAL_VELOCITY] = 0;
                else
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SPIRAL_VELOCITY] = 1;
            }

            if (ImGui::RadioButton("Noise Force", Module.arrModuleCheck[(UINT)PARTICLE_MODULE::NOISE_FORCE] == 1))
            {
                if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::NOISE_FORCE] > 0)
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::NOISE_FORCE] = 0;
                else
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::NOISE_FORCE] = 1;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("Calculate Force", Module.arrModuleCheck[(UINT)PARTICLE_MODULE::CALCULATE_FORCE] == 1))
            {
                if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::CALCULATE_FORCE] > 0)
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::CALCULATE_FORCE] = 0;
                else
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::CALCULATE_FORCE] = 1;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("Render", Module.arrModuleCheck[(UINT)PARTICLE_MODULE::RENDER] == 1))
            {
                if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::RENDER] > 0)
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::RENDER] = 0;
                else
                    Module.arrModuleCheck[(UINT)PARTICLE_MODULE::RENDER] = 1;
            }

            // ============================================
            // Tree Node
            // ============================================
            if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SPAWN])
            {
                if (ImGui::TreeNodeEx("Spawn Module##Particlesystem", m_defaultTreeNodeFlag, "Spawn Module"))
                {
                    ImGui::Text("Space Type");
                    ImGui::SameLine();
                    ImGui::Dummy(ImVec2(70.f, 0.f));
                    ImGui::SameLine();
                    ImGui::RadioButton("Local Space##Space Type", (int*)&Module.SpaceType, 0);
                    ImGui::SameLine();
                    ImGui::RadioButton("World Space##Space Type", (int*)&Module.SpaceType, 1);

                    ImGui::ColorEdit4(ImGui_LabelPrefix("Color").c_str(), &Module.vSpawnColor.x);
                    ImGui::DragFloat3(ImGui_LabelPrefix("Min Scale").c_str(), &Module.vSpawnMinScale.x, 1.f, 0.f, D3D11_FLOAT32_MAX);
                    ImGui::DragFloat3(ImGui_LabelPrefix("Max Scale").c_str(), &Module.vSpawnMaxScale.x, 1.f, 0.f, D3D11_FLOAT32_MAX);

                    ImGui::DragFloat(ImGui_LabelPrefix("Min Life").c_str(), &Module.MinLife, 0.1f, 0.f, Module.MaxLife);
                    ImGui::DragFloat(ImGui_LabelPrefix("Max Life").c_str(), &Module.MaxLife, 0.1f, Module.MinLife, D3D11_FLOAT32_MAX);
                    ImGui::DragFloat(ImGui_LabelPrefix("Min Mass").c_str(), &Module.MinMass, 0.1f, 0.f, Module.MaxMass);
                    ImGui::DragFloat(ImGui_LabelPrefix("Max Mass").c_str(), &Module.MaxMass, 0.1f, Module.MinMass, D3D11_FLOAT32_MAX);

                    if (ImGui::InputInt(ImGui_LabelPrefix("Spawn Rate").c_str(), &Module.SpawnRate, 1, 100, ImGuiInputTextFlags_EnterReturnsTrue))
                    {
                        if (Module.SpawnRate < 0)
                            Module.SpawnRate = 0;
                    }

                    ImGui::Separator();

                    ImGui::Text("Spawn Shape");
                    ImGui::SameLine();
                    ImGui::Dummy(ImVec2(50.f, 0.f));
                    ImGui::SameLine();
                    ImGui::RadioButton("Sphere##Spawn Shape", (int*)&Module.SpawnShape, 0);
                    ImGui::SameLine();
                    ImGui::RadioButton("Box##Spawn Shape", (int*)&Module.SpawnShape, 1);

                    // Spawn Shape - Sphere
                    if (0 == Module.SpawnShape)
                    {
                        ImGui::DragFloat(ImGui_LabelPrefix("Radius").c_str(), &Module.Radius, 1.f, 0.f, D3D11_FLOAT32_MAX);
                    }
                    // Spawn Shape - Box
                    else if (1 == Module.SpawnShape)
                    {
                        ImGui::DragFloat3(ImGui_LabelPrefix("Spawn Box Scale").c_str(), &Module.vSpawnBoxScale.x, 1.f, 0.f, D3D11_FLOAT32_MAX);
                    }

                    ImGui::TreePop();
                }
            }

            if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::DRAG])
            {
                if (ImGui::TreeNodeEx("Drag Module##Particlesystem", m_defaultTreeNodeFlag, "Drag Module"))
                {
                    ImGui::DragFloat(ImGui_LabelPrefix("Drag Time").c_str(), &Module.DragTime, 1.f, 0.f, D3D11_FLOAT32_MAX);
                    ImGui::TreePop();
                }
            }

            if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SCALE])
            {
                if (ImGui::TreeNodeEx("Scale Module##Particlesystem", m_defaultTreeNodeFlag, "Scale Module"))
                {
                    ImGui::DragFloat3(ImGui_LabelPrefix("Scale Ratio").c_str(), &Module.vScaleRatio.x, 1.f, 0.f, D3D11_FLOAT32_MAX);
                    ImGui::TreePop();
                }
            }

            if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::ADD_VELOCITY])
            {
                if (ImGui::TreeNodeEx("Add Velocity Module##Particlesystem", m_defaultTreeNodeFlag, "Add Velocity Module"))
                {
                    ImGui::Text("Velocity Type");
                    ImGui::SameLine();
                    ImGui::RadioButton("From Center", (int*)&Module.AddVelocityType, 0);
                    ImGui::SameLine();
                    ImGui::RadioButton("To Center", (int*)&Module.AddVelocityType, 1);
                    ImGui::SameLine();
                    ImGui::RadioButton("Fix Direction", (int*)&Module.AddVelocityType, 2);

                    ImGui::DragFloat(ImGui_LabelPrefix("Min Speed").c_str(), &Module.MinSpeed, 0.1f, 0.f, Module.MaxSpeed);
                    ImGui::DragFloat(ImGui_LabelPrefix("Max Speed").c_str(), &Module.MaxSpeed, 0.1f, Module.MinSpeed, D3D11_FLOAT32_MAX);

                    if (2 == Module.AddVelocityType)
                    {
                        ImGui::DragFloat(ImGui_LabelPrefix("Fixed Angle").c_str(), &Module.FixedAngle, 1.f, 0.f, 180.f);
                        ImGui::DragFloat3(ImGui_LabelPrefix("Fixed Direction").c_str(), &Module.vFixedDirection.x, 0.1f, -1.f, 1.f);
                    }

                    ImGui::TreePop();
                }
            }

            if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::SPIRAL_VELOCITY])
            {
                if (ImGui::TreeNodeEx("Spiral Velocity Module##Particlesystem", m_defaultTreeNodeFlag, "Spiral Velocity Module"))
                {
                    ImGui::Text("Spiral Velocity Axis");
                    ImGui::SameLine();
                    ImGui::RadioButton("X##Spiral Velocity Axis", (int*)&Module.SpiralVelocityAxis, 0);
                    ImGui::SameLine();
                    ImGui::RadioButton("Y##Spiral Velocity Axis", (int*)&Module.SpiralVelocityAxis, 1);
                    ImGui::SameLine();
                    ImGui::RadioButton("Z##Spiral Velocity Axis", (int*)&Module.SpiralVelocityAxis, 2);

                    ImGui::DragFloat(ImGui_LabelPrefix("Spiral Velocity Axis Speed").c_str(), &Module.SpiralVelocityAxisSpeed, 0.1f);
                    ImGui::DragFloat(ImGui_LabelPrefix("Spiral Velocity Start Radius").c_str(), &Module.SpiralVelocityStartRadius, 0.1f);
                    ImGui::DragFloat(ImGui_LabelPrefix("Spiral Velocity End Radius").c_str(), &Module.SpiralVelocityEndRadius, 0.1f);
                    ImGui::DragFloat(ImGui_LabelPrefix("Spiral Velocity Rotate Speed").c_str(), &Module.SpiralVelocityRotateSpeed, 1e-3f);

                    ImGui::TreePop();
                }
            }

            if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::NOISE_FORCE])
            {
                if (ImGui::TreeNodeEx("Noise Force##Particlesystem", m_defaultTreeNodeFlag, "Noise Force"))
                {
                    ImGui::DragFloat(ImGui_LabelPrefix("Noise Force Scale").c_str(), &Module.NoiseForceScale, 1.f, 0.f, D3D11_FLOAT32_MAX);
                    ImGui::DragFloat(ImGui_LabelPrefix("Noise Force Term").c_str(), &Module.NoiseForceTerm, 0.1f, 0.f, D3D11_FLOAT32_MAX);
                    ImGui::TreePop();
                }
            }

            if (Module.arrModuleCheck[(UINT)PARTICLE_MODULE::RENDER])
            {
                if (ImGui::TreeNodeEx("Render##Particlesystem", m_defaultTreeNodeFlag, "Render"))
                {
                    ImGui::Text("Velocity Alignment");
                    ImGui::SameLine();
                    ImGui::RadioButton("Off##Velocity Alignment", (int*)&Module.VelocityAlignment, 0);
                    ImGui::SameLine();
                    ImGui::RadioButton("On##Velocity Alignment", (int*)&Module.VelocityAlignment, 1);
                    ImGui::SameLine();
                    ImGui::RadioButton("Cross Mesh##Velocity Alignment", (int*)&Module.VelocityAlignment, 2);

                    ImGui::Text("Velocity Type");
                    ImGui::SameLine();
                    ImGui::RadioButton("Off##Velocity Type", (int*)&Module.AlphaBasedLife, 0);
                    ImGui::SameLine();
                    ImGui::RadioButton("Normalized Age##Velocity Type", (int*)&Module.AlphaBasedLife, 1);
                    ImGui::SameLine();
                    ImGui::RadioButton("Max Age##Velocity Type", (int*)&Module.AlphaBasedLife, 2);

                    if (2 == Module.AlphaBasedLife)
                    {
                        ImGui::DragFloat(ImGui_LabelPrefix("Alpha Max Age").c_str(), &Module.AlphaMaxAge, 0.1f, 0.f, Module.MaxLife);
                    }

                    ImGui::TreePop();
                }
            }

            // ============================================
            // Texture
            // ============================================
            ImGui::Separator();

            ImGui::Text("Particle Texture");
            void* TextureID = nullptr;

            if (nullptr != pParticleSystem->m_particleTex)
                TextureID = pParticleSystem->m_particleTex->GetSRV().Get();
            else
                TextureID = AssetMgr::GetInst()->Load<Texture>(L"Texture/missing_texture.png", L"Texture/missing_texture.png")->GetSRV().Get();

            ImGui::Image(TextureID, ImVec2(256.f, 256.f));

            if (nullptr != pParticleSystem->m_particleTex)
            {
                if (ImGui::BeginItemTooltip())
                {
                    ImGui::Text("%s", ToString(pParticleSystem->m_particleTex->GetKey()).c_str());
                    ImGui::EndTooltip();
                }
            }

            // Drag & Drop
            if (ImGui::BeginDragDropTarget())
            {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
                {
                    string name = (char*)payload->Data;
                    name.resize(payload->DataSize);
                    pParticleSystem->m_particleTex = AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(name));
                }

                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CONTENT_BROWSER_ITEM"))
                {
                    string name = (char*)payload->Data;
                    name.resize(payload->DataSize);
                    pParticleSystem->m_particleTex = AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(name));
                }

                ImGui::EndDragDropTarget();
            }

            ImGui::TreePop();
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawSkybox(GameObject* obj)
{
    SkyBox* pSkyBox = obj->GetSkyBox();
    if (nullptr == pSkyBox)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(SkyBox).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::SKYBOX]);

    ComponentSettingsButton(pSkyBox);

    if (open)
    {
        Ptr<Texture> pEnvTex = pSkyBox->GetEnvTex();
        Ptr<Texture> pBrdfTex = pSkyBox->GetBrdfTex();
        Ptr<Texture> pDiffuseTex = pSkyBox->GetDiffuseTex();
        Ptr<Texture> pSpecularTex = pSkyBox->GetSpecularTex();

        std::string EnvTexName;
        std::string BrdfTexName;
        std::string DiffuseTexName;
        std::string SpecularTexName;

        if (nullptr != pEnvTex)
            EnvTexName = ToString(pEnvTex->GetName());

        if (nullptr != pBrdfTex)
            BrdfTexName = ToString(pBrdfTex->GetName());

        if (nullptr != pDiffuseTex)
            DiffuseTexName = ToString(pDiffuseTex->GetName());

        if (nullptr != pSpecularTex)
            SpecularTexName = ToString(pSpecularTex->GetName());

        if (ImGui_TexturesComboUI(ImGui_LabelPrefix("Environment Texture").c_str(), EnvTexName))
        {
            pSkyBox->SetEnvTex(AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(EnvTexName)));
        }

        if (ImGui_TexturesComboUI(ImGui_LabelPrefix("Brdf Texture").c_str(), BrdfTexName))
        {
            pSkyBox->SetBrdfTex(AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(BrdfTexName)));
        }

        if (ImGui_TexturesComboUI(ImGui_LabelPrefix("Diffuse Texture").c_str(), DiffuseTexName))
        {
            pSkyBox->SetDiffuseTex(AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(DiffuseTexName)));
        }

        if (ImGui_TexturesComboUI(ImGui_LabelPrefix("Specular Texture").c_str(), SpecularTexName))
        {
            pSkyBox->SetSpecularTex(AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(SpecularTexName)));
        }

        // =======================
        // Shape
        // =======================
        static vector<string> SkyBoxShapes = {
            "Sphere",
            "Box",
        };

        static string CurShape = SkyBoxShapes[(UINT)pSkyBox->GetSkyBoxShape()];
        CurShape = SkyBoxShapes[(UINT)pSkyBox->GetSkyBoxShape()];
        if (ImGui_ComboUI(ImGui_LabelPrefix("SkyBox Shape").c_str(), CurShape, SkyBoxShapes))
        {
            if (SkyBoxShapes[0] == CurShape)
                pSkyBox->SetShape(SKYBOX_SHAPE::SPHERE);
            else if (SkyBoxShapes[1] == CurShape)
                pSkyBox->SetShape(SKYBOX_SHAPE::BOX);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawDecal(GameObject* obj)
{
    Decal* pDecal = obj->GetDecal();
    if (nullptr == pDecal)
        return;

    bool open = ImGui::TreeNodeEx((void*)typeid(Decal).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::DECAL]);

    ComponentSettingsButton(pDecal);

    if (open)
    {
        constexpr float IMAGE_BASE_SIZE = 128.f;

        // Decal Albedo Texture
        {
            Ptr<Texture> pDecalAlbedoTex = pDecal->GetDecalAlbedoTex();
            string AlbedoTextureName = string();

            ID3D11ShaderResourceView* pSRV = nullptr;

            // Texture Render
            {
                if (nullptr != pDecalAlbedoTex.Get())
                {
                    pSRV = pDecalAlbedoTex->GetSRV().Get();
                    AlbedoTextureName = ToString(pDecalAlbedoTex->GetName());
                }
                else
                    pSRV = AssetMgr::GetInst()->Load<Texture>(L"Texture/missing_texture.png", L"Texture/missing_texture.png")->GetSRV().Get();

                ImGui::Columns(2);
                ImGui::SetColumnWidth(0, 250);
                ImGui::Spacing();
                ImGui::Dummy(ImVec2(0.f, 30.f));
                ImGui::Text("Albedo Texture");
                ImGui::NextColumn();

                ImGui::Image((void*)pSRV, ImVec2(IMAGE_BASE_SIZE, IMAGE_BASE_SIZE));
            }

            // Delete Texture Popup
            ImGui::OpenPopupOnItemClick("Decal Albedo Texture##OutlinerDecal", ImGuiPopupFlags_MouseButtonRight);

            if (ImGui::BeginPopup("Decal Albedo Texture##OutlinerDecal"))
            {
                if (ImGui::MenuItem("Delete Albedo Texture"))
                {
                    pDecal->SetDecalAlbedoTex(nullptr);
                }

                ImGui::EndPopup();
            }

            ImGui::SameLine();

            // Textures Combobox
            if (ImGui_TexturesComboUI("##Decal Albedo Texture", AlbedoTextureName))
            {
                pDecal->SetDecalAlbedoTex(AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(AlbedoTextureName)));
            }

            ImGui::Columns(1);
        }

        // Decal MRA Texture
        {
            Ptr<Texture> pDecalMRATex = pDecal->GetDecalMRATex();
            string MRATextureName = string();

            ID3D11ShaderResourceView* pSRV = nullptr;

            // Texture Render
            {
                if (nullptr != pDecalMRATex.Get())
                {
                    pSRV = pDecalMRATex->GetSRV().Get();
                    MRATextureName = ToString(pDecalMRATex->GetName());
                }
                else
                    pSRV = AssetMgr::GetInst()->Load<Texture>(L"Texture/missing_texture.png", L"Texture/missing_texture.png")->GetSRV().Get();

                ImGui::Columns(2);
                ImGui::SetColumnWidth(0, 250);
                ImGui::Spacing();
                ImGui::Dummy(ImVec2(0.f, 30.f));
                ImGui::Text("MRA Texture");
                ImGui::NextColumn();

                ImGui::Image((void*)pSRV, ImVec2(IMAGE_BASE_SIZE, IMAGE_BASE_SIZE));
            }

            // Delete Texture Popup
            ImGui::OpenPopupOnItemClick("Decal MRA Texture##OutlinerDecal", ImGuiPopupFlags_MouseButtonRight);

            if (ImGui::BeginPopup("Decal MRA Texture##OutlinerDecal"))
            {
                if (ImGui::MenuItem("Delete MRA Texture"))
                {
                    pDecal->SetDecalMRATex(nullptr);
                }

                ImGui::EndPopup();
            }

            ImGui::SameLine();

            // Textures Combobox
            if (ImGui_TexturesComboUI("##Decal MRA Texture", MRATextureName))
            {
                pDecal->SetDecalMRATex(AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(MRATextureName)));
            }

            ImGui::Columns(1);
        }

        // Decal Normal Texture
        {
            Ptr<Texture> pDecalNormalTex = pDecal->GetDecalNormalTex();
            string NormalTextureName = string();

            ID3D11ShaderResourceView* pSRV = nullptr;

            // Texture Render
            {
                if (nullptr != pDecalNormalTex.Get())
                {
                    pSRV = pDecalNormalTex->GetSRV().Get();
                    NormalTextureName = ToString(pDecalNormalTex->GetName());
                }
                else
                    pSRV = AssetMgr::GetInst()->Load<Texture>(L"Texture/missing_texture.png", L"Texture/missing_texture.png")->GetSRV().Get();

                ImGui::Columns(2);
                ImGui::SetColumnWidth(0, 250);
                ImGui::Spacing();
                ImGui::Dummy(ImVec2(0.f, 30.f));
                ImGui::Text("Normal Texture");
                ImGui::NextColumn();

                ImGui::Image((void*)pSRV, ImVec2(IMAGE_BASE_SIZE, IMAGE_BASE_SIZE));
            }

            // Delete Texture Popup
            ImGui::OpenPopupOnItemClick("Decal Normal Texture##OutlinerDecal", ImGuiPopupFlags_MouseButtonRight);

            if (ImGui::BeginPopup("Decal Normal Texture##OutlinerDecal"))
            {
                if (ImGui::MenuItem("Delete Normal Texture"))
                {
                    pDecal->SetDecalNormalTex(nullptr);
                }

                ImGui::EndPopup();
            }

            ImGui::SameLine();

            // Textures Combobox
            if (ImGui_TexturesComboUI("##Decal Normal Texture", NormalTextureName))
            {
                pDecal->SetDecalNormalTex(AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(NormalTextureName)));
            }

            ImGui::Columns(1);
        }

        // Decal Emissive Texture
        {
            Ptr<Texture> pDecalEmissiveTex = pDecal->GetDecalEmissiveTex();
            string EmissiveTextureName = string();

            ID3D11ShaderResourceView* pSRV = nullptr;

            // Texture Render
            {
                if (nullptr != pDecalEmissiveTex.Get())
                {
                    pSRV = pDecalEmissiveTex->GetSRV().Get();
                    EmissiveTextureName = ToString(pDecalEmissiveTex->GetName());
                }
                else
                    pSRV = AssetMgr::GetInst()->Load<Texture>(L"Texture/missing_texture.png", L"Texture/missing_texture.png")->GetSRV().Get();

                ImGui::Columns(2);
                ImGui::SetColumnWidth(0, 250);
                ImGui::Spacing();
                ImGui::Dummy(ImVec2(0.f, 30.f));
                ImGui::Text("Emissive Texture");
                ImGui::NextColumn();

                ImGui::Image((void*)pSRV, ImVec2(IMAGE_BASE_SIZE, IMAGE_BASE_SIZE));
            }

            // Delete Texture Popup
            ImGui::OpenPopupOnItemClick("Decal Emissive Texture##OutlinerDecal", ImGuiPopupFlags_MouseButtonRight);

            if (ImGui::BeginPopup("Decal Emissive Texture##OutlinerDecal"))
            {
                if (ImGui::MenuItem("Delete Emissive Texture"))
                {
                    pDecal->SetDecalEmissiveTex(nullptr);
                }

                ImGui::EndPopup();
            }

            ImGui::SameLine();

            // Textures Combobox
            if (ImGui_TexturesComboUI("##Decal Emissive Texture", EmissiveTextureName))
            {
                pDecal->SetDecalEmissiveTex(AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(EmissiveTextureName)));
            }

            ImGui::Columns(1);
        }

        Vec4 Emissive = pDecal->GetEmissive();
        if (ImGui::ColorEdit3(ImGui_LabelPrefix("Emissive").c_str(), &Emissive.x))
            pDecal->SetEmissive(Emissive);

        // Invert Normal Y
        bool bInvertNormal = pDecal->IsInvertNormalY();
        if (ImGui::Checkbox(ImGui_LabelPrefix("Invert Normal Y").c_str(), &bInvertNormal))
            pDecal->SetInvertNormalY(bInvertNormal);

        ImGui::TreePop();
    }
}

void Outliner::DrawLandscape(GameObject* obj)
{
    LandScape* pLandScape = obj->GetLandScape();
    if (nullptr == pLandScape)
        return;

    bool open =
        ImGui::TreeNodeEx((void*)typeid(LandScape).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::LANDSCAPE]);

    ComponentSettingsButton(pLandScape);

    if (open)
    {
        // LandScape Mode
        LANDSCAPE_MODE mode = pLandScape->GetLandScapeMode();
        ImGui::Text("LandScape Mode");
        ImGui::SameLine();
        ImGui::RadioButton("Height Map", (int*)&mode, (int)LANDSCAPE_MODE::HEIGHT_MAP);
        ImGui::SameLine();
        ImGui::RadioButton("Splat", (int*)&mode, (int)LANDSCAPE_MODE::SPLAT);
        ImGui::SameLine();
        ImGui::RadioButton("None", (int*)&mode, (int)LANDSCAPE_MODE::NONE);
        pLandScape->SetLandScapeMode(mode);

        // Cast Shadow
        bool bCastShadow = pLandScape->IsCastShadow();
        ImGui::Checkbox(ImGui_LabelPrefix("Cast Shadows").c_str(), &bCastShadow);
        pLandScape->SetCastShadow(bCastShadow);

        // Brush Texture
        {
            ImGui::Text("Brush Texture");
            void* TextureID = nullptr;
            Ptr<Texture> pBrushTex = pLandScape->GetBrushTex();

            if (nullptr != pBrushTex)
                TextureID = pBrushTex->GetSRV().Get();
            else
                TextureID = AssetMgr::GetInst()->Load<Texture>(L"Texture/missing_texture.png", L"Texture/missing_texture.png")->GetSRV().Get();

            ImGui::Image(TextureID, ImVec2(256.f, 256.f));

            if (nullptr != pBrushTex)
            {
                if (ImGui::BeginItemTooltip())
                {
                    ImGui::Text("%s", ToString(pBrushTex->GetKey()).c_str());
                    ImGui::EndTooltip();
                }
            }

            // Drag & Drop
            if (ImGui::BeginDragDropTarget())
            {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("LEVEL_EDITOR_ASSETS"))
                {
                    string name = (char*)payload->Data;
                    name.resize(payload->DataSize);
                    pLandScape->SetBrushTex(AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(name)));
                }

                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CONTENT_BROWSER_ITEM"))
                {
                    string name = (char*)payload->Data;
                    name.resize(payload->DataSize);
                    pLandScape->SetBrushTex(AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(name)));
                }

                ImGui::EndDragDropTarget();
            }

            // Delete Texture Popup
            ImGui::OpenPopupOnItemClick("Brush Texture##OutlinerLandScape", ImGuiPopupFlags_MouseButtonRight);

            if (ImGui::BeginPopup("Brush Texture##OutlinerDecal"))
            {
                if (ImGui::MenuItem("Brush Texture"))
                {
                    pLandScape->SetBrushTex(nullptr);
                }

                ImGui::EndPopup();
            }
        }

        float Strength = pLandScape->GetBrushStrength();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Brush Strength").c_str(), &Strength, 0.01f, 1e-3f, D3D11_FLOAT32_MAX))
            pLandScape->SetBrushStrength(Strength);

        Vec2 Scale = pLandScape->GetBrushScale();
        if (ImGui::DragFloat2(ImGui_LabelPrefix("Brush Scale").c_str(), &Scale.x, 0.01f, 1e-3f, 1.f))
            pLandScape->SetBrushScale(Scale);

        Ptr<Material> pCurMtrl = pLandScape->GetMaterial(0);

        ImGui::Separator();

        if (ImGui_AlignButton("Material Editor", 1.f))
        {
            EditorMgr::GetInst()->GetLevelEditor()->ShowEditor(EDITOR_TYPE::MATERIAL, true);
            EditorMgr::GetInst()->GetMaterialEditor()->SetMaterial(pCurMtrl);
        }

        ImGui::TreePop();
    }
}

void Outliner::DrawTextRender(GameObject* obj)
{
    TextRender* pTextRender = obj->GetTextRender();
    if (nullptr == pTextRender)
        return;

    bool open =
        ImGui::TreeNodeEx((void*)typeid(TextRender).hash_code(), m_defaultTreeNodeFlag, COMPONENT_TYPE_STRING[(UINT)COMPONENT_TYPE::TEXTRENDER]);

    ComponentSettingsButton(pTextRender);

    if (open)
    {
        wstring Str = pTextRender->GetText();
        char buffer[256];
        memset(buffer, 0, sizeof(buffer));
        strcpy_s(buffer, sizeof(buffer), ToString(Str).c_str());
        if (ImGui::InputText(ImGui_LabelPrefix("Text").c_str(), buffer, sizeof(buffer)))
        {
            pTextRender->SetText(ToWstring(buffer));
        }

        float size = pTextRender->GetTextSize();
        if (ImGui::DragFloat(ImGui_LabelPrefix("Size").c_str(), &size))
            pTextRender->SetTextSize(size);

        Vec4 color = pTextRender->GetTextColor();
        color /= 255.f;
        if (ImGui::ColorEdit4(ImGui_LabelPrefix("Color").c_str(), &color.x))
        {
            color *= 255.f;
            pTextRender->SetTextColor(color);
        }

        int CamIdx = pTextRender->GetCameraIdx();
        if (ImGui::InputInt(ImGui_LabelPrefix("Camera Index").c_str(), &CamIdx))
            pTextRender->SetCameraIdx(CamIdx);

        ImGui::TreePop();
    }
}

void Outliner::DrawScript(GameObject* obj)
{
    const vector<Script*>& vecScript = obj->GetScripts();
    if (vecScript.empty())
        return;

    for (size_t i = 0; i < vecScript.size(); i++)
    {
        bool open = ImGui::TreeNodeEx((void*)(typeid(Script).hash_code() + vecScript[i]->GetID()), m_defaultTreeNodeFlag, "Script");

        ScriptSettingsButton(vecScript[i]);

        if (open)
        {
            ImGui_InputText("Name", ToString(ScriptMgr::GetScriptName(vecScript[i])));

            const vector<tScriptParam>& ScriptParams = vecScript[i]->GetScritpParam();

            for (int i = 0; i < ScriptParams.size(); i++)
            {
                switch (ScriptParams[i].eParam)
                {
                case SCRIPT_PARAM::BOOL:
                    ImGui::Checkbox(ImGui_LabelPrefix(ScriptParams[i].strDesc.c_str()).c_str(), (bool*)ScriptParams[i].pData);
                    break;
                case SCRIPT_PARAM::INT:
                    ImGui::DragInt(ImGui_LabelPrefix(ScriptParams[i].strDesc.c_str()).c_str(), (int*)ScriptParams[i].pData,
                                   ScriptParams[i].DragSpeed);
                    break;
                case SCRIPT_PARAM::FLOAT:
                    ImGui::DragFloat(ImGui_LabelPrefix(ScriptParams[i].strDesc.c_str()).c_str(), (float*)ScriptParams[i].pData,
                                     ScriptParams[i].DragSpeed);
                    break;
                case SCRIPT_PARAM::VEC2:
                    ImGui::DragFloat2(ImGui_LabelPrefix(ScriptParams[i].strDesc.c_str()).c_str(), (float*)ScriptParams[i].pData,
                                      ScriptParams[i].DragSpeed);
                    break;
                case SCRIPT_PARAM::VEC3:
                    ImGui::DragFloat3(ImGui_LabelPrefix(ScriptParams[i].strDesc.c_str()).c_str(), (float*)ScriptParams[i].pData,
                                      ScriptParams[i].DragSpeed);
                    break;
                case SCRIPT_PARAM::VEC4:
                    ImGui::DragFloat4(ImGui_LabelPrefix(ScriptParams[i].strDesc.c_str()).c_str(), (float*)ScriptParams[i].pData,
                                      ScriptParams[i].DragSpeed);
                    break;
                case SCRIPT_PARAM::OBJECT: {
                    GameObject* pObj = (GameObject*)ScriptParams[i].pData;
                    string ObjName = string();
                    if (nullptr != pObj)
                        ObjName = ToString(pObj->GetName());

                    ImGui_InputText(ScriptParams[i].strDesc.c_str(), ObjName);
                }
                break;
                case SCRIPT_PARAM::STRING: {
                    string* pString = (string*)ScriptParams[i].pData;

                    char buffer[256];
                    memset(buffer, 0, sizeof(buffer));
                    strcpy_s(buffer, sizeof(buffer), (*pString).c_str());
                    if (ImGui::InputText(ImGui_LabelPrefix(ScriptParams[i].strDesc.c_str()).c_str(), buffer, sizeof(buffer)))
                    {
                        *pString = buffer;
                    }
                }
                break;
                }
            }

            ImGui::TreePop();
        }
    }
}

void Outliner::ScriptSettingsButton(Script* script)
{
    ImVec2 contentRegion = ImGui::GetWindowContentRegionMax() - ImGui::GetWindowContentRegionMin();
    float lineHeight = GImGui->Font->FontSize + GImGui->Style.FramePadding.y * 2.0f;

    ImGui::SameLine(contentRegion.x - lineHeight * 0.5f);
    string id = "+";
    id += "##";
    id += typeid(Script).name();
    id += script->GetID();
    if (ImGui::Button(id.c_str(), ImVec2{lineHeight, lineHeight}))
    {
        ImGui::OpenPopup(typeid(Script).name() + script->GetID());
    }

    if (ImGui::BeginPopup(typeid(Script).name() + script->GetID()))
    {
        if (ImGui::MenuItem("Remove Script"))
        {
            GamePlayStatic::RemoveScript(script->GetOwner(), script);
        }

        ImGui::EndPopup();
    }
}

} // namespace forest
