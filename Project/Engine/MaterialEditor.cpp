#include "pch.h"
#include "MaterialEditor.h"
#include "EditorMgr.h"
#include "LevelMgr.h"
#include "KeyMgr.h"
#include "RenderMgr.h"

#include "Level.h"
#include "components.h"
#include "GameObjectEx.h"
#include "Device.h"
#include "ConstBuffer.h"
#include "MRT.h"


namespace forest
{
MaterialEditor::MaterialEditor()
    : Editor(EDITOR_TYPE::MATERIAL)
    , m_mtrl()
    , m_viewportRTTex(nullptr)
    , m_viewportCam(nullptr)
    , m_viewportObj(nullptr)
    , m_lightObj(nullptr)
    , m_lightBuffer(nullptr)
{
}

MaterialEditor::~MaterialEditor()
{
    if (nullptr != m_viewportCam)
    {
        delete m_viewportCam->GetOwner();
        m_viewportCam = nullptr;
    }

    if (nullptr != m_viewportObj)
    {
        delete m_viewportObj;
        m_viewportObj = nullptr;
    }

    if (nullptr != m_lightObj)
    {
        delete m_lightObj;
        m_lightObj = nullptr;
    }

    if (nullptr != m_lightBuffer)
    {
        delete m_lightBuffer;
        m_lightBuffer = nullptr;
    }
}

void MaterialEditor::init()
{
    // RenderTarget
    m_viewportRTTex = AssetMgr::GetInst()->CreateTexture(L"MtrlEditorViewportTex", 1280, 1280, DXGI_FORMAT_R16G16B16A16_FLOAT,
                                                          D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT);

    // Camera
    GameObjectEx* pCam = new GameObjectEx;

    pCam->SetName(L"Editor Camera");
    pCam->AddComponent(new Transform);
    pCam->AddComponent(new Camera);

    m_viewportCam = pCam->GetCamera();

    m_viewportCam->LayerMaskAll();
    m_viewportCam->SetProjType(PROJ_TYPE::PERSPECTIVE);
    m_viewportCam->SetFOV(XM_PI / 2.f);
    m_viewportCam->SetFar(10000.f);
    m_viewportCam->SetHDRI(true);
    m_viewportCam->SetCameraPriority(-100);

    // Object
    m_viewportObj = new GameObjectEx;
    m_viewportObj->SetName(L"Object");
    m_viewportObj->AddComponent(new Transform);
    m_viewportObj->AddComponent(new MeshRender);

    m_viewportObj->GetMeshRender()->SetFrustumCheck(false);
    m_viewportObj->GetMeshRender()->SetCastShadow(false);

    m_viewportObj->GetTransform()->SetLocalPos(Vec3(0.f, 0.f, 500.f));
    m_viewportObj->GetTransform()->SetLocalScale(Vec3(250.f, 250.f, 250.f));
    m_viewportObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"SphereMesh"));

    // Light
    m_lightObj = new GameObjectEx;
    m_lightObj->SetName(L"Point Light");
    m_lightObj->AddComponent(new Transform);
    m_lightObj->AddComponent(new Light);

    m_lightObj->GetTransform()->SetLocalPos(Vec3(250.f, 500.f, 0.f));
    m_lightObj->GetLight()->SetLightType(LIGHT_TYPE::POINT);
    m_lightObj->GetLight()->SetLightRadiance(Vec3(2.f, 2.f, 2.f));
    m_lightObj->GetLight()->SetRadius(10.f);
    m_lightObj->GetLight()->GetLightCam()->GetCamera()->SetCameraPriority(-100);

    m_lightBuffer = new StructuredBuffer;
    m_lightBuffer->Create(sizeof(tLightInfo), 1, SB_TYPE::READ_ONLY, true);
}

void MaterialEditor::render()
{
    if (nullptr == m_mtrl.Get())
        return;

    ImGui_SetWindowClass(GetEditorType());
    DrawViewport();

    ImGui_SetWindowClass(GetEditorType());
    DrawDetails();
}

void MaterialEditor::DrawViewport()
{
    ImGui::Begin("Viewport##MaterialEditor");

    // Object Drag Rotation
    if (ImGui::IsWindowHovered() && KEY_PRESSED(KEY::LBTN))
    {
        Vec2 vDrag = KeyMgr::GetInst()->GetMouseDrag();
        Vec3 vRot = m_viewportObj->GetTransform()->GetLocalRotation();
        vRot.y -= vDrag.x * XM_PI / 720.f;
        vRot.x -= vDrag.y * XM_PI / 720.f;
        m_viewportObj->GetTransform()->SetLocalRotation(vRot);
    }

    // Bind render target
    CONTEXT->ClearRenderTargetView(m_viewportRTTex->GetRTV().Get(), Vec4(0.f, 0.f, 0.f, 1.f));
    CONTEXT->OMSetRenderTargets(1, m_viewportRTTex->GetRTV().GetAddressOf(), NULL);
    Device::GetInst()->SetViewport(1280.f, 1280.f);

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

    tLightInfo CopyInfo = {};
    CopyInfo = info;
    CopyInfo.vWorldPos = m_lightObj->GetTransform()->GetWorldPos();
    CopyInfo.vWorldDir = m_lightObj->GetTransform()->GetWorldDir(DIR_TYPE::FRONT);
    CopyInfo.viewMat = Matrix();
    CopyInfo.projMat = Matrix();
    CopyInfo.invProj = Matrix();

    m_lightBuffer->SetData(&CopyInfo, 1);
    m_lightBuffer->UpdateData(14);

    // Render
    if (nullptr != m_mtrl->GetShader())
    {
        m_viewportObj->GetMeshRender()->SetMaterial(m_mtrl, 0);
        m_viewportObj->render();
    }

    ImGui::Image((void*)m_viewportRTTex->GetSRV().Get(), ImGui::GetContentRegionAvail());

    // Restore render target
    RenderMgr::GetInst()->GetMRT(MRT_TYPE::SWAPCHAIN)->OMSet();
    for (UINT i = 0; i < TEX_PARAM::TEX_END; i++)
    {
        Texture::Clear(i);
    }

    ImGui::End();
}

void MaterialEditor::DrawDetails()
{
    ImGui::Begin("Details##MaterialEditor");

    ImGui_InputText("Material Name", ToString(m_mtrl->GetName()));

    ImGuiTreeNodeFlags DefaultTreeNodeFlag = ImGuiTreeNodeFlags_Framed | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_AllowItemOverlap |
                                             ImGuiTreeNodeFlags_FramePadding | ImGuiTreeNodeFlags_DefaultOpen;

    // Material Coefficient
    if (ImGui::TreeNodeEx("Material Coefficient##MaterialEditor", DefaultTreeNodeFlag, "Material Coefficient"))
    {
        tMtrlConst& MtrlConst = m_mtrl->m_const;

        ImGui::ColorEdit4(ImGui_LabelPrefix("Albedo").c_str(), &MtrlConst.mtrl.vAlbedo.x);
        ImGui::ColorEdit4(ImGui_LabelPrefix("Diffuse").c_str(), &MtrlConst.mtrl.vDiffuse.x);
        ImGui::ColorEdit4(ImGui_LabelPrefix("Specular").c_str(), &MtrlConst.mtrl.vSpecular.x);
        ImGui::SliderFloat(ImGui_LabelPrefix("Metallic").c_str(), &MtrlConst.mtrl.vMetallic, 0.f, 1.f);
        ImGui::SliderFloat(ImGui_LabelPrefix("Roughness").c_str(), &MtrlConst.mtrl.vRoughness, 0.f, 1.f);
        ImGui::ColorEdit4(ImGui_LabelPrefix("Emission").c_str(), &MtrlConst.mtrl.vEmission.x);

        ImGui::TreePop();
    }

    // Shader
    Ptr<GraphicsShader> pShader = m_mtrl->GetShader();

    if (ImGui::TreeNodeEx("Shader##MaterialEditor", DefaultTreeNodeFlag, "Shader"))
    {
        // Shader Name Combobox
        {
            string ShaderName = string();
            if (nullptr != pShader)
                ShaderName += ToString(pShader->GetName());

            const map<wstring, Ptr<Asset>>& ShadersMap = AssetMgr::GetInst()->GetMapAsset(ASSET_TYPE::GRAPHICS_SHADER);

            if (ImGui_ComboUI(ImGui_LabelPrefix("Shader Name").c_str(), ShaderName, ShadersMap))
            {
                m_mtrl->SetShader(AssetMgr::GetInst()->FindAsset<GraphicsShader>(ToWstring(ShaderName)));
            }
        }

        ImGui::Separator();

        // Scaler Parameter
        if (nullptr != pShader)
        {
            const vector<tScalarParam>& ScalerParams = pShader->GetScalarParam();

            for (int i = 0; i < ScalerParams.size(); i++)
            {
                switch (ScalerParams[i].Type)
                {
                case INT_0:
                case INT_1:
                case INT_2:
                case INT_3: {
                    ImGui::DragInt(ImGui_LabelPrefix(ScalerParams[i].Desc.c_str()).c_str(), (int*)m_mtrl->GetScalarParam(ScalerParams[i].Type),
                                   ScalerParams[i].DragSpeed);
                }
                break;
                case FLOAT_0:
                case FLOAT_1:
                case FLOAT_2:
                case FLOAT_3: {
                    ImGui::DragFloat(ImGui_LabelPrefix(ScalerParams[i].Desc.c_str()).c_str(), (float*)m_mtrl->GetScalarParam(ScalerParams[i].Type),
                                     ScalerParams[i].DragSpeed);
                }
                break;
                case VEC2_0:
                case VEC2_1:
                case VEC2_2:
                case VEC2_3: {
                    ImGui::DragFloat2(ImGui_LabelPrefix(ScalerParams[i].Desc.c_str()).c_str(), (float*)m_mtrl->GetScalarParam(ScalerParams[i].Type),
                                      ScalerParams[i].DragSpeed);
                }
                break;
                case VEC4_0:
                case VEC4_1:
                case VEC4_2:
                case VEC4_3: {
                    ImGui::DragFloat4(ImGui_LabelPrefix(ScalerParams[i].Desc.c_str()).c_str(), (float*)m_mtrl->GetScalarParam(ScalerParams[i].Type),
                                      ScalerParams[i].DragSpeed);
                }
                break;
                case MAT_0:
                case MAT_1:
                case MAT_2:
                case MAT_3: {
                }
                break;
                }
            }

            ImGui::Separator();

            // Texture
            const vector<tTexParam>& TexParams = pShader->GetTexParam();
            constexpr float IMAGE_BASE_SIZE = 100.0f;

            for (int i = 0; i < TexParams.size(); i++)
            {
                Ptr<Texture> pTex = m_mtrl->GetTexParam(TexParams[i].Type);
                string CurTextureName = string();
                ID3D11ShaderResourceView* pSRV = nullptr;

                // Texture Render
                {
                    if (nullptr != pTex.Get())
                    {
                        pSRV = pTex->GetSRV().Get();
                        CurTextureName = ToString(pTex->GetName());
                    }
                    else
                        pSRV = AssetMgr::GetInst()->Load<Texture>(L"Texture/missing_texture.png", L"Texture/missing_texture.png")->GetSRV().Get();

                    ImGui::Columns(2);
                    ImGui::SetColumnWidth(0, 250);
                    ImGui::Spacing();
                    ImGui::Dummy(ImVec2(0.f, 30.f));
                    ImGui::Text(TexParams[i].Desc.c_str());
                    ImGui::NextColumn();

                    ImGui::Image((void*)pSRV, ImVec2(IMAGE_BASE_SIZE, IMAGE_BASE_SIZE));
                }

                // Delete Texture Popup
                {
                    string PopupID = "Delete Texture##MaterialEditor";
                    PopupID += TexParams[i].Desc;
                    ImGui::OpenPopupOnItemClick(PopupID.c_str(), ImGuiPopupFlags_MouseButtonRight);

                    if (ImGui::BeginPopup(PopupID.c_str()))
                    {
                        if (ImGui::MenuItem("Delete Texture"))
                        {
                            m_mtrl->SetTexParam(TexParams[i].Type, nullptr);
                        }

                        ImGui::EndPopup();
                    }
                }

                ImGui::SameLine();

                // Textures Combobox
                if (ImGui_TexturesComboUI(string("##MaterialEditorTextures" + TexParams[i].Desc).c_str(), CurTextureName))
                {
                    m_mtrl->SetTexParam(TexParams[i].Type, AssetMgr::GetInst()->FindAsset<Texture>(ToWstring(CurTextureName)));
                }

                ImGui::Columns(1);
            }
        }

        ImGui::TreePop();
    }

    ImGui::End();
}

void MaterialEditor::tick()
{
    m_viewportCam->GetOwner()->tick();
    m_viewportObj->tick();

    m_lightObj->GetTransform()->tick();
}

void MaterialEditor::finaltick()
{
    m_viewportCam->GetOwner()->finaltick();
    m_viewportObj->finaltick();

    // Skip Light Register
    m_lightObj->GetTransform()->finaltick();
}

void MaterialEditor::render(bool* open)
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

    ImGuiID dockSpace = ImGui::GetID("Material Editor DockSpace");
    ImGui::DockSpace(dockSpace);

    // =====================================
    // Material Editor Render
    // =====================================
    render();

    ImGui::End();
}

} // namespace forest
