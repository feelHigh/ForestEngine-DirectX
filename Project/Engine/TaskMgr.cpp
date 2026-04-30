#include "pch.h"

#include "TaskMgr.h"
#include "LevelMgr.h"
#include "EditorMgr.h"
#include "RenderMgr.h"
#include "AssetMgr.h"
#include "KeyMgr.h"
#include "Physics2DMgr.h"
#include "PhysicsMgr.h"
#include "GrabageCollector.h"
#include <Scripts/ScriptMgr.h>

#include "Engine.h"
#include "Device.h"

#include "GameObject.h"
#include "Component.h"
#include "components.h"

#include "Level.h"

#include <box2d/b2_fixture.h>

#include "LevelSaveLoad.h"

// stb
extern "C"
{
#define _CRT_SECURE_NO_WARNINGS // stb_image_write compile error fix
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION

#pragma warning(push)
#pragma warning(disable: 4996) // sprintf usage inside vcpkg stb_image_write.h implementation
#include <stb_image.h>
#include <stb_image_write.h>
#pragma warning(pop)
}


namespace forest
{
TaskMgr::TaskMgr()
{
}

TaskMgr::~TaskMgr()
{
}

void TaskMgr::tick()
{
    // Editor feature
    if (EditorMgr::GetInst()->IsEnabled())
    {
        // Mouse Picking
        if (KEY_TAP(KEY::LBTN))
        {
            Vec2 MousePos = KeyMgr::GetInst()->GetMousePos();

            // mouse picking only works inside the viewport
            // remap to viewport-local coords
            if (EditorMgr::GetInst()->GetLevelEditor()->IsViewportHovered())
            {
                MousePos = EditorMgr::GetInst()->GetViewportMousePos();

                switch (g_Global.g_MousePickingMode)
                {
                case 0:
                    GamePlayStatic::MouseColorPicking(MousePos);
                    break;
                case 1:
                    GamePlayStatic::MouseCollisionPicking(MousePos);
                    break;
                case 2:
                    GamePlayStatic::MouseCollision2DPicking(MousePos);
                    break;
                }
            }
        }

        // screenshot
        if (KEY_TAP(KEY::PRINT))
        {
            GamePlayStatic::ScreenShot();
        }

        // save assets
        if (KEY_PRESSED(KEY::LCTRL) && KEY_TAP(KEY::S))
        {
            AssetMgr::GetInst()->SaveAssetsToFile();
            LOG(Log, "Assets Saved to file Successfully!");
        }
    }

    bool bExistChangeLevelTask = false;
    while (!m_queueTask.empty())
    {
        const tTask& Task = m_queueTask.front();
        m_queueTask.pop();

        switch (Task.Type)
        {
        case TASK_TYPE::CREATE_OBJECT:
            CREATE_OBJECT(Task);
            break;
        case TASK_TYPE::DETACH_OBJECT:
            DETACH_OBJECT(Task);
            break;
        case TASK_TYPE::DELETE_OBJECT:
            DELETE_OBJECT(Task);
            break;
        case TASK_TYPE::CHANGE_LEVELSTATE:
            CHANGE_LEVELSTATE(Task);
            break;
        case TASK_TYPE::ADD_CHILD:
            ADD_CHILD(Task);
            break;
        case TASK_TYPE::WINDOW_RESIZE:
            WINDOW_RESIZE(Task);
            break;
        case TASK_TYPE::DELETE_ASSET:
            DELETE_ASSET(Task);
            break;
        case TASK_TYPE::SCREENSHOT:
            SCREENSHOT(Task);
            break;
        case TASK_TYPE::MOUSE_COLOR_PICKING:
            MOUSE_COLOR_PICKING(Task);
            break;
        case TASK_TYPE::MOUSE_COLLISION2D_PICKING:
            MOUSE_COLLISION2D_PICKING(Task);
            break;
        case TASK_TYPE::MOUSE_COLLISION_PICKING:
            MOUSE_COLLISION_PICKING(Task);
            break;
        case TASK_TYPE::ADD_COMPONENT:
            ADD_COMPONENT(Task);
            break;
        case TASK_TYPE::REMOVE_COMPONENT:
            REMOVE_COMPONENT(Task);
            break;
        case TASK_TYPE::REMOVE_SCRIPT:
            REMOVE_SCRIPT(Task);
            break;
        case TASK_TYPE::CHANGE_LAYER:
            CHANGE_LAYER(Task);
            break;
        case TASK_TYPE::CLONE_OBJECT:
            CLONE_OBJECT(Task);
            break;
        case TASK_TYPE::PHYSICS2D_EVNET:
            PHYSICS2D_EVNET(Task);
            break;
        case TASK_TYPE::PHYSICS_EVNET:
            PHYSICS_EVNET(Task);
            break;
        case TASK_TYPE::APPEND_ANIMATION:
            APPEND_ANIMATION(Task);
            break;
        case TASK_TYPE::SET_MODEL:
            SET_MODEL(Task);
            break;
        case TASK_TYPE::ACTIVE_OBJECT:
            ACTIVE_OBJECT(Task);
            break;
        case TASK_TYPE::CHANGE_LEVEL: {
            // run last among all tasks
            if (m_queueTask.empty())
            {
                CHANGE_LEVEL(Task);
            }
            // only honor the first ChangeLevel event in the queue
            else if (!bExistChangeLevelTask)
            {
                m_queueTask.push(Task);
                bExistChangeLevelTask = true;
            }
        }
        break;
        }
    }
}

void TaskMgr::CREATE_OBJECT(const tTask& _Task)
{
    int LayerIdx = (int)_Task.Param_1;
    GameObject* pNewObject = (GameObject*)_Task.Param_2;

    if (-1 == LayerIdx)
        LayerIdx = 0;

    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();
    pCurLevel->AddObject(pNewObject, LayerIdx, false);

    EditorMgr::GetInst()->SetSelectedObject(pNewObject);

    list<GameObject*> queue;
    queue.push_back(pNewObject);

    // Physics event handling
    while (!queue.empty())
    {
        GameObject* pObject = queue.front();
        queue.pop_front();

        for (size_t i = 0; i < pObject->m_vecChild.size(); ++i)
        {
            queue.push_back(pObject->m_vecChild[i]);
        }

        RespawnPhysicsEvent(pObject);
    }

    BeginCall(pNewObject);
}

void TaskMgr::DETACH_OBJECT(const tTask& _Task)
{
    GameObject* pObj = (GameObject*)_Task.Param_1;

    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();

    for (int i = 0; i < LAYER_MAX; ++i)
    {
        if (pCurLevel->GetLayer(i)->DetachGameObject(pObj))
        {
            pObj->DisconnectWithParent();
            break;
        }
    }

    Physics2DMgr::GetInst()->RemovePhysicsObject(pObj);
    PhysicsMgr::GetInst()->RemovePhysicsObject(pObj);

    // clear selection if it pointed at this object
    if (pObj == EditorMgr::GetInst()->GetSelectedObject())
        EditorMgr::GetInst()->SetSelectedObject(nullptr);
}

void TaskMgr::DELETE_OBJECT(const tTask& _Task)
{
    GameObject* pDeadObj = (GameObject*)_Task.Param_1;

    list<GameObject*> queue;
    queue.push_back(pDeadObj);

    // mark this object and every descendant as dead
    while (!queue.empty())
    {
        GameObject* pObject = queue.front();
        queue.pop_front();

        pObject->m_bDead = true;
        Physics2DMgr::GetInst()->RemovePhysicsObject(pObject);
        PhysicsMgr::GetInst()->RemovePhysicsObject(pObject);

        for (size_t i = 0; i < pObject->m_vecChild.size(); ++i)
        {
            queue.push_back(pObject->m_vecChild[i]);
        }
    }

    // clear selection if it pointed at this object
    if (pDeadObj == EditorMgr::GetInst()->GetSelectedObject())
        EditorMgr::GetInst()->SetSelectedObject(nullptr);
}

void TaskMgr::CHANGE_LEVELSTATE(const tTask& _Task)
{
    Level* pNexLevel = (Level*)_Task.Param_1;
    LEVEL_STATE NextState = (LEVEL_STATE)_Task.Param_2;

    pNexLevel->ChangeState(NextState);
}

void TaskMgr::ADD_CHILD(const tTask& _Task)
{
    GameObject* pDestObj = (GameObject*)_Task.Param_1;
    GameObject* pSrcObj = (GameObject*)_Task.Param_2;
    tBoneSocket* BoneSocket = (tBoneSocket*)_Task.Param_3;

    // prevent reparenting that would create a cycle
    if (pDestObj != nullptr && pDestObj->IsAncestor(pSrcObj))
        return;

    // null parent: promote child to top-level
    if (nullptr == pDestObj)
    {
        if (pSrcObj->GetParent())
        {
            pSrcObj->GetTransform()->SetLocalPos(pSrcObj->GetTransform()->GetWorldPos());
            pSrcObj->GetTransform()->SetLocalRotation(pSrcObj->GetTransform()->GetWorldRotation());
            pSrcObj->GetTransform()->SetLocalScale(pSrcObj->GetTransform()->GetWorldScale());

            // detach from previous parent
            int layerIdx = pSrcObj->m_iLayerIdx;
            pSrcObj->DisconnectWithParent();

            // re-add as a top-level object on its layer
            Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();
            pCurLevel->AddObject(pSrcObj, layerIdx, false);
        }
    }
    else
    {
        pDestObj->AddChild(pSrcObj);

        if (nullptr != BoneSocket)
        {
            pSrcObj->SetBoneSocket(BoneSocket);

            // reset to origin
            pSrcObj->GetTransform()->SetLocalPos(Vec3(0.f, 0.f, 0.f));
            pSrcObj->GetTransform()->SetLocalRotation(Vec3(0.f, 0.f, 0.f));
            pSrcObj->GetTransform()->SetLocalScale(Vec3(1.f, 1.f, 1.f));
            pSrcObj->GetTransform()->SetAbsolute(false);
        }
    }

    BeginCall(pSrcObj);
}

void TaskMgr::WINDOW_RESIZE(const tTask& _Task)
{
    UINT width = (UINT)_Task.Param_1;
    UINT height = (UINT)_Task.Param_2;
    if (width <= 0 || height <= 0)
        return;

    Vec2 resolution = Vec2(width, height);
    Engine::GetInst()->SetResolution(resolution);

    RenderMgr::GetInst()->Resize_Release();
    Device::GetInst()->Resize(resolution);
    RenderMgr::GetInst()->Resize(resolution);
    if (EditorMgr::GetInst()->IsEnabled())
    {
        EditorMgr::GetInst()->GetModelEditor()->Resize(resolution);
    }

    LOG(Log, "Window Resized!");
}

void TaskMgr::DELETE_ASSET(const tTask& _Task)
{
    ASSET_TYPE type = (ASSET_TYPE)_Task.Param_1;
    Asset* pAsset = (Asset*)_Task.Param_2;
    AssetMgr::GetInst()->DeleteAsset(type, pAsset->GetKey());
}

void TaskMgr::SCREENSHOT(const tTask& _Task)
{
    Vec2 Resolution = Device::GetInst()->GetRenderResolution();
    Ptr<Texture> pTex = AssetMgr::GetInst()->FindAsset<Texture>(L"RenderTargetTex");

    //// when MSAA is in use: Texture2DMS -> Texture2D
    // Ptr<Texture> tempTex = AssetMgr::GetInst()->CreateTexture(
    //     L"tempTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R8G8B8A8_UNORM,
    //     D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT);
    //;
    // CONTEXT->ResolveSubresource(tempTex->GetTex2D().Get(), 0, pTex->GetTex2D().Get(), 0,
    //                             DXGI_FORMAT_R8G8B8A8_UNORM);

    // Texture2D → StagingTexture
    D3D11_TEXTURE2D_DESC desc;
    pTex->GetTex2D()->GetDesc(&desc);
    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;
    desc.BindFlags = 0;
    desc.MiscFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ; // CPU readable
    desc.Usage = D3D11_USAGE_STAGING;            // staging buffer for GPU -> CPU transfer

    ComPtr<ID3D11Texture2D> stagingTexture;
    DEVICE->CreateTexture2D(&desc, nullptr, stagingTexture.GetAddressOf());

    // copy whole resource
    CONTEXT->CopyResource(stagingTexture.Get(), pTex->GetTex2D().Get());

    // GPU -> CPU
    // assume R8G8B8A8
    std::vector<uint8_t> pixels(desc.Width * desc.Height * 4);

    D3D11_MAPPED_SUBRESOURCE ms;
    CONTEXT->Map(stagingTexture.Get(), NULL, D3D11_MAP_READ, NULL,
                 &ms); // note D3D11_MAP_READ

    // ms.RowPitch may exceed width * 4 bytes for small textures,
    // so copy row-by-row
    uint8_t* pData = (uint8_t*)ms.pData;
    for (unsigned int h = 0; h < desc.Height; h++)
    {
        memcpy(&pixels[h * desc.Width * 4], &pData[h * ms.RowPitch], desc.Width * sizeof(uint8_t) * 4);
    }

    CONTEXT->Unmap(stagingTexture.Get(), NULL);
    string filename = ToString(PathMgr::GetOutputPath());
    filename += "screenshot/";

    // Check if the folder exists, if not, create it
    if (!std::filesystem::exists(filename))
    {
        std::filesystem::create_directory(filename);
    }

    filename += currentDateTime();
    filename += ".png";
    if (stbi_write_png(filename.c_str(), desc.Width, desc.Height, 4, pixels.data(), desc.Width * 4))
    {
        LOG(Log, "%s %s", "Screenshot! FileName :", filename.c_str());
    }
}

void TaskMgr::MOUSE_COLOR_PICKING(const tTask& _Task)
{
    if (EditorMgr::GetInst()->IsEnabled() && (ImGuizmo::IsOver() || ImGuizmo::IsUsing()))
        return;

    int MouseX = (int)_Task.Param_1;
    int MouseY = (int)_Task.Param_2;
    Vec2 WindowSize = Device::GetInst()->GetRenderResolution();

    if (EditorMgr::GetInst()->IsEnabled())
    {
        Vec2 ViewportSize = EditorMgr::GetInst()->GetViewportSize();
        if (ViewportSize.x <= 0 || ViewportSize.y <= 0)
            return;

        // Viewport Screen → 0 ~ 1
        float NdcMouseX = MouseX / ViewportSize.x;
        float NdcMouseY = MouseY / ViewportSize.y;

        // 0 ~ 1 → Window Screen
        MouseX = int(NdcMouseX * WindowSize.x);
        MouseY = int(NdcMouseY * WindowSize.y);
    }

    if (MouseX < 0 || MouseY < 0 || MouseX >= WindowSize.x || MouseY >= WindowSize.y)
        return;

    Ptr<Texture> pIDMapTex = AssetMgr::GetInst()->FindAsset<Texture>(L"IDMapTex");

    // Texture2D → StagingTexture
    D3D11_TEXTURE2D_DESC desc;
    pIDMapTex->GetTex2D()->GetDesc(&desc);
    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;
    desc.BindFlags = 0;
    desc.MiscFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ; // CPU readable
    desc.Usage = D3D11_USAGE_STAGING;            // staging buffer for GPU -> CPU transfer

    ComPtr<ID3D11Texture2D> stagingTexture;
    DEVICE->CreateTexture2D(&desc, nullptr, stagingTexture.GetAddressOf());

    // copy only the pixel under the cursor
    D3D11_BOX box;
    box.left = MouseX;
    box.right = MouseX + 1;
    box.top = MouseY;
    box.bottom = MouseY + 1;
    box.front = 0;
    box.back = 1;
    CONTEXT->CopySubresourceRegion(stagingTexture.Get(), 0, 0, 0, 0, pIDMapTex->GetTex2D().Get(), 0, &box);

    // R8G8B8A8
    D3D11_MAPPED_SUBRESOURCE ms;
    CONTEXT->Map(stagingTexture.Get(), NULL, D3D11_MAP_READ, NULL, &ms);
    uint8_t* pData = (uint8_t*)ms.pData;
    uint8_t m_pickColor[4] = {};
    memcpy(m_pickColor, pData, sizeof(uint8_t) * 4);
    CONTEXT->Unmap(stagingTexture.Get(), NULL);

    GameObject* pSelectedObj = nullptr;

    // compare picked color against every object's ID color in the current level
    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();
    for (int i = 0; i < LAYER_MAX; ++i)
    {
        Layer* pLayer = pCurLevel->GetLayer(i);
        const vector<GameObject*>& vecObjects = pLayer->GetLayerObjects();
        for (size_t j = 0; j < vecObjects.size(); ++j)
        {
            // hash by name + ID
            hash<wstring> hasher;
            int HashID = (int)hasher(vecObjects[j]->GetName()) + vecObjects[j]->GetID();
            Vec4 colorID = HashIDToColor(HashID);

            // expand 0..1 -> 0..255
            uint8_t colorIDInt[4] = {static_cast<uint8_t>(colorID[0] * 255.f), static_cast<uint8_t>(colorID[1] * 255.f),
                                     static_cast<uint8_t>(colorID[2] * 255.f), static_cast<uint8_t>(colorID[3] * 255.f)};

            // compare picked color
            if (m_pickColor[0] == colorIDInt[0] && m_pickColor[1] == colorIDInt[1] && m_pickColor[2] == colorIDInt[2] &&
                m_pickColor[3] == colorIDInt[3])
            {
                pSelectedObj = vecObjects[j];
                break;
            }
        }

        // stop once we have a hit
        if (nullptr != pSelectedObj)
            break;
    }

    EditorMgr::GetInst()->SetSelectedObject(pSelectedObj);
}

void TaskMgr::MOUSE_COLLISION2D_PICKING(const tTask& _Task)
{
    if (EditorMgr::GetInst()->IsEnabled() && (ImGuizmo::IsOver() || ImGuizmo::IsUsing()))
        return;

    int MouseX = (int)_Task.Param_1;
    int MouseY = (int)_Task.Param_2;

    float NdcMouseX = 0.0f;
    float NdcMouseY = 0.0f;

    // convert cursor position to NDC
    // cursor: top-left (0,0) .. bottom-right (width-1, height-1)
    // NDC:    bottom-left (-1,-1) .. top-right (1,1)
    if (EditorMgr::GetInst()->IsEnabled())
    {
        Vec2 ViewportSize = EditorMgr::GetInst()->GetViewportSize();
        if (ViewportSize.x <= 0 || ViewportSize.y <= 0)
            return;

        NdcMouseX = MouseX * 2.0f / ViewportSize.x - 1.0f;
        NdcMouseY = -MouseY * 2.0f / ViewportSize.y + 1.0f;
    }
    else
    {
        Vec2 WindowSize = Device::GetInst()->GetRenderResolution();
        NdcMouseX = MouseX * 2.0f / WindowSize.x - 1.0f;
        NdcMouseY = -MouseY * 2.0f / WindowSize.y + 1.0f;
    }

    if (NdcMouseX < -1.0 || NdcMouseY < -1.0 || NdcMouseX > 1.0 || NdcMouseY > 1.0)
        return;

    Camera* pCam = RenderMgr::GetInst()->GetMainCamera();

    // Mouse Pos - NDC Near -> World
    Vector3 cursorNdcNear = Vector3(NdcMouseX, NdcMouseY, 0);
    Matrix inverseProjView = pCam->GetProjInvMat() * pCam->GetViewInvMat();
    Vector3 NearWorld = Vector3::Transform(cursorNdcNear, inverseProjView);

    GameObject* pSelectedObj = nullptr;

    pSelectedObj = Physics2DMgr::GetInst()->CollisionCheck(Vec2(NearWorld.x, NearWorld.y));

    EditorMgr::GetInst()->SetSelectedObject(pSelectedObj);
}

void TaskMgr::MOUSE_COLLISION_PICKING(const tTask& _Task)
{
    if (EditorMgr::GetInst()->IsEnabled() && (ImGuizmo::IsOver() || ImGuizmo::IsUsing()))
        return;

    int MouseX = (int)_Task.Param_1;
    int MouseY = (int)_Task.Param_2;

    float NdcMouseX = 0.0f;
    float NdcMouseY = 0.0f;

    // convert cursor position to NDC
    // cursor: top-left (0,0) .. bottom-right (width-1, height-1)
    // NDC:    bottom-left (-1,-1) .. top-right (1,1)
    if (EditorMgr::GetInst()->IsEnabled())
    {
        Vec2 ViewportSize = EditorMgr::GetInst()->GetViewportSize();
        if (ViewportSize.x <= 0 || ViewportSize.y <= 0)
            return;

        NdcMouseX = MouseX * 2.0f / ViewportSize.x - 1.0f;
        NdcMouseY = -MouseY * 2.0f / ViewportSize.y + 1.0f;
    }
    else
    {
        Vec2 WindowSize = Device::GetInst()->GetRenderResolution();
        NdcMouseX = MouseX * 2.0f / WindowSize.x - 1.0f;
        NdcMouseY = -MouseY * 2.0f / WindowSize.y + 1.0f;
    }

    if (NdcMouseX < -1.0 || NdcMouseY < -1.0 || NdcMouseX > 1.0 || NdcMouseY > 1.0)
        return;

    Camera* pCam = RenderMgr::GetInst()->GetMainCamera();

    // Mouse Pos - NDC Near -> World
    Vector3 cursorNdcNear = Vector3(NdcMouseX, NdcMouseY, 0);
    Vector3 cursorNdcFar = Vector3(NdcMouseX, NdcMouseY, 1);
    Matrix inverseProjView = pCam->GetProjInvMat() * pCam->GetViewInvMat();
    Vector3 NearWorld = Vector3::Transform(cursorNdcNear, inverseProjView);
    Vector3 FarWorld = Vector3::Transform(cursorNdcFar, inverseProjView);

    Vec3 Dir = FarWorld - NearWorld;
    float Length = Dir.Length();
    Dir.Normalize();

    RaycastHit Hit = PhysicsMgr::GetInst()->RayCast(NearWorld, Dir, Length);
    EditorMgr::GetInst()->SetSelectedObject(Hit.pCollisionObj);
}

void TaskMgr::ADD_COMPONENT(const tTask& _Task)
{
    GameObject* pObj = (GameObject*)_Task.Param_1;
    COMPONENT_TYPE type = (COMPONENT_TYPE)_Task.Param_2;

    Component* pCom = pObj->GetComponent(type);
    // already has a component of this type
    if (nullptr != pCom)
    {
        LOG(Error, "%s Already Has a %s Component!!", ToString(pObj->GetName()).c_str(), COMPONENT_TYPE_STRING[(UINT)type]);
        return;
    }

    // only one RenderComponent per object
    if (pObj->GetRenderComponent())
    {
        if (COMPONENT_TYPE::MESHRENDER == type || COMPONENT_TYPE::TILEMAP == type || COMPONENT_TYPE::PARTICLESYSTEM == type ||
            COMPONENT_TYPE::SKYBOX == type || COMPONENT_TYPE::DECAL == type || COMPONENT_TYPE::LANDSCAPE == type ||
            COMPONENT_TYPE::TEXTRENDER == type)
        {
            LOG(Error, "%s %s", ToString(pObj->GetName()).c_str(), "Already Has a RenderComponent!!");
            return;
        }
    }

    Physics2DMgr::GetInst()->RemovePhysicsObject(pObj);
    PhysicsMgr::GetInst()->RemovePhysicsObject(pObj);

    switch (type)
    {
    case COMPONENT_TYPE::TRANSFORM:
        pObj->AddComponent(new Transform);
        break;
    case COMPONENT_TYPE::ANIMATOR2D:
        pObj->AddComponent(new Animator2D);
        break;
    case COMPONENT_TYPE::ANIMATOR: {
        pObj->AddComponent(new Animator);
        if (nullptr != pObj->GetMeshRender())
        {
            pObj->GetAnimator()->SetSkeletalMesh(pObj->GetMeshRender()->GetMesh());
        }
    }
    break;
    case COMPONENT_TYPE::LIGHT2D:
        pObj->AddComponent(new Light2D);
        break;
    case COMPONENT_TYPE::LIGHT:
        pObj->AddComponent(new Light);
        break;
    case COMPONENT_TYPE::CAMERA:
        pObj->AddComponent(new Camera);
        break;
    case COMPONENT_TYPE::RIGIDBODY2D:
        pObj->AddComponent(new Rigidbody2D);
        break;
    case COMPONENT_TYPE::BOXCOLLIDER2D:
        pObj->AddComponent(new BoxCollider2D);
        break;
    case COMPONENT_TYPE::CIRCLECOLLIDER2D:
        pObj->AddComponent(new CircleCollider2D);
        break;
    case COMPONENT_TYPE::POLYGONCOLLIDER2D:
        pObj->AddComponent(new PolygonCollider2D);
        break;
    case COMPONENT_TYPE::EDGECOLLIDER2D:
        pObj->AddComponent(new EdgeCollider2D);
        break;
    case COMPONENT_TYPE::RIGIDBODY:
        pObj->AddComponent(new Rigidbody);
        break;
    case COMPONENT_TYPE::BOXCOLLIDER:
        pObj->AddComponent(new BoxCollider);
        break;
    case COMPONENT_TYPE::SPHERECOLLIDER:
        pObj->AddComponent(new SphereCollider);
        break;
    case COMPONENT_TYPE::CAPSULECOLLIDER:
        pObj->AddComponent(new CapsuleCollider);
        break;
    case COMPONENT_TYPE::MESHCOLLIDER: {
        pObj->AddComponent(new MeshCollider);
        if (nullptr != pObj->GetMeshRender())
        {
            pObj->GetMeshCollider()->SetMesh(pObj->GetMeshRender()->GetMesh());
        }
    }
    break;
    case COMPONENT_TYPE::CHARACTERCONTROLLER:
        pObj->AddComponent(new CharacterController);
        break;
    case COMPONENT_TYPE::SOUNDLISTENER:
        pObj->AddComponent(new SoundListener);
        break;
    case COMPONENT_TYPE::MESHRENDER:
        pObj->AddComponent(new MeshRender);
        break;
    case COMPONENT_TYPE::TILEMAP:
        pObj->AddComponent(new TileMap);
        break;
    case COMPONENT_TYPE::PARTICLESYSTEM:
        pObj->AddComponent(new ParticleSystem);
        break;
    case COMPONENT_TYPE::SKYBOX:
        pObj->AddComponent(new SkyBox);
        break;
    case COMPONENT_TYPE::DECAL:
        pObj->AddComponent(new Decal);
        break;
    case COMPONENT_TYPE::LANDSCAPE:
        pObj->AddComponent(new LandScape);
        break;
    case COMPONENT_TYPE::TEXTRENDER:
        pObj->AddComponent(new TextRender);
        break;
    default:
        assert(nullptr); // unknown component type
        break;
    }

    Physics2DMgr::GetInst()->AddPhysicsObject(pObj);
    PhysicsMgr::GetInst()->AddPhysicsObject(pObj);
}

void TaskMgr::REMOVE_COMPONENT(const tTask& _Task)
{
    GameObject* pObj = (GameObject*)_Task.Param_1;
    COMPONENT_TYPE type = (COMPONENT_TYPE)_Task.Param_2;

    Physics2DMgr::GetInst()->RemovePhysicsObject(pObj);
    PhysicsMgr::GetInst()->RemovePhysicsObject(pObj);
    pObj->RemoveComponent(type);
    Physics2DMgr::GetInst()->AddPhysicsObject(pObj);
    PhysicsMgr::GetInst()->AddPhysicsObject(pObj);
}

void TaskMgr::REMOVE_SCRIPT(const tTask& _Task)
{
    GameObject* pObj = (GameObject*)_Task.Param_1;
    Script* script = (Script*)_Task.Param_2;
    pObj->RemoveScript(script);
}

void TaskMgr::CHANGE_LAYER(const tTask& _Task)
{
    GameObject* Object = (GameObject*)_Task.Param_1;
    int NextLayerIdx = (int)_Task.Param_2;
    int OriginLayerIdx = Object->GetLayerIdx();

    GamePlayStatic::Physics2D_Event(Object, Physics2D_EVENT_TYPE::RESPAWN);
    GamePlayStatic::Physics_Event(Object, Physics_EVENT_TYPE::RESPAWN);
    LevelMgr::GetInst()->GetCurrentLevel()->GetLayer(OriginLayerIdx)->DetachGameObject(Object);
    LevelMgr::GetInst()->GetCurrentLevel()->AddObject(Object, NextLayerIdx, false);
}

void TaskMgr::CLONE_OBJECT(const tTask& _Task)
{
    GameObject* OriginObject = (GameObject*)_Task.Param_1;
    GameObject* OriginParentObject = (GameObject*)_Task.Param_2;

    // skip cloning if the source is not on any layer
    if (-1 == OriginObject->m_iLayerIdx)
        return;

    GameObject* CloneObj = OriginObject->Clone();

    if (nullptr == OriginParentObject)
    {
        CloneObj->GetTransform()->SetLocalPos(OriginObject->GetTransform()->GetWorldPos());
        CloneObj->GetTransform()->SetLocalRotation(OriginObject->GetTransform()->GetWorldRotation());
        CloneObj->GetTransform()->SetLocalScale(OriginObject->GetTransform()->GetWorldScale());
        CloneObj->GetTransform()->SetAbsolute(true);

        LevelMgr::GetInst()->GetCurrentLevel()->AddObject(CloneObj, CloneObj->m_iLayerIdx, false);
    }
    else
    {
        GamePlayStatic::AddChildObject(OriginParentObject, CloneObj);
    }

    RespawnPhysicsEvent(CloneObj);
    BeginCall(CloneObj);

    EditorMgr::GetInst()->SetSelectedObject(CloneObj);
}

void TaskMgr::PHYSICS2D_EVNET(const tTask& _Task)
{
    GameObject* pObj = (GameObject*)_Task.Param_1;
    Physics2D_EVENT_TYPE type = (Physics2D_EVENT_TYPE)_Task.Param_2;

    switch (type)
    {
    case Physics2D_EVENT_TYPE::RESPAWN: {
        Physics2DMgr::GetInst()->RemovePhysicsObject(pObj);
        Physics2DMgr::GetInst()->AddPhysicsObject(pObj);
    }
    break;
    }
}

void TaskMgr::PHYSICS_EVNET(const tTask& _Task)
{
    GameObject* pObj = (GameObject*)_Task.Param_1;
    Physics_EVENT_TYPE type = (Physics_EVENT_TYPE)_Task.Param_2;

    switch (type)
    {
    case Physics_EVENT_TYPE::RESPAWN: {
        PhysicsMgr::GetInst()->RemovePhysicsObject(pObj);
        PhysicsMgr::GetInst()->AddPhysicsObject(pObj);
    }
    break;
    }
}

void TaskMgr::APPEND_ANIMATION(const tTask& _Task)
{
    Ptr<Mesh> pMesh = (Mesh*)_Task.Param_1;
    Ptr<Mesh> pAnimMesh = (Mesh*)_Task.Param_2;

    // input validation
    if (nullptr == pMesh || nullptr == pAnimMesh)
    {
        MessageBox(nullptr, L"Mesh does not exist.", L"Animation loading failed", MB_ICONHAND);
        return;
    }
    if (!pAnimMesh->IsAnimMesh())
    {
        MessageBox(nullptr, L"Not an animation mesh.", L"Animation loading failed", MB_ICONHAND);
        return;
    }
    if (pMesh->GetBoneCount() != pAnimMesh->GetBoneCount())
    {
        MessageBox(nullptr, L"Bones do not match.", L"Animation loading failed", MB_ICONHAND);
        return;
    }

    // verify identical bone names
    const vector<tMTBone>& vecBones = *pAnimMesh->GetBones();
    for (UINT i = 0; i < (UINT)vecBones.size(); ++i)
    {
        if (pMesh->m_vecBones[i].strBoneName != vecBones[i].strBoneName)
        {
            MessageBox(nullptr, L"Bones do not match.", L"Animation loading failed", MB_ICONHAND);
            return;
        }
    }

    // append animation clips
    vector<tMTAnimClip>& vecAnimClip = const_cast<vector<tMTAnimClip>&>(*pAnimMesh->GetAnimClip());
    std::map<wstring, tMTAnimClip*> mapAnimClip;
    vector<tMTAnimClip*> vecOriginAnimClip;

    // skip clips whose name already exists on the target mesh
    for (UINT i = 0; i < (UINT)pMesh->m_vecAnimClip.size(); ++i)
    {
        mapAnimClip.insert(make_pair(pMesh->m_vecAnimClip[i].strAnimName, &pMesh->m_vecAnimClip[i]));
    }

    for (UINT i = 0; i < (UINT)vecAnimClip.size(); ++i)
    {
        auto iter = mapAnimClip.insert(make_pair(vecAnimClip[i].strAnimName, &vecAnimClip[i]));

        // name was unique
        if (iter.second)
        {
            vecOriginAnimClip.push_back(&vecAnimClip[i]);
        }
    }

    if (vecOriginAnimClip.empty())
    {
        MessageBox(nullptr, L"No animations to add.", L"Animation loading failed", MB_ICONHAND);
        return;
    }

    UINT iFrameCount = 0;
    UINT OffsetFrame = 1 + pMesh->m_vecAnimClip.back().iEndFrame;
    for (UINT i = 0; i < (UINT)vecOriginAnimClip.size(); ++i)
    {
        tMTAnimClip& AnimClip = *vecOriginAnimClip[i];

        // append keyframes
        for (UINT j = AnimClip.iStartFrame; j <= (UINT)AnimClip.iEndFrame; ++j)
        {
            for (UINT k = 0; k < (UINT)vecBones.size(); ++k)
            {
                UINT FrameOffset = (UINT)pMesh->m_vecBones[k].vecKeyFrame.size();

                // skip bones with no frame data
                if (0 == FrameOffset)
                    continue;

                tMTKeyFrame KeyFrame = vecBones[k].vecKeyFrame[j];
                KeyFrame.iFrame = (UINT)pMesh->m_vecBones[k].vecKeyFrame.size();
                pMesh->m_vecBones[k].vecKeyFrame.push_back(KeyFrame);

                iFrameCount = max(iFrameCount, (UINT)pMesh->m_vecBones[k].vecKeyFrame.size());
            }
        }

        // append animation
        AnimClip.iStartFrame = OffsetFrame;
        AnimClip.iEndFrame = OffsetFrame + AnimClip.iFrameLength - 1;

        double FrameRate = FbxTime::GetFrameRate(AnimClip.eMode);
        AnimClip.dStartTime = AnimClip.iStartFrame / FrameRate;
        AnimClip.dEndTime = AnimClip.iEndFrame / FrameRate;
        AnimClip.dTimeLength = AnimClip.dEndTime - AnimClip.dStartTime;

        pMesh->m_vecAnimClip.push_back(AnimClip);

        OffsetFrame = 1 + AnimClip.iEndFrame;
    }

    // rebuild BoneFrame matrices
    vector<tFrameTrans> vecFrameTrans;
    vecFrameTrans.resize((UINT)pMesh->m_vecBones.size() * iFrameCount);

    for (size_t i = 0; i < pMesh->m_vecBones.size(); ++i)
    {
        for (size_t j = 0; j < pMesh->m_vecBones[i].vecKeyFrame.size(); ++j)
        {
            vecFrameTrans[(UINT)pMesh->m_vecBones.size() * j + i] =
                tFrameTrans{Vec4(pMesh->m_vecBones[i].vecKeyFrame[j].vTranslate, 0.f), Vec4(pMesh->m_vecBones[i].vecKeyFrame[j].vScale, 0.f),
                            pMesh->m_vecBones[i].vecKeyFrame[j].qRot};
        }
    }

    if (nullptr != pMesh->m_pBoneFrameData)
    {
        delete pMesh->m_pBoneFrameData;
        pMesh->m_pBoneFrameData = nullptr;
    }

    pMesh->m_pBoneFrameData = new StructuredBuffer;
    pMesh->m_pBoneFrameData->Create(sizeof(tFrameTrans), (UINT)vecFrameTrans.size(), SB_TYPE::READ_ONLY, false, vecFrameTrans.data());

    // re-bind every Animator that was referencing the original mesh
    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();
    for (UINT i = 0; i < LAYER_MAX; i++)
    {
        const vector<GameObject*>& vecParentObj = pCurLevel->GetLayer(i)->GetParentObjects();

        for (const auto& ParentObj : vecParentObj)
        {
            list<GameObject*> queue;
            queue.push_back(ParentObj);

            while (!queue.empty())
            {
                GameObject* pObject = queue.front();
                queue.pop_front();

                const vector<GameObject*>& vecChildObj = pObject->GetChildObject();

                for (size_t i = 0; i < vecChildObj.size(); ++i)
                {
                    queue.push_back(vecChildObj[i]);
                }

                if (nullptr != pObject->GetAnimator() && pMesh == pObject->GetAnimator()->GetSkeletalMesh())
                {
                    pObject->GetAnimator()->SetSkeletalMesh(pMesh);
                }
            }
        }
    }

    if (EditorMgr::GetInst()->IsEnabled())
    {
        EditorMgr::GetInst()->GetModelEditor()->NotifiedAnimationLoaded();
    }

    MessageBox(nullptr, L"Animation added successfully!", L"Animation loading succeeded", MB_ICONASTERISK);
}

void TaskMgr::SET_MODEL(const tTask& _Task)
{
    Ptr<MeshData> pCMeshData = (MeshData*)_Task.Param_1;
    if (EditorMgr::GetInst()->IsEnabled())
    {
        EditorMgr::GetInst()->GetModelEditor()->SetModel(pCMeshData);
    }
}

void TaskMgr::ACTIVE_OBJECT(const tTask& _Task)
{
    GameObject* ActiveObject = (GameObject*)_Task.Param_1;
    bool bActive = (bool)_Task.Param_2;

    if (ActiveObject->m_bActive == bActive)
        return;

    ActiveObject->m_bActive = bActive;

    // reset physics for self and all descendants
    list<GameObject*> queue;
    queue.push_back(ActiveObject);

    while (!queue.empty())
    {
        GameObject* pObject = queue.front();
        queue.pop_front();

        const vector<GameObject*>& vecChildObj = pObject->GetChildObject();

        for (size_t i = 0; i < vecChildObj.size(); ++i)
        {
            queue.push_back(vecChildObj[i]);
        }

        RespawnPhysicsEvent(pObject);
    }

    BeginCall(ActiveObject);
}

void TaskMgr::CHANGE_LEVEL(const tTask& _Task)
{
    Level* pNexLevel = (Level*)_Task.Param_1;
    LEVEL_STATE NextState = (LEVEL_STATE)_Task.Param_2;

    if (nullptr == pNexLevel)
        return;

    // reset editor state
    EditorMgr::GetInst()->SetSelectedObject(nullptr);
    if (EditorMgr::GetInst()->IsEnabled())
    {
        EditorMgr::GetInst()->GetTileMapEditor()->SetTileMap(nullptr);
        GamePlayStatic::StopAllSound();
    }

    GrabageCollector::GetInst()->Clear();
    RenderMgr::GetInst()->ClearCamera();
    Physics2DMgr::GetInst()->OnPhysics2DStop();
    PhysicsMgr::GetInst()->OnPhysicsStop();
    LevelMgr::GetInst()->ChangeLevel(pNexLevel, NextState);
}

void TaskMgr::BeginCall(GameObject* _pObject)
{
    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();

    if (nullptr == pCurLevel || nullptr == _pObject)
        return;

    if (LEVEL_STATE::STOP != pCurLevel->GetState())
    {
        _pObject->begin();
    }
}

void TaskMgr::RespawnPhysicsEvent(GameObject* _pObject)
{
    if (nullptr == _pObject)
        return;

    // refresh Transform SRT and Animator bone data before re-adding
    _pObject->GetTransform()->finaltick();
    if (nullptr != _pObject->GetAnimator())
    {
        _pObject->GetAnimator()->finaltick();
        _pObject->GetAnimator()->UpdateData();
    }

    Physics2DMgr::GetInst()->RemovePhysicsObject(_pObject);
    Physics2DMgr::GetInst()->AddPhysicsObject(_pObject);
    PhysicsMgr::GetInst()->RemovePhysicsObject(_pObject);
    PhysicsMgr::GetInst()->AddPhysicsObject(_pObject);
}

} // namespace forest
