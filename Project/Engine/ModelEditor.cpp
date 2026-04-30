#include "pch.h"
#include "ModelEditor.h"

#include "RenderMgr.h"
#include <Scripts/ScriptMgr.h>
#include "EditorMgr.h"

#include "GameObjectEx.h"

#include "components.h"
#include "Script.h"

#include "Device.h"
#include "ConstBuffer.h"
#include "MRT.h"
#include "Engine.h"


namespace forest
{
ModelEditor::ModelEditor()
    : Editor(EDITOR_TYPE::MODEL)
    , m_modelObj(nullptr)
    , m_selectedBone(nullptr)
    , m_selectedBoneSocket(nullptr)
    , m_selectedPreviewObj(nullptr)
    , m_bDrawWireFrame(false)
    , m_bRenderFloor(true)
    , m_bMeshSaved(true)
    , m_bMeshDataSaved(true)
    , m_recentPath(L"fbx/")
    , m_meshDataPath()
    , m_vecDeferred{}
    , m_vecForward{}
    , m_vecTransparent{}
    , m_viewportRTTex(nullptr)
    , m_viewportFloatRTTex(nullptr)
    , m_viewportDSTex(nullptr)
    , m_viewportCam(nullptr)
    , m_lightObj(nullptr)
    , m_skyBoxObj(nullptr)
    , m_floorObj(nullptr)
    , m_toneMappingObj(nullptr)
    , m_lightBuffer(nullptr)
    , m_viewportFocused(false)
    , m_viewportHovered(false)
    , m_gizmoType(ImGuizmo::OPERATION::TRANSLATE)
    , m_gizmoMode(ImGuizmo::MODE::WORLD)
{
}

ModelEditor::~ModelEditor()
{
    if (nullptr != m_modelObj)
    {
        delete m_modelObj;
        m_modelObj = nullptr;
    }

    if (nullptr != m_viewportCam)
    {
        delete m_viewportCam->GetOwner();
        m_viewportCam = nullptr;
    }

    if (nullptr != m_lightObj)
    {
        delete m_lightObj;
        m_lightObj = nullptr;
    }

    if (nullptr != m_skyBoxObj)
    {
        delete m_skyBoxObj;
        m_skyBoxObj = nullptr;
    }

    if (nullptr != m_floorObj)
    {
        delete m_floorObj;
        m_floorObj = nullptr;
    }

    if (nullptr != m_toneMappingObj)
    {
        delete m_toneMappingObj;
        m_toneMappingObj = nullptr;
    }

    if (nullptr != m_lightBuffer)
    {
        delete m_lightBuffer;
        m_lightBuffer = nullptr;
    }
}

void ModelEditor::init()
{
    // Texture
    Resize(Engine::GetInst()->GetResolution());

    // Camera
    GameObjectEx* pCam = new GameObjectEx;

    pCam->SetName(L"Editor Camera");
    pCam->AddComponent(new Transform);
    pCam->AddComponent(new Camera);
    pCam->AddComponent(ScriptMgr::GetScript(MODELEDITORCAMERAMOVESCRIPT));

    pCam->GetTransform()->SetLocalPos(Vec3(0.f, 250.f, -250.f));
    pCam->GetTransform()->SetLocalRotation(Vec3(DirectX::XMConvertToRadians(15.f), 0.f, 0.f));

    m_viewportCam = pCam->GetCamera();

    m_viewportCam->LayerMaskAll();
    m_viewportCam->SetProjType(PROJ_TYPE::PERSPECTIVE);
    m_viewportCam->SetFOV(XM_PIDIV4);
    m_viewportCam->SetFar(10000.f);
    m_viewportCam->SetHDRI(true);
    m_viewportCam->SetCameraPriority(-100);

    // Light
    m_lightObj = new GameObjectEx;
    m_lightObj->SetName(L"Directional Light");
    m_lightObj->AddComponent(new Transform);
    m_lightObj->AddComponent(new Light);

    m_lightObj->GetTransform()->SetLocalPos(Vec3(100.f, 500.f, 100.f));
    m_lightObj->GetTransform()->SetLocalRotation(Vec3(XMConvertToRadians(45.f), XMConvertToRadians(45.f), 0.f));
    m_lightObj->GetLight()->SetLightType(LIGHT_TYPE::DIRECTIONAL);
    m_lightObj->GetLight()->SetLightRadiance(Vec3(0.5f, 0.5f, 0.5f));
    m_lightObj->GetLight()->SetRadius(5.f);
    m_lightObj->GetLight()->SetShadowIdx(0);
    m_lightObj->GetLight()->GetLightCam()->GetCamera()->SetCameraPriority(-100);

    // SkyBox
    m_skyBoxObj = new GameObjectEx;
    m_skyBoxObj->SetName(L"SkyBox");
    m_skyBoxObj->AddComponent(new Transform);
    m_skyBoxObj->AddComponent(new SkyBox);

    m_skyBoxObj->GetTransform()->SetLocalPos(Vec3(0.f, 5000.f, 0.f));

    m_skyBoxObj->GetSkyBox()->SetEnvTex(AssetMgr::GetInst()->Load<Texture>(L"Texture/skybox/EpicQuadPanorama/EpicQuadPanoramaEnvHDR.dds",
                                                                          L"Texture/skybox/EpicQuadPanorama/EpicQuadPanoramaEnvHDR.dds"));

    m_skyBoxObj->GetSkyBox()->SetBrdfTex(AssetMgr::GetInst()->Load<Texture>(L"Texture/skybox/EpicQuadPanorama/EpicQuadPanoramaBrdf.dds",
                                                                           L"Texture/skybox/EpicQuadPanorama/EpicQuadPanoramaBrdf.dds"));

    m_skyBoxObj->GetSkyBox()->SetDiffuseTex(AssetMgr::GetInst()->Load<Texture>(L"Texture/skybox/EpicQuadPanorama/EpicQuadPanoramaDiffuseHDR.dds",
                                                                              L"Texture/skybox/EpicQuadPanorama/EpicQuadPanoramaDiffuseHDR.dds"));

    m_skyBoxObj->GetSkyBox()->SetSpecularTex(
        AssetMgr::GetInst()->Load<Texture>(L"Texture/skybox/EpicQuadPanorama/EpicQuadPanoramaSpecularHDR.dds",
                                             L"Texture/skybox/EpicQuadPanorama/EpicQuadPanoramaSpecularHDR.dds"));

    // Floor
    m_floorObj = new GameObjectEx;
    m_floorObj->SetName(L"Floor");
    m_floorObj->AddComponent(new Transform);
    m_floorObj->AddComponent(new MeshRender);

    m_floorObj->GetTransform()->SetMobilityType(MOBILITY_TYPE::STATIC);
    m_floorObj->GetTransform()->SetLocalPos(Vec3(0.f, 0.f, 0.f));
    m_floorObj->GetTransform()->SetLocalScale(Vec3(5000.f, 10.f, 5000.f));

    m_floorObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"BoxMesh"));
    m_floorObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRMtrl"), 0);
    m_floorObj->GetMeshRender()->GetDynamicMaterial(0)->SetMaterialCoefficient(Vec4(1.f, 1.f, 1.f, 1.f), Vec4(), Vec4(), 0.f, 0.2f);
    m_floorObj->GetMeshRender()->SetFrustumCheck(false);

    // ToneMapping
    m_toneMappingObj = new GameObjectEx;
    m_toneMappingObj->SetName(L"ToneMapping Object");
    m_toneMappingObj->AddComponent(new Transform);
    m_toneMappingObj->AddComponent(new MeshRender);

    m_toneMappingObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    m_toneMappingObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"ToneMappingMtrl"), 0);
    m_toneMappingObj->GetMeshRender()->GetDynamicMaterial(0)->SetTexParam(TEX_0, m_viewportFloatRTTex);
    m_toneMappingObj->GetMeshRender()->GetDynamicMaterial(0)->SetTexParam(TEX_1, nullptr);
    m_toneMappingObj->GetMeshRender()->GetDynamicMaterial(0)->SetScalarParam(FLOAT_2, 0.f); // Bloom Strength
    m_toneMappingObj->GetMeshRender()->SetFrustumCheck(false);
    m_toneMappingObj->GetMeshRender()->SetCastShadow(false);

    // Light Buffer
    m_lightBuffer = new StructuredBuffer;
    m_lightBuffer->Create(sizeof(tLightInfo), 1, SB_TYPE::READ_ONLY, true);
}

void ModelEditor::tick()
{
    if (nullptr != m_modelObj)
    {
        m_modelObj->tick();
    }

    m_viewportCam->GetOwner()->tick();
    m_lightObj->GetTransform()->tick();
    m_lightObj->GetLight()->GetLightCam()->tick();
    m_skyBoxObj->tick();
    m_floorObj->tick();
}

void ModelEditor::finaltick()
{
    if (nullptr != m_modelObj)
    {
        finaltick_ModelEditor(m_modelObj);
    }

    m_viewportCam->GetOwner()->finaltick();
    m_lightObj->GetTransform()->finaltick();

    // Sync light camera transform with the light
    m_lightObj->GetLight()->GetLightCam()->GetTransform()->SetLocalPos(m_lightObj->GetTransform()->GetWorldPos());
    m_lightObj->GetLight()->GetLightCam()->GetTransform()->SetLocalRotation(m_lightObj->GetTransform()->GetWorldRotation());
    m_lightObj->GetLight()->GetLightCam()->finaltick();

    m_skyBoxObj->finaltick();
    m_floorObj->finaltick();
}

void ModelEditor::render(bool* open)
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

    ImGuiID dockSpace = ImGui::GetID("Model Editor DockSpace");
    ImGui::DockSpace(dockSpace);

    // =====================================
    // Model Editor Render
    // =====================================
    render();

    ImGui::End();
}

void ModelEditor::render()
{
    ImGui_SetWindowClass(GetEditorType());
    DrawViewport();

    ImGui_SetWindowClass(GetEditorType());
    DrawDetails();

    ImGui_SetWindowClass(GetEditorType());
    DrawSkeletonTree();

    ImGui_SetWindowClass(GetEditorType());
    ImGui::Begin("Animation##ModelEditor");
    DrawAnimation(m_modelObj, "Model Animation");
    DrawAnimation(m_selectedPreviewObj, "Preview Model Animation");
    ImGui::End();
}

void ModelEditor::render(const vector<tInstObj>& _vecObj)
{
    for (const tInstObj& pInstObj : _vecObj)
    {
        if (m_bDrawWireFrame)
        {
            Ptr<Material> pMtrl = pInstObj.pObj->GetRenderComponent()->GetMaterial(pInstObj.iMtrlIdx);
            RS_TYPE originRSType = pMtrl->GetShader()->GetRSType();
            pMtrl->GetShader()->SetRSType(RS_TYPE::WIRE_FRAME);
            pInstObj.pObj->GetRenderComponent()->render(pInstObj.iMtrlIdx);
            pMtrl->GetShader()->SetRSType(originRSType);
        }
        else
        {
            pInstObj.pObj->GetRenderComponent()->render(pInstObj.iMtrlIdx);
        }
    }
}

void ModelEditor::DrawViewport()
{
    ImGui::Begin("Viewport##ModelEditor");

    // Window state
    m_viewportFocused = ImGui::IsWindowFocused();
    m_viewportHovered = ImGui::IsWindowHovered();

    // Object Sort
    SortObject();

    // Shadow Map
    render_ShadowMap();

    // =================================
    // Clear & bind render targets
    // =================================
    CONTEXT->ClearRenderTargetView(m_viewportRTTex->GetRTV().Get(), Vec4(0.f, 0.f, 0.f, 1.f));
    CONTEXT->ClearRenderTargetView(m_viewportFloatRTTex->GetRTV().Get(), Vec4(0.f, 0.f, 0.f, 1.f));
    CONTEXT->ClearDepthStencilView(m_viewportDSTex->GetDSV().Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.f, 0);
    RenderMgr::GetInst()->GetMRT(MRT_TYPE::DEFERRED)->Clear();
    RenderMgr::GetInst()->GetMRT(MRT_TYPE::LIGHT)->Clear();

    // Camera matrices
    g_Transform.matView = m_viewportCam->GetViewMat();
    g_Transform.matViewInv = m_viewportCam->GetViewInvMat();
    g_Transform.matProj = m_viewportCam->GetProjMat();
    g_Transform.matProjInv = m_viewportCam->GetProjInvMat();

    g_Global.g_LightCount = 1;

    // Register main camera world position
    g_Global.g_eyeWorld = m_viewportCam->GetTransform()->GetWorldPos();

    // Bind global constant buffer
    ConstBuffer* pGlobalBuffer = Device::GetInst()->GetConstBuffer(CB_TYPE::GLOBAL_DATA);
    pGlobalBuffer->SetData(&g_Global);
    pGlobalBuffer->UpdateData();
    pGlobalBuffer->UpdateData_CS();

    // Light info
    const tLightInfo& info = m_lightObj->GetLight()->GetLightInfo();
    tLightInfo CopyInfo = info;

    Camera* pLightCam = m_lightObj->GetLight()->GetLightCam()->GetCamera();

    CopyInfo.vWorldPos = pLightCam->GetTransform()->GetWorldPos();
    CopyInfo.vWorldDir = pLightCam->GetTransform()->GetWorldDir(DIR_TYPE::FRONT);
    CopyInfo.viewMat = pLightCam->GetViewMat();
    CopyInfo.projMat = pLightCam->GetProjMat();
    CopyInfo.invProj = pLightCam->GetProjInvMat();

    m_lightBuffer->SetData(&CopyInfo, 1);
    m_lightBuffer->UpdateData(14);

    // ========================
    // Render
    // ========================
    CONTEXT->OMSetRenderTargets(RenderMgr::GetInst()->GetMRT(MRT_TYPE::DEFERRED)->GetRTCount(),
                                RenderMgr::GetInst()->GetMRT(MRT_TYPE::DEFERRED)->GetRenderTargetView(), m_viewportDSTex->GetDSV().Get());
    Device::GetInst()->SetViewport((float)m_viewportFloatRTTex->GetWidth(), (float)m_viewportFloatRTTex->GetHeight());

    m_skyBoxObj->GetSkyBox()->UpdateData();

    // Deferred
    render(m_vecDeferred);

    // Light
    RenderMgr::GetInst()->GetMRT(MRT_TYPE::LIGHT)->OMSet();
    m_lightObj->GetLight()->render_Deferred(0);

    // Merge
    CONTEXT->OMSetRenderTargets(1, m_viewportFloatRTTex->GetRTV().GetAddressOf(), m_viewportDSTex->GetDSV().Get());
    Device::GetInst()->SetViewport((float)m_viewportFloatRTTex->GetWidth(), (float)m_viewportFloatRTTex->GetHeight());

    static Ptr<Mesh> pMesh = AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh");
    static Ptr<Material> pMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredMergeMtrl");
    pMtrl->UpdateData();
    pMesh->render(0);

    // Forward
    render(m_vecForward);

    // Skybox, Floor
    m_skyBoxObj->render();
    if (m_bRenderFloor)
    {
        m_floorObj->render();
    }

    // Transparent
    render(m_vecTransparent);

    // ToneMapping
    CONTEXT->OMSetRenderTargets(1, m_viewportRTTex->GetRTV().GetAddressOf(), m_viewportDSTex->GetDSV().Get());
    Device::GetInst()->SetViewport((float)m_viewportRTTex->GetWidth(), (float)m_viewportRTTex->GetHeight());
    m_toneMappingObj->render();

    ImGui::Image((void*)m_viewportRTTex->GetSRV().Get(), ImGui::GetContentRegionAvail());

    // Gizmo
    render_ImGizmo();

    // =========================
    // Clear
    // =========================

    // Restore render target
    RenderMgr::GetInst()->GetMRT(MRT_TYPE::SWAPCHAIN)->OMSet();
    for (UINT i = 0; i < TEX_PARAM::TEX_END; i++)
    {
        Texture::Clear(i);
    }

    // Skybox Clear
    m_skyBoxObj->GetSkyBox()->ClearData();

    // Light Depth Map Clear
    Texture::Clear(23);

    ImGui::End();
}

void ModelEditor::SortObject()
{
    m_vecDeferred.clear();
    m_vecForward.clear();
    m_vecTransparent.clear();

    if (nullptr == m_modelObj)
        return;

    list<GameObject*> queue;
    queue.push_back(m_modelObj);

    while (!queue.empty())
    {
        GameObject* pObject = queue.front();
        queue.pop_front();

        // Enqueue children
        vector<GameObject*>::const_iterator iter = pObject->GetChildObject().begin();
        for (; iter != pObject->GetChildObject().end(); ++iter)
        {
            queue.push_back(*iter);
        }

        RenderComponent* pRenderCom = pObject->GetRenderComponent();

        // Skip objects without renderable mesh
        if (nullptr == pRenderCom || nullptr == pRenderCom->GetMesh())
            continue;

        // Iterate per material
        UINT iMtrlCount = pRenderCom->GetMtrlCount();
        for (UINT iMtrl = 0; iMtrl < iMtrlCount; ++iMtrl)
        {
            // Skip when material or its shader is missing
            if (nullptr == pRenderCom->GetMaterial(iMtrl) || nullptr == pRenderCom->GetMaterial(iMtrl)->GetShader())
            {
                continue;
            }

            // Classify by shader domain
            Ptr<GraphicsShader> pShader = pRenderCom->GetMaterial(iMtrl)->GetShader();
            SHADER_DOMAIN eDomain = pShader->GetDomain();

            switch (eDomain)
            {
            case SHADER_DOMAIN::DOMAIN_SKYBOX:
                break;
            case SHADER_DOMAIN::DOMAIN_DEFERRED:
                m_vecDeferred.push_back(tInstObj{pObject, iMtrl});
                break;
            case SHADER_DOMAIN::DOMAIN_OPAQUE:
            case SHADER_DOMAIN::DOMAIN_MASKED:
                m_vecForward.push_back(tInstObj{pObject, iMtrl});
                break;
            case SHADER_DOMAIN::DOMAIN_DECAL:
                break;
            case SHADER_DOMAIN::DOMAIN_TRANSPARENT:
                m_vecTransparent.push_back(tInstObj{pObject, iMtrl});
                break;
            case SHADER_DOMAIN::DOMAIN_POSTPROCESS:
                break;
            }
        }
    }
}

void ModelEditor::render_ShadowMap()
{
    Camera* pLightCam = m_lightObj->GetLight()->GetLightCam()->GetCamera();

    g_Transform.matView = pLightCam->GetViewMat();
    g_Transform.matViewInv = pLightCam->GetViewInvMat();
    g_Transform.matProj = pLightCam->GetProjMat();
    g_Transform.matProjInv = pLightCam->GetProjInvMat();

    Ptr<Texture> pLightDepthMapTex = m_lightObj->GetLight()->GetDepthMapTex();

    CONTEXT->ClearDepthStencilView(pLightDepthMapTex->GetDSV().Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
    CONTEXT->OMSetRenderTargets(0, NULL, pLightDepthMapTex->GetDSV().Get());
    Device::GetInst()->SetViewport((float)pLightDepthMapTex->GetWidth(), (float)pLightDepthMapTex->GetHeight());

    static Ptr<Material> DepthOnlyMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"DepthOnlyMtrl");

    if (nullptr != m_modelObj)
    {
        list<GameObject*> queue;
        queue.push_back(m_modelObj);

        while (!queue.empty())
        {
            GameObject* pObject = queue.front();
            queue.pop_front();

            pObject->render(DepthOnlyMtrl);

            // Enqueue children
            vector<GameObject*>::const_iterator iter = pObject->GetChildObject().begin();
            for (; iter != pObject->GetChildObject().end(); ++iter)
            {
                queue.push_back(*iter);
            }
        }
    }

    // ShadowMap Bind
    CONTEXT->OMSetRenderTargets(0, NULL, NULL);
    m_lightObj->GetLight()->GetDepthMapTex()->UpdateData(23);
}

void ModelEditor::render_ImGizmo()
{
    if (nullptr == m_modelObj || nullptr == m_modelObj->GetAnimator() || !m_modelObj->GetAnimator()->IsValid() || nullptr == m_selectedBoneSocket)
        return;

    // Choose gizmo type via hotkey while an object is selected
    if (!KEY_PRESSED(KEY::RBTN))
    {
        if (KEY_TAP(KEY::Q))
            m_gizmoType = (ImGuizmo::OPERATION)0;
        else if (KEY_TAP(KEY::W))
            m_gizmoType = ImGuizmo::OPERATION::TRANSLATE;
        else if (KEY_TAP(KEY::E))
            m_gizmoType = ImGuizmo::OPERATION::ROTATE;
        else if (KEY_TAP(KEY::R))
            m_gizmoType = ImGuizmo::OPERATION::SCALE;
    }

    ImGuizmo::SetOrthographic(false);

    ImGuizmo::SetDrawlist(ImGui::GetCurrentWindow()->DrawList);
    float windowWidth = (float)ImGui::GetWindowWidth();
    float windowHeight = (float)ImGui::GetWindowHeight();
    ImGuizmo::SetRect(ImGui::GetWindowPos().x, ImGui::GetWindowPos().y, windowWidth, windowHeight);

    Matrix CamView = m_viewportCam->GetViewMat();
    Matrix CamProj = m_viewportCam->GetProjMat();

    // Snapping
    bool snap = KEY_PRESSED(KEY::LCTRL);

    float snapValue = 0.f;
    if (m_gizmoType == ImGuizmo::OPERATION::TRANSLATE)
        snapValue = 10.f;
    else if (m_gizmoType == ImGuizmo::OPERATION::ROTATE)
        snapValue = 15.f;
    else if (m_gizmoType == ImGuizmo::OPERATION::SCALE)
        snapValue = 1.f;

    if (KEY_TAP(KEY::T))
    {
        m_gizmoMode == ImGuizmo::MODE::LOCAL ? m_gizmoMode = ImGuizmo::MODE::WORLD : m_gizmoMode = ImGuizmo::MODE::LOCAL;
    }

    float snapValues[3] = {snapValue, snapValue, snapValue};

    Matrix SocketMat = m_selectedBoneSocket->matSocket;
    Matrix BoneTransformMat = m_modelObj->GetAnimator()->GetBoneTransformMat(m_selectedBoneSocket->BoneIndex);
    Matrix WorldMat = m_modelObj->GetTransform()->GetWorldMat();

    Matrix mat = SocketMat * BoneTransformMat * WorldMat;

    ImGuizmo::Manipulate(*CamView.m, *CamProj.m, m_gizmoType, m_gizmoMode, *mat.m, nullptr, snap ? snapValues : nullptr);

    if (ImGuizmo::IsUsing())
    {
        // Extract socket matrix
        mat *= m_modelObj->GetTransform()->GetWorldInvMat() * BoneTransformMat.Invert();

        Vec3 SocketTranslation, SocketRotation, SocketScale;
        ImGuizmo::DecomposeMatrixToComponents(*SocketMat.m, SocketTranslation, SocketRotation, SocketScale);

        Vec3 Translation, Rotation, Scale;
        ImGuizmo::DecomposeMatrixToComponents(*mat.m, Translation, Rotation, Scale);

        // Compute delta between original and gizmo socket matrix
        Vec3 vPosOffset = SocketTranslation - Translation;
        Vec3 vRotOffset = SocketRotation - Rotation;
        vRotOffset.ToRadian();
        Vec3 vScaleOffset = SocketScale - Scale;

        m_selectedBoneSocket->RelativePosition -= vPosOffset;
        m_selectedBoneSocket->RelativeRotation -= vRotOffset;
        m_selectedBoneSocket->RelativeScale -= vScaleOffset;

        m_bMeshSaved = false;
    }
}

void ModelEditor::DrawDetails()
{
    ImGui::Begin("Details##ModelEditor");

    static ImGuiTreeNodeFlags DefaultTreeNodeFlag = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth |
                                                    ImGuiTreeNodeFlags_AllowItemOverlap | ImGuiTreeNodeFlags_FramePadding;

    // ==========================
    // Mesh Data
    // ==========================
    if (ImGui::TreeNodeEx("Mesh Data##ModelEditorDetails", DefaultTreeNodeFlag))
    {
        string ModelName = string();
        if (nullptr != m_modelObj)
        {
            ModelName = ToString(m_modelObj->GetName());
        }

        const map<wstring, Ptr<Asset>>& mapMeshData = AssetMgr::GetInst()->GetMapAsset(ASSET_TYPE::MESHDATA);

        if (ImGui_ComboUI(ImGui_LabelPrefix("Mesh Data").c_str(), ModelName, mapMeshData))
        {
            SetModel(AssetMgr::GetInst()->FindAsset<MeshData>(ToWstring(ModelName)));
        }

        ImGui::Separator();

        if (ImGui_AlignButton("Load Model", 0.f))
        {
            vector<wstring> vec;
            OpenFileDialog(vec, m_recentPath, {{L"FBX Files", L"*.fbx"}});

            for (wstring& strPath : vec)
            {
                std::filesystem::path filePath = strPath;

                // Empty path
                if (filePath.empty())
                {
                    m_recentPath = L"fbx/";
                    MessageBox(nullptr, L"Path is invalid.", L"Model Load Failed", MB_ICONHAND);
                }
                // Not an .fbx file
                else if (L".fbx" != filePath.extension())
                {
                    MessageBox(nullptr, L"File is not an FBX.", L"Model Load Failed", MB_ICONHAND);
                }
                // Path is outside the Content folder
                else if (string::npos == wstring(filePath).find(PathMgr::GetContentPath()))
                {
                    m_recentPath = L"fbx/";
                    MessageBox(nullptr, L"Model must reside under the Content folder.", L"Model Load Failed", MB_ICONHAND);
                }
                // Load model
                else
                {
                    m_recentPath = filePath.lexically_relative(PathMgr::GetContentPath()).parent_path();
                    AssetMgr::GetInst()->LoadFBX(filePath.lexically_relative(PathMgr::GetContentPath()));
                }
            }
        }

        if (nullptr != m_modelObj)
        {
            ImGui::SameLine();

            if (m_bMeshDataSaved)
            {
                ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Button));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_ButtonHovered));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
            }
            else
            {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{0.8f, 0.1f, 0.15f, 1.0f});
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4{0.9f, 0.2f, 0.2f, 1.0f});
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4{0.8f, 0.1f, 0.15f, 1.0f});
            }

            if (ImGui_AlignButton("Save MeshData##ModelEditorDetails", 1.f))
            {
                Ptr<MeshData> pMeshData = AssetMgr::GetInst()->FindAsset<MeshData>(m_meshDataPath);

                pMeshData->m_pMesh = m_modelObj->GetMeshRender()->GetMesh();
                UINT MtrlCount = m_modelObj->GetMeshRender()->GetMtrlCount();
                pMeshData->m_vecMtrl.clear();
                pMeshData->m_vecMtrl.resize(MtrlCount);

                for (UINT i = 0; i < MtrlCount; ++i)
                {
                    pMeshData->m_vecMtrl[i] = m_modelObj->GetMeshRender()->GetMaterial(i);
                }

                if (S_OK == pMeshData->Save(m_meshDataPath))
                {
                    MessageBox(nullptr, L"MeshData saved successfully!", L"Save MeshData", MB_ICONASTERISK);
                    m_bMeshDataSaved = true;
                }
                else
                {
                    MessageBox(nullptr, L"MeshData save failed!", L"Save MeshData", MB_ICONHAND);
                }
            }
            ImGui::PopStyleColor();
            ImGui::PopStyleColor();
            ImGui::PopStyleColor();
        }

        ImGui::TreePop();
    }

    // ==========================
    // Mesh
    // ==========================
    if (ImGui::TreeNodeEx("Mesh##ModelEditorDetails", DefaultTreeNodeFlag))
    {
        if (nullptr != m_modelObj)
        {
            Ptr<Mesh> pMesh = m_modelObj->GetMeshRender()->GetMesh();

            string MeshName;
            if (nullptr != pMesh)
            {
                MeshName = ToString(pMesh->GetName());
            }

            const map<wstring, Ptr<Asset>>& mapMesh = AssetMgr::GetInst()->GetMapAsset(ASSET_TYPE::MESH);

            if (ImGui_ComboUI(ImGui_LabelPrefix("Mesh").c_str(), MeshName, mapMesh))
            {
                m_modelObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(ToWstring(MeshName)));
                m_selectedBone = nullptr;
                m_selectedBoneSocket = nullptr;
                m_selectedPreviewObj = nullptr;
                m_bMeshDataSaved = false;

                // Remove child objects
                std::stack<GameObject*> stackChild;

                for (GameObject* pChild : m_modelObj->GetChildObject())
                {
                    stackChild.push(pChild);
                }

                while (!stackChild.empty())
                {
                    GameObject* pChild = stackChild.top();
                    stackChild.pop();

                    pChild->DisconnectWithParent();
                    delete pChild;
                    pChild = nullptr;
                }
            }

            if (nullptr != m_modelObj && nullptr != m_modelObj->GetAnimator() && m_modelObj->GetAnimator()->IsValid())
            {
                ImGui::Separator();
                if (m_bMeshSaved)
                {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Button));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_ButtonHovered));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
                }
                else
                {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{0.8f, 0.1f, 0.15f, 1.0f});
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4{0.9f, 0.2f, 0.2f, 1.0f});
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4{0.8f, 0.1f, 0.15f, 1.0f});
                }

                if (ImGui_AlignButton("Save Mesh##ModelEditorDetails", 0.f))
                {
                    Ptr<Mesh> pMesh = m_modelObj->GetAnimator()->GetSkeletalMesh();
                    if (S_OK == pMesh->Save(pMesh->GetKey()))
                    {
                        MessageBox(nullptr, L"Mesh saved successfully!", L"Save Mesh", MB_ICONASTERISK);
                        m_bMeshSaved = true;
                    }
                    else
                    {
                        MessageBox(nullptr, L"Mesh save failed!", L"Save Mesh", MB_ICONHAND);
                    }
                }
                ImGui::PopStyleColor();
                ImGui::PopStyleColor();
                ImGui::PopStyleColor();

                ImGui::SameLine();
                if (ImGui_AlignButton("Import Animation##ModelEditorDetails", 1.f))
                {
                    vector<wstring> vec;
                    OpenFileDialog(vec, m_recentPath, {{L"FBX Files", L"*.fbx"}});

                    for (wstring& strPath : vec)
                    {
                        std::filesystem::path filePath = strPath;

                        // Empty path
                        if (filePath.empty())
                        {
                            m_recentPath = L"fbx/";
                            MessageBox(nullptr, L"Path is invalid.", L"Model Load Failed", MB_ICONHAND);
                        }
                        // Not an .fbx file
                        else if (L".fbx" != filePath.extension())
                        {
                            MessageBox(nullptr, L"File is not an FBX.", L"Model Load Failed", MB_ICONHAND);
                        }
                        // Path is outside the Content folder
                        else if (string::npos == wstring(filePath).find(PathMgr::GetContentPath()))
                        {
                            m_recentPath = L"fbx/";
                            MessageBox(nullptr, L"Model must reside under the Content folder.", L"Model Load Failed", MB_ICONHAND);
                        }
                        // Load model
                        else
                        {
                            m_recentPath = filePath.lexically_relative(PathMgr::GetContentPath()).parent_path();
                            AssetMgr::GetInst()->LoadAnimationFBX(m_modelObj->GetAnimator()->GetSkeletalMesh(),
                                                                   filePath.lexically_relative(PathMgr::GetContentPath()));
                        }
                    }
                }
            }
        }

        ImGui::TreePop();
    }

    // ==========================
    // Material
    // ==========================
    if (ImGui::TreeNodeEx("Material##ModelEditorDetails", DefaultTreeNodeFlag))
    {
        if (nullptr != m_modelObj)
        {
            MeshRender* pMeshRender = m_modelObj->GetMeshRender();
            Ptr<Mesh> pMesh = pMeshRender->GetMesh();

            if (nullptr != pMesh)
            {
                for (UINT i = 0; i < pMesh->GetSubsetCount(); ++i)
                {
                    Ptr<Material> pCurMtrl = pMeshRender->GetMaterial(i);

                    string CurMtrlname;
                    if (nullptr != pCurMtrl)
                    {
                        CurMtrlname = ToString(pCurMtrl->GetName());
                    }

                    const map<wstring, Ptr<Asset>>& mapMtrl = AssetMgr::GetInst()->GetMapAsset(ASSET_TYPE::MATERIAL);

                    if (ImGui_ComboUI(ImGui_LabelPrefix(ToString(pMesh->GetIBName(i)).c_str()).c_str(), CurMtrlname, mapMtrl))
                    {
                        m_modelObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(ToWstring(CurMtrlname)), i);
                        m_bMeshDataSaved = false;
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
            }
        }

        ImGui::TreePop();
    }

    // ==========================
    // Bone
    // ==========================
    if (nullptr != m_selectedBone)
    {
        if (ImGui::TreeNodeEx("Bone##ModelEditorDetails", DefaultTreeNodeFlag))
        {
            ImGui_InputText("Bone Name", ToString(m_selectedBone->strBoneName));

            ImGui::TreePop();
        }

        // ==========================
        // Transforms
        // ==========================
        if (ImGui::TreeNodeEx("Transforms##ModelEditorDetails", DefaultTreeNodeFlag))
        {
            // Bone
            if (ImGui::TreeNodeEx("Bone##ModelEditorDetailsTransforms", DefaultTreeNodeFlag))
            {
                Vec3 pos, rot, scale;
                ImGuizmo::DecomposeMatrixToComponents(*m_modelObj->GetAnimator()->GetBoneTransformMat(m_selectedBone->iIdx).m, pos, rot, scale);

                ImGui_DrawVec3Control("Position", pos, 1.f);
                ImGui_DrawVec3Control("Rotation", rot, DirectX::XMConvertToRadians(15.f));
                ImGui_DrawVec3Control("Scale", scale, 1.f, 1.f, D3D11_FLOAT32_MAX, 1.f);

                ImGui::TreePop();
            }

            // Offset
            if (ImGui::TreeNodeEx("Offset##ModelEditorDetailsTransforms", DefaultTreeNodeFlag))
            {
                Vec3 pos, rot, scale;
                ImGuizmo::DecomposeMatrixToComponents(*m_selectedBone->matOffset.m, pos, rot, scale);

                ImGui_DrawVec3Control("Position", pos, 1.f);
                ImGui_DrawVec3Control("Rotation", rot, DirectX::XMConvertToRadians(15.f));
                ImGui_DrawVec3Control("Scale", scale, 1.f, 1.f, D3D11_FLOAT32_MAX, 1.f);

                ImGui::TreePop();
            }

            ImGui::TreePop();
        }
    }

    // ==========================
    // Bone Socket
    // ==========================
    if (nullptr != m_selectedBoneSocket)
    {
        if (ImGui::TreeNodeEx("Socket Parameters##ModelEditorDetails", DefaultTreeNodeFlag))
        {
            char buffer[256];
            memset(buffer, 0, sizeof(buffer));
            string SocketName = ToString(m_selectedBoneSocket->SoketName);
            strcpy_s(buffer, sizeof(buffer), SocketName.c_str());

            if (ImGui::InputText(ImGui_LabelPrefix("Bone Socket Name").c_str(), buffer, sizeof(buffer), ImGuiInputTextFlags_EnterReturnsTrue))
            {
                m_selectedBoneSocket->SoketName = ToWstring(buffer);
            }

            ImGui_InputText("Bone Name",
                            ToString(m_modelObj->GetAnimator()->GetSkeletalMesh()->GetBones()->at(m_selectedBoneSocket->BoneIndex).strBoneName).c_str());

            if (ImGui_DrawVec3Control("Relative Position", m_selectedBoneSocket->RelativePosition, 0.01f, 0.f, 0.f, 0.f, 200.f))
            {
                m_bMeshSaved = false;
            }

            Vec3 rot = m_selectedBoneSocket->RelativeRotation;
            rot.ToDegree();
            if (ImGui_DrawVec3Control("Relative Rotation", rot, DirectX::XMConvertToRadians(15.f), 0.f, 0.f, 0.f, 200.f))
            {
                m_bMeshSaved = false;
            }
            rot.ToRadian();
            m_selectedBoneSocket->RelativeRotation = rot;

            if (ImGui_DrawVec3Control("Relative Scale", m_selectedBoneSocket->RelativeScale, 0.01f, 1.f, D3D11_FLOAT32_MAX, 1.f, 200.f))
            {
                m_bMeshSaved = false;
            }

            ImGui::TreePop();
        }
    }

    // ==========================
    // Options
    // ==========================
    if (ImGui::TreeNodeEx("Options##ModelEditorDetails", DefaultTreeNodeFlag))
    {
        ImGui::Checkbox(ImGui_LabelPrefix("Draw WireFrame").c_str(), &m_bDrawWireFrame);
        ImGui::Checkbox(ImGui_LabelPrefix("Render Floor").c_str(), &m_bRenderFloor);

        ImGui::TreePop();
    }

    ImGui::End();
}

void ModelEditor::DrawSkeletonTree()
{
    ImGui::Begin("Skeleton Tree##ModelEditor");

    if (nullptr != m_modelObj && nullptr != m_modelObj->GetMeshRender()->GetMesh() && m_modelObj->GetMeshRender()->GetMesh()->IsSkeletalMesh())
    {
        int NodeOpenFlag = 0;
        if (ImGui::Button("Expand All"))
        {
            NodeOpenFlag = 1;
        }
        ImGui::SameLine();
        if (ImGui::Button("Collapse All"))
        {
            NodeOpenFlag = -1;
        }

        ImGui::Separator();

        SkeletonRe(*const_cast<vector<tMTBone>*>(m_modelObj->GetMeshRender()->GetMesh()->GetBones()), 0, NodeOpenFlag);
    }

    ImGui::End();
}

void ModelEditor::SkeletonRe(vector<tMTBone>& _vecBone, int _BoneIdx, int _NodeOpenFlag)
{
    if (-1 == _NodeOpenFlag)
    {
        ImGui::SetNextItemOpen(false);
    }
    else if (1 == _NodeOpenFlag)
    {
        ImGui::SetNextItemOpen(true);
    }

    static ImGuiTreeNodeFlags DefaultTreeNodeFlag = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_OpenOnArrow;

    bool opened = ImGui::TreeNodeEx(ToString(_vecBone[_BoneIdx].strBoneName).c_str(),
                                    m_selectedBone == &_vecBone[_BoneIdx] ? ImGuiTreeNodeFlags_Selected : 0 | DefaultTreeNodeFlag);

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
    {
        m_selectedBone = &_vecBone[_BoneIdx];
        m_selectedBoneSocket = nullptr;
        m_selectedPreviewObj = nullptr;
    }

    // Bone PopUp
    string PopUpID = "BonePopUp##ModelEditor";
    PopUpID += std::to_string(_BoneIdx);

    ImGui::OpenPopupOnItemClick(PopUpID.c_str(), ImGuiPopupFlags_MouseButtonRight);

    if (ImGui::BeginPopup(PopUpID.c_str()))
    {
        if (ImGui::MenuItem("Add Socket"))
        {
            wstring SocketName = _vecBone[_BoneIdx].strBoneName;
            tBoneSocket* BoneSocket = new tBoneSocket{SocketName + L"Socket_" + to_wstring(_vecBone[_BoneIdx].vecBoneSocket.size()), _BoneIdx, Vec3(),
                                                      Vec3(), Vec3(1.f, 1.f, 1.f)};

            m_modelObj->GetAnimator()->GetSkeletalMesh()->AddBoneSocket(_BoneIdx, BoneSocket);
            m_selectedBoneSocket = BoneSocket;
            m_bMeshSaved = false;
        }

        ImGui::EndPopup();
    }

    if (opened)
    {
        // Bone Socket
        DrawBoneSocket(_vecBone[_BoneIdx]);

        for (UINT i = 0; i < (UINT)_vecBone.size(); ++i)
        {
            // Skip self when its index equals its parent index
            if (i == _BoneIdx)
                continue;

            if (_BoneIdx == _vecBone[i].iParentIdx)
            {
                SkeletonRe(_vecBone, i, _NodeOpenFlag);
            }
        }

        ImGui::TreePop();
    }
}

void ModelEditor::DrawBoneSocket(tMTBone& _Bone)
{
    static ImGuiTreeNodeFlags DefaultTreeNodeFlag = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_OpenOnArrow;

    for (UINT i = 0; i < (UINT)_Bone.vecBoneSocket.size(); ++i)
    {
        tBoneSocket* pBoneSocket = _Bone.vecBoneSocket[i];

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6667f, 0.6667f, 1.f, 1.f));
        bool bBoneSocketOpend = ImGui::TreeNodeEx(ToString(pBoneSocket->SoketName).c_str(),
                                                  m_selectedBoneSocket == pBoneSocket ? ImGuiTreeNodeFlags_Selected : 0 | DefaultTreeNodeFlag);
        ImGui::PopStyleColor();

        // Bone Socket Popup
        string BoneSocketPopUpID = "BoneSocketPopUp##ModelEditor";
        BoneSocketPopUpID += ToString(pBoneSocket->SoketName);

        ImGui::OpenPopupOnItemClick(BoneSocketPopUpID.c_str(), ImGuiPopupFlags_MouseButtonRight);

        if (ImGui::BeginPopup(BoneSocketPopUpID.c_str()))
        {
            if (ImGui::MenuItem("Delete Bone Socket"))
            {
                if (m_selectedBoneSocket == pBoneSocket)
                {
                    m_selectedBoneSocket = nullptr;
                }

                if (nullptr != m_selectedPreviewObj && m_selectedPreviewObj->GetBoneSocket() == pBoneSocket)
                {
                    m_selectedPreviewObj = nullptr;
                }

                m_modelObj->GetAnimator()->GetSkeletalMesh()->RemoveBoneSocket(_Bone.iIdx, pBoneSocket);
                --i;

                // Remove objects attached to this bone socket
                std::stack<GameObject*> stackChild;

                for (GameObject* pChild : m_modelObj->GetChildObject())
                {
                    if (pBoneSocket == pChild->GetBoneSocket())
                    {
                        stackChild.push(pChild);
                    }
                }

                while (!stackChild.empty())
                {
                    GameObject* pChild = stackChild.top();
                    stackChild.pop();

                    pChild->DisconnectWithParent();
                    delete pChild;
                    pChild = nullptr;
                }

                // Delete bone socket
                delete pBoneSocket;
                pBoneSocket = nullptr;
                m_bMeshSaved = false;
            }

            if (ImGui::BeginMenu("Add Preview Asset"))
            {
                string PreviewAssetName;
                const map<wstring, Ptr<Asset>>& mapMeshData = AssetMgr::GetInst()->GetMapAsset(ASSET_TYPE::MESHDATA);

                if (ImGui_ComboUI("Mesh Data", PreviewAssetName, mapMeshData))
                {
                    Ptr<MeshData> pMeshData = AssetMgr::GetInst()->FindAsset<MeshData>(ToWstring(PreviewAssetName));

                    if (nullptr == pMeshData)
                    {
                        // Remove all child objects bound to this socket
                        std::stack<GameObject*> stackChild;

                        for (GameObject* pChild : m_modelObj->GetChildObject())
                        {
                            if (pBoneSocket == pChild->GetBoneSocket())
                            {
                                stackChild.push(pChild);
                            }
                        }

                        while (!stackChild.empty())
                        {
                            GameObject* pChild = stackChild.top();
                            stackChild.pop();

                            pChild->DisconnectWithParent();
                            delete pChild;
                            pChild = nullptr;
                        }
                    }
                    else
                    {
                        // Attach preview object as a child of this socket
                        GameObjectEx* PreviewAssetObj = pMeshData->InstantiateEx();

                        PreviewAssetObj->GetTransform()->SetMobilityType(MOBILITY_TYPE::MOVABLE);
                        PreviewAssetObj->GetTransform()->SetAbsolute(false);

                        PreviewAssetObj->GetMeshRender()->SetFrustumCheck(false);

                        if (nullptr != PreviewAssetObj->GetAnimator())
                        {
                            PreviewAssetObj->GetAnimator()->SetAnimatorUpdateMode(AnimatorUpdateMode::UnscaledTime);
                            PreviewAssetObj->GetAnimator()->SetPlay(false);
                        }

                        PreviewAssetObj->SetBoneSocket(pBoneSocket);
                        m_modelObj->AddChild(PreviewAssetObj);
                    }
                }

                ImGui::EndMenu();
            }

            ImGui::EndPopup();
        }

        // Bone Socket Select
        if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
        {
            m_selectedBone = nullptr;
            m_selectedBoneSocket = pBoneSocket;
            m_selectedPreviewObj = nullptr;
        }

        if (bBoneSocketOpend)
        {
            // ================
            // Preview Object
            // ================
            GameObject* pDeleteObject = nullptr;
            for (GameObject* pChild : m_modelObj->GetChildObject())
            {
                if (pBoneSocket == pChild->GetBoneSocket())
                {
                    string PreviewStr = ToString(pChild->GetName());
                    PreviewStr += "##ModelEditor";
                    PreviewStr += std::to_string(pChild->GetID());

                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 0.647f, 0.f, 1.f));
                    bool bPreviewOpend =
                        ImGui::TreeNodeEx(PreviewStr.c_str(), m_selectedPreviewObj == pChild ? ImGuiTreeNodeFlags_Selected : 0 | DefaultTreeNodeFlag);
                    ImGui::PopStyleColor();

                    // Preview Object Popup
                    string PreviewObjectPopupID = "PreviewObjectPopup";
                    PreviewObjectPopupID += PreviewStr;

                    ImGui::OpenPopupOnItemClick(PreviewObjectPopupID.c_str(), ImGuiPopupFlags_MouseButtonRight);

                    if (ImGui::BeginPopup(PreviewObjectPopupID.c_str()))
                    {
                        if (ImGui::MenuItem("Delete Preview Object"))
                        {
                            pDeleteObject = pChild;
                        }

                        ImGui::EndPopup();
                    }

                    // Preview Object Select
                    if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
                    {
                        m_selectedBone = nullptr;
                        m_selectedBoneSocket = nullptr;
                        m_selectedPreviewObj = pChild;
                    }

                    if (bPreviewOpend)
                    {
                        ImGui::TreePop();
                    }
                }
            }

            if (nullptr != pDeleteObject)
            {
                if (m_selectedPreviewObj == pDeleteObject)
                {
                    m_selectedPreviewObj = nullptr;
                }

                pDeleteObject->DisconnectWithParent();
                delete pDeleteObject;
                pDeleteObject = nullptr;
            }

            ImGui::TreePop();
        }
    }
}

void ModelEditor::DrawAnimation(GameObject* _Obj, const string& _TreeNodeName)
{
    if (nullptr == _Obj || nullptr == _Obj->GetAnimator())
        return;

    static ImGuiTreeNodeFlags DefaultTreeNodeFlag = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth |
                                                    ImGuiTreeNodeFlags_AllowItemOverlap | ImGuiTreeNodeFlags_FramePadding;

    if (ImGui::TreeNodeEx(_TreeNodeName.c_str(), DefaultTreeNodeFlag))
    {
        Animator* pAnimator = _Obj->GetAnimator();
        Ptr<Mesh> pSkeletalMesh = _Obj->GetAnimator()->GetSkeletalMesh();

        // Skeletal Mesh
        if (ImGui::TreeNodeEx("Skeletal Mesh##ModelEditor Animation", DefaultTreeNodeFlag))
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
            if (ImGui::TreeNodeEx("Animation##ModelEditor Animation", DefaultTreeNodeFlag))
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

void ModelEditor::finaltick_ModelEditor(GameObject* _Obj)
{
    for (UINT i = 0; i < (UINT)COMPONENT_TYPE::END; ++i)
    {
        Component* pComp = _Obj->GetComponent((COMPONENT_TYPE)i);
        if (nullptr == pComp)
            continue;

        pComp->finaltick();
        if (i == (UINT)COMPONENT_TYPE::ANIMATOR)
        {
            _Obj->GetAnimator()->UpdateData();
        }

        vector<GameObject*>::const_iterator iter = _Obj->GetChildObject().begin();
        for (; iter != _Obj->GetChildObject().end(); ++iter)
        {
            finaltick_ModelEditor(*iter);
        }
    }
}

void ModelEditor::Resize(Vec2 resolution)
{
    if (nullptr != m_viewportRTTex)
    {
        AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"ModelEditorViewportRTTex");
        m_viewportRTTex = nullptr;
    }

    if (nullptr != m_viewportFloatRTTex)
    {
        AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"ModelEditorViewportFloatRTTex");
        m_viewportFloatRTTex = nullptr;
    }

    if (nullptr != m_viewportDSTex)
    {
        AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"ModelEditorViewportDSTex");
        m_viewportDSTex = nullptr;
    }

    m_viewportRTTex =
        AssetMgr::GetInst()->CreateTexture(L"ModelEditorViewportRTTex", (UINT)resolution.x, (UINT)resolution.y, DXGI_FORMAT_R8G8B8A8_UNORM,
                                            D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT);

    m_viewportFloatRTTex =
        AssetMgr::GetInst()->CreateTexture(L"ModelEditorViewportFloatRTTex", (UINT)resolution.x, (UINT)resolution.y, DXGI_FORMAT_R16G16B16A16_FLOAT,
                                            D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT);

    m_viewportDSTex = AssetMgr::GetInst()->CreateTexture(L"ModelEditorViewportDSTex", (UINT)resolution.x, (UINT)resolution.y,
                                                          DXGI_FORMAT_D24_UNORM_S8_UINT, D3D11_BIND_DEPTH_STENCIL, D3D11_USAGE_DEFAULT);

    if (nullptr != m_toneMappingObj)
    {
        m_toneMappingObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_viewportFloatRTTex);
    }
}

void ModelEditor::SetModel(Ptr<MeshData> _MeshData)
{
    if (nullptr != m_modelObj)
    {
        delete m_modelObj;
        m_modelObj = nullptr;
    }

    // Reset bone selection state
    m_selectedBone = nullptr;
    m_selectedBoneSocket = nullptr;
    m_selectedPreviewObj = nullptr;
    m_bMeshSaved = true;
    m_bMeshDataSaved = true;

    if (nullptr == _MeshData)
    {
        m_meshDataPath.clear();
        return;
    }

    m_meshDataPath = _MeshData->GetKey();
    m_modelObj = _MeshData->InstantiateEx();

    m_modelObj->GetTransform()->SetMobilityType(MOBILITY_TYPE::MOVABLE);
    m_modelObj->GetTransform()->SetLocalPos(Vec3(0.f, 150.f, 0.f));
    m_modelObj->GetTransform()->SetLocalRotation(Vec3(0.f, XM_PI, 0.f));
    m_modelObj->GetTransform()->SetLocalScale(Vec3(100.f, 100.f, 100.f));

    m_modelObj->GetMeshRender()->SetFrustumCheck(false);

    if (nullptr != m_modelObj->GetAnimator())
    {
        m_modelObj->GetAnimator()->SetAnimatorUpdateMode(AnimatorUpdateMode::UnscaledTime);
        m_modelObj->GetAnimator()->SetPlay(false);
    }

    m_bDrawWireFrame = false;
}

void ModelEditor::NotifiedAnimationLoaded()
{
    if (nullptr == m_modelObj || nullptr == m_modelObj->GetAnimator() || !m_modelObj->GetAnimator()->IsValid())
        return;

    m_modelObj->GetAnimator()->SetSkeletalMesh(m_modelObj->GetAnimator()->GetSkeletalMesh());
    m_bMeshSaved = false;
}

} // namespace forest
