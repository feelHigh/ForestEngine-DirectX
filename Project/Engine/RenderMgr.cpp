#include "pch.h"
#include "RenderMgr.h"

#include "StructuredBuffer.h"

#include "TimeMgr.h"
#include "AssetMgr.h"
#include "LevelMgr.h"
#include "EditorMgr.h"

#include "Device.h"
#include "components.h"

#include "ConstBuffer.h"
#include "MRT.h"
#include "Level.h"


namespace forest
{
RenderMgr::RenderMgr()
    : m_arrMRT{}
    , m_mainCam(nullptr)
    , m_editorCam(nullptr)
    , m_rTCopyTex(nullptr)
    , m_iDMapTex(nullptr)
    , m_iDMapDSTex(nullptr)
    , m_postProcessTex_LDRI(nullptr)
    , m_postProcessTex_HDRI(nullptr)
    , m_floatRTTex(nullptr)
    , m_light2DBuffer(nullptr)
    , m_lightBuffer(nullptr)
    , m_pDebugObj(nullptr)
    , m_bShowDebugRender(true)
    , m_vecNoiseTex{}
    , m_depthOnlyTex{}
    , m_postEffectObj(nullptr)
    , m_bEnableBloom(false)
    , m_bloomLevels(5)
    , m_bloomRTTex_LDRI(nullptr)
    , m_bloomTextures_LDRI{}
    , m_samplingObj(nullptr)
    , m_blurXObj(nullptr)
    , m_blurYObj(nullptr)
    , m_combineObj(nullptr)
    , m_bloomTextures_HDRI{}
    , m_bloomDownObj(nullptr)
    , m_bloomUpObj(nullptr)
    , m_toneMappingObj(nullptr)
    , m_bEnableDepthMasking(false)
    , m_depthMaskingTex(nullptr)
    , m_depthMaskingObj(nullptr)
    , m_depthMaskingLayerMask(0)
    , m_cameraPreviewTex(nullptr)
    , m_bEnableDOF(false)
    , m_dOFObj(nullptr)
    , m_bEnableMotionBlur(false)
    , m_motionVectorTex(nullptr)
    , m_motionBlurObj(nullptr)
{
    RENDER_FUNC = &RenderMgr::render_play;

    DepthMaskingLayerMask(4, true);
    DepthMaskingLayerMask(6, true);
    DepthMaskingLayerMask(7, true);

#ifdef DISTRIBUTE
    m_bShowDebugRender = false;
#endif // DISTRIBUTE
}

RenderMgr::~RenderMgr()
{
    Delete_Array(m_arrMRT);

    if (nullptr != m_pDebugObj)
    {
        delete m_pDebugObj;
        m_pDebugObj = nullptr;
    }

    if (nullptr != m_light2DBuffer)
    {
        delete m_light2DBuffer;
        m_light2DBuffer = nullptr;
    }

    if (nullptr != m_lightBuffer)
    {
        delete m_lightBuffer;
        m_lightBuffer = nullptr;
    }

    if (nullptr != m_samplingObj)
    {
        delete m_samplingObj;
        m_samplingObj = nullptr;
    }

    if (nullptr != m_blurXObj)
    {
        delete m_blurXObj;
        m_blurXObj = nullptr;
    }

    if (nullptr != m_blurYObj)
    {
        delete m_blurYObj;
        m_blurYObj = nullptr;
    }

    if (nullptr != m_combineObj)
    {
        delete m_combineObj;
        m_combineObj = nullptr;
    }

    if (nullptr != m_bloomDownObj)
    {
        delete m_bloomDownObj;
        m_bloomDownObj = nullptr;
    }

    if (nullptr != m_bloomUpObj)
    {
        delete m_bloomUpObj;
        m_bloomUpObj = nullptr;
    }

    if (nullptr != m_toneMappingObj)
    {
        delete m_toneMappingObj;
        m_toneMappingObj = nullptr;
    }

    if (nullptr != m_postEffectObj)
    {
        delete m_postEffectObj;
        m_postEffectObj = nullptr;
    }

    if (nullptr != m_depthMaskingObj)
    {
        delete m_depthMaskingObj;
        m_depthMaskingObj = nullptr;
    }

    if (nullptr != m_dOFObj)
    {
        delete m_dOFObj;
        m_dOFObj = nullptr;
    }

    if (nullptr != m_motionBlurObj)
    {
        delete m_motionBlurObj;
        m_motionBlurObj = nullptr;
    }
}

void RenderMgr::render()
{
    // Camera Preview
    render_CameraPreview();

    render_Clear(Vec4(0.f, 0.f, 0.f, 1.f));

    UpdateData();

    if (nullptr != m_mainCam)
    {
        // Depth Only Pass
        m_mainCam->SortShadowMapObject();
        m_mainCam->render_DepthOnly(m_depthOnlyTex);
        m_depthOnlyTex->UpdateData(28);

        // Depth Masking Pass
        if (m_bEnableDepthMasking)
        {
            UINT LasyerMask = m_mainCam->GetLayerMask();
            m_mainCam->LayerMask(m_depthMaskingLayerMask);

            m_mainCam->SortShadowMapObject();
            m_mainCam->render_DepthOnly(m_depthMaskingTex);
            m_depthMaskingTex->UpdateData(29);
            m_depthMaskingObj->GetMeshRender()->GetMaterial(0)->SetScalarParam(FLOAT_0, m_mainCam->GetFar());

            m_mainCam->LayerMask(LasyerMask);
        }
    }

    // Dynamic Shadow Depth Map
    render_DynamicShadowDepth();

    // Rendering
    (this->*RENDER_FUNC)();

    // Debug
    render_debug();

    Clear();
}

void RenderMgr::render_Clear(const Vec4& Color)
{
    // MRT Clear
    for (UINT i = 0; i < (UINT)MRT_TYPE::END; i++)
    {
        if (nullptr != m_arrMRT[i])
        {
            m_arrMRT[i]->Clear();
        }
    }

    CONTEXT->ClearRenderTargetView(m_iDMapTex->GetRTV().Get(), Color);
    CONTEXT->ClearDepthStencilView(m_iDMapDSTex->GetDSV().Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.f, 0);

    CONTEXT->ClearRenderTargetView(m_postProcessTex_LDRI->GetRTV().Get(), Color);
    CONTEXT->ClearRenderTargetView(m_postProcessTex_HDRI->GetRTV().Get(), Color);

    CONTEXT->ClearDepthStencilView(m_depthOnlyTex->GetDSV().Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
    CONTEXT->ClearDepthStencilView(m_depthMaskingTex->GetDSV().Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);

    CONTEXT->ClearRenderTargetView(m_bloomRTTex_LDRI->GetRTV().Get(), Vec4(0.f, 0.f, 0.f, 1.f));

    for (UINT i = 0; i < m_bloomTextures_LDRI.size(); i++)
    {
        CONTEXT->ClearRenderTargetView(m_bloomTextures_LDRI[i]->GetRTV().Get(), Color);
    }

    for (UINT i = 0; i < m_blurTextures.size(); i++)
    {
        CONTEXT->ClearRenderTargetView(m_blurTextures[i]->GetRTV().Get(), Color);
    }

    for (UINT i = 0; i < m_bloomTextures_HDRI.size(); i++)
    {
        CONTEXT->ClearRenderTargetView(m_bloomTextures_HDRI[i]->GetRTV().Get(), Color);
    }
}

void RenderMgr::render_play()
{
    if (m_vecCam.empty())
        return;

    m_mainCam = m_vecCam[0];

    for (size_t i = 0; i < m_vecCam.size(); ++i)
    {
        if (nullptr == m_vecCam[i])
            continue;

        m_vecCam[i]->SortObject();

        // Main Camera
        if (0 == i)
        {
            m_vecCam[i]->render_Deferred();
            m_vecCam[i]->render_Forward();
            m_vecCam[i]->render_Postprocess();
        }
        else
        {
            m_vecCam[i]->render_Forward();
        }
    }
}

void RenderMgr::render_editor()
{
    if (nullptr == m_editorCam)
        return;

    m_mainCam = m_editorCam;

    m_editorCam->SortObject();
    m_editorCam->render_Deferred();
    m_editorCam->render_Forward();
    m_editorCam->render_Postprocess();
}

void RenderMgr::render_CameraPreview()
{
    if (!EditorMgr::GetInst()->IsEnabled() || LevelMgr::GetInst()->GetCurrentLevel()->GetState() == LEVEL_STATE::PLAY)
        return;

    GameObject* SelectedObj = EditorMgr::GetInst()->GetSelectedObject();
    if (nullptr == SelectedObj || nullptr == SelectedObj->GetCamera())
        return;

    render_Clear(Vec4(0.f, 0.f, 0.f, 1.f));

    Camera* originMainCam = m_mainCam;
    m_mainCam = SelectedObj->GetCamera();
    UpdateData();

    // Depth Only Pass
    m_mainCam->SortShadowMapObject(MOBILITY_TYPE::STATIC | MOBILITY_TYPE::MOVABLE);
    m_mainCam->render_DepthOnly(m_depthOnlyTex);

    // Dynamic Shadow Depth Map
    render_DynamicShadowDepth();

    m_mainCam->SortObject();
    if (0 == m_mainCam->GetCameraPriority())
        m_mainCam->render_Deferred();
    m_mainCam->render_Forward();
    m_mainCam->render_Postprocess();

    Ptr<Texture> pRTTex = AssetMgr::GetInst()->FindAsset<Texture>(L"RenderTargetTex");
    CONTEXT->CopyResource(m_cameraPreviewTex->GetTex2D().Get(), pRTTex->GetTex2D().Get());
    m_mainCam = originMainCam;

    // Light DepthMap Clear
    Texture::Clear(23);
}

void RenderMgr::render_debug()
{
    if (nullptr == m_mainCam || !m_bShowDebugRender)
    {
        m_dbgShapeInfo.clear();
        return;
    }

    m_arrMRT[(UINT)MRT_TYPE::SWAPCHAIN]->OMSet();

    g_Transform.matView = m_mainCam->GetViewMat();
    g_Transform.matViewInv = m_mainCam->GetViewInvMat();
    g_Transform.matProj = m_mainCam->GetProjMat();
    g_Transform.matProjInv = m_mainCam->GetProjInvMat();

    list<tDebugShapeInfo>::iterator iter = m_dbgShapeInfo.begin();
    for (; iter != m_dbgShapeInfo.end();)
    {
        m_pDebugObj->GetMeshRender()->SetMesh((*iter).pMesh);

        static Ptr<Material> pMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"DebugShapeMtrl");
        m_pDebugObj->GetMeshRender()->SetMaterial(pMtrl, 0);
        pMtrl->SetScalarParam(VEC4_0, (*iter).vColor);

        DS_TYPE PrevDSType = pMtrl->GetShader()->GetDSType();
        if ((*iter).bDepthTest)
        {
            pMtrl->GetShader()->SetDSType(DS_TYPE::LESS);
        }

        D3D11_PRIMITIVE_TOPOLOGY PrevTopology = pMtrl->GetShader()->GetTopology();
        if (!(DEBUG_SHAPE::RECT == (*iter).eShape || DEBUG_SHAPE::CIRCLE == (*iter).eShape || DEBUG_SHAPE::CONE == (*iter).eShape ||
              DEBUG_SHAPE::MESH == (*iter).eShape))
        {
            pMtrl->GetShader()->SetTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
        }

        m_pDebugObj->GetTransform()->SetWorldMat((*iter).matWorld);

        m_pDebugObj->render(pMtrl);

        pMtrl->GetShader()->SetDSType(PrevDSType);
        pMtrl->GetShader()->SetTopology(PrevTopology);

        // Duration Check
        (*iter).fLifeTime += DT;
        if ((*iter).fDuration <= (*iter).fLifeTime)
        {
            iter = m_dbgShapeInfo.erase(iter);
        }
        else
        {
            ++iter;
        }
    }
}

void RenderMgr::render_postprocess_LDRI()
{
    if (m_bEnableBloom)
    {
        BlurTexture(m_bloomRTTex_LDRI, m_bloomLevels, true);

        // Combine
        CopyRTTexToRTCopyTex();
        m_arrMRT[(UINT)MRT_TYPE::SWAPCHAIN]->OMSet();
        m_combineObj->render();
        Texture::Clear(0);
        Texture::Clear(1);
    }

    render_postprocess();
}

void RenderMgr::render_postprocess_HDRI()
{
    // =================
    // PostEffect        RTV(PostProcess), SRV(floatRTTex DepthOnlyTex)
    // =================
    CONTEXT->OMSetRenderTargets(1, m_postProcessTex_HDRI->GetRTV().GetAddressOf(), NULL);
    m_postEffectObj->render();
    Texture::Clear(0);
    Texture::Clear(1);
    CONTEXT->CopyResource(m_floatRTTex->GetTex2D().Get(), m_postProcessTex_HDRI->GetTex2D().Get());

    // =================
    // Depth Masking
    // =================
    if (m_bEnableDepthMasking)
    {
        CONTEXT->OMSetRenderTargets(1, m_postProcessTex_HDRI->GetRTV().GetAddressOf(), NULL);
        m_depthMaskingObj->render();
        Texture::Clear(0);
        Texture::Clear(1);
        CONTEXT->CopyResource(m_floatRTTex->GetTex2D().Get(), m_postProcessTex_HDRI->GetTex2D().Get());
    }

    // =================
    // Bloom
    // =================
    Ptr<Material> pToneMappingMtrl = m_toneMappingObj->GetMeshRender()->GetMaterial(0);
    pToneMappingMtrl->SetScalarParam(INT_0, m_bEnableBloom);

    if (m_bEnableBloom)
    {
        m_arrMRT[(UINT)MRT_TYPE::HDRI]->OMSet();
        CopyToPostProcessTex_HDRI();

        Vec2 FilterRadiusThreshold = *(Vec2*)pToneMappingMtrl->GetScalarParam(VEC2_0);

        // Bloom Down
        Ptr<Material> pBloomDownMtrl = m_bloomDownObj->GetMeshRender()->GetMaterial(0);
        for (UINT i = 0; i < m_bloomLevels - 1; i++)
        {
            if (i == 0)
            {
                pBloomDownMtrl->SetTexParam(TEX_0, m_postProcessTex_HDRI);
                pBloomDownMtrl->SetScalarParam(FLOAT_0, (float)m_postProcessTex_HDRI->GetWidth());
                pBloomDownMtrl->SetScalarParam(FLOAT_1, (float)m_postProcessTex_HDRI->GetHeight());
                pBloomDownMtrl->SetScalarParam(FLOAT_2, FilterRadiusThreshold.y); // apply threshold only on first downsample
            }
            else
            {
                pBloomDownMtrl->SetTexParam(TEX_0, m_bloomTextures_HDRI[i - 1]);
                pBloomDownMtrl->SetScalarParam(FLOAT_0, (float)m_bloomTextures_HDRI[i - 1]->GetWidth());
                pBloomDownMtrl->SetScalarParam(FLOAT_1, (float)m_bloomTextures_HDRI[i - 1]->GetHeight());
                pBloomDownMtrl->SetScalarParam(FLOAT_2, 0.f);
            }

            Device::GetInst()->SetViewport((float)m_bloomTextures_HDRI[i]->GetWidth(), (float)m_bloomTextures_HDRI[i]->GetHeight());
            CONTEXT->OMSetRenderTargets(1, m_bloomTextures_HDRI[i]->GetRTV().GetAddressOf(), NULL);
            m_bloomDownObj->render();
            Texture::Clear(0);
        }

        // Bloom Up
        Ptr<Material> pBloomUpMtrl = m_bloomUpObj->GetMeshRender()->GetMaterial(0);
        for (UINT i = 0; i < m_bloomLevels - 1; i++)
        {
            int level = m_bloomLevels - 2 - i;
            pBloomUpMtrl->SetTexParam(TEX_0, m_bloomTextures_HDRI[level]);
            pBloomUpMtrl->SetScalarParam(FLOAT_0, (float)m_bloomTextures_HDRI[level]->GetWidth());
            pBloomUpMtrl->SetScalarParam(FLOAT_1, (float)m_bloomTextures_HDRI[level]->GetHeight());
            pBloomUpMtrl->SetScalarParam(FLOAT_2, FilterRadiusThreshold.x);

            if (i == m_bloomLevels - 2)
            {
                Device::GetInst()->SetViewport((float)m_postProcessTex_HDRI->GetWidth(), (float)m_postProcessTex_HDRI->GetHeight());
                CONTEXT->OMSetRenderTargets(1, m_postProcessTex_HDRI->GetRTV().GetAddressOf(), NULL);
            }
            else
            {
                Device::GetInst()->SetViewport((float)m_bloomTextures_HDRI[level - 1]->GetWidth(),
                                                (float)m_bloomTextures_HDRI[level - 1]->GetHeight());
                CONTEXT->OMSetRenderTargets(1, m_bloomTextures_HDRI[level - 1]->GetRTV().GetAddressOf(), NULL);
            }

            m_bloomUpObj->render();
            Texture::Clear(0);
        }
    }

    // =============================
    // Tone Mapping + Bloom Combine
    // =============================
    m_arrMRT[(UINT)MRT_TYPE::SWAPCHAIN]->OMSet();
    m_toneMappingObj->render();
    Texture::Clear(0);
    Texture::Clear(1);

    render_postprocess();
}

void RenderMgr::render_postprocess()
{
    m_arrMRT[(UINT)MRT_TYPE::SWAPCHAIN]->OMSet();

    // ===============
    // Depth of Field
    // ===============
    if (m_bEnableDOF)
    {
        CopyRTTexToRTCopyTex();
        CopyToPostProcessTex_LDRI();
        m_postProcessTex_LDRI->UpdateData(15);

        BlurTexture(m_rTCopyTex, 2);

        m_dOFObj->render();
        Texture::Clear(15);
    }

    // ===============
    // Motion Blur
    // ===============
    if (m_bEnableMotionBlur)
    {
        CopyToPostProcessTex_LDRI();
        m_postProcessTex_LDRI->UpdateData(15);

        m_motionBlurObj->render();
        Texture::Clear(0);
        Texture::Clear(15);
    }
}

void RenderMgr::render_StaticShadowDepth()
{
    vector<Light*> vecStaticLight;

    // walk level to collect static lights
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

                if (!pObject->IsActive())
                    continue;

                if (nullptr != pObject->GetLight() && MOBILITY_TYPE::STATIC == pObject->GetTransform()->GetMobilityType())
                {
                    vecStaticLight.push_back(pObject->GetLight());
                }

                const vector<GameObject*>& vecChildObj = pObject->GetChildObject();
                for (size_t i = 0; i < vecChildObj.size(); ++i)
                {
                    queue.push_back(vecChildObj[i]);
                }
            }
        }
    }

    // no static lights in this level
    if (vecStaticLight.empty())
        return;

    for (UINT i = 0; i < vecStaticLight.size(); ++i)
    {
        vecStaticLight[i]->SetShadowIdx(1 + i);

        // Rendering
        vecStaticLight[i]->render_ShadowDepth(MOBILITY_TYPE::STATIC);

        // bind to slots 24,25,26
        vecStaticLight[i]->GetDepthMapTex()->UpdateData(i + 24);
    }
}

void RenderMgr::render_DynamicShadowDepth()
{
    for (int i = 0; i < m_vecLight.size(); i++)
    {
        if (0 == m_vecLight[i]->GetShadowIdx())
        {
            // Rendering
            m_vecLight[i]->render_ShadowDepth(MOBILITY_TYPE::STATIC | MOBILITY_TYPE::MOVABLE);

            // Bind
            m_vecLight[i]->GetDepthMapTex()->UpdateData(23);

            break;
        }
    }
}

void RenderMgr::UpdateData()
{
    // light counts in GlobalData
    g_Global.g_Light2DCount = (UINT)m_vecLight2D.size();
    g_Global.g_LightCount = (UINT)m_vecLight.size();

    // main camera world position
    if (nullptr != m_mainCam)
    {
        g_Global.g_eyeWorld = m_mainCam->GetTransform()->GetWorldPos();
    }
    else
    {
        g_Global.g_eyeWorld = Vec3();
    }

    // bind global constant buffer
    ConstBuffer* pGlobalBuffer = Device::GetInst()->GetConstBuffer(CB_TYPE::GLOBAL_DATA);
    pGlobalBuffer->SetData(&g_Global);
    pGlobalBuffer->UpdateData();
    pGlobalBuffer->UpdateData_CS();

    // Light2D
    static vector<tLightInfo> vecLight2DInfo;

    for (UINT i = 0; i < m_vecLight2D.size(); ++i)
    {
        const tLightInfo& info = m_vecLight2D[i]->GetLightInfo();
        vecLight2DInfo.push_back(info);
    }

    m_light2DBuffer->SetData(vecLight2DInfo.data(), (UINT)vecLight2DInfo.size());
    m_light2DBuffer->UpdateData(13);

    vecLight2DInfo.clear();

    // Light
    static vector<tLightInfo> vecLightInfo;

    bool bRegisteredDynamicShadow = false;
    LEVEL_STATE LevelState = LevelMgr::GetInst()->GetCurrentLevel()->GetState();

    // Dynamic Shadow Setup
    for (UINT i = 0; i < m_vecLight.size(); ++i)
    {
        // reset shadow index for all lights when stopped
        if (LevelState == LEVEL_STATE::STOP)
        {
            m_vecLight[i]->SetShadowIdx(-1);
        }

        // assign dynamic shadow slot to first movable light
        if (!bRegisteredDynamicShadow && MOBILITY_TYPE::MOVABLE == m_vecLight[i]->GetTransform()->GetMobilityType())
        {
            m_vecLight[i]->SetShadowIdx(0);
            bRegisteredDynamicShadow = true; // only register the first dynamic light
        }

        const tLightInfo& info = m_vecLight[i]->GetLightInfo();
        vecLightInfo.push_back(info);
    }

    m_lightBuffer->SetData(vecLightInfo.data(), (UINT)vecLightInfo.size());
    m_lightBuffer->UpdateData(14);

    vecLightInfo.clear();
}

void RenderMgr::Clear()
{
    m_vecLight2D.clear();
    m_vecLight.clear();

    // Light DepthMap Clear
    Texture::Clear(23);
    // Depth Only
    Texture::Clear(28);
    // Depth Masking
    Texture::Clear(29);
}

void RenderMgr::RegisterCamera(Camera* _Cam, int _Idx)
{
    if (_Idx < 0)
        return;

    if (m_vecCam.size() <= _Idx + 1)
    {
        m_vecCam.resize(_Idx + 1);
    }

    m_vecCam[_Idx] = _Cam;
}

void RenderMgr::ActiveEditorMode(bool _bActive)
{
    if (_bActive)
        RENDER_FUNC = &RenderMgr::render_editor;
    else
        RENDER_FUNC = &RenderMgr::render_play;
}

void RenderMgr::DepthMaskingLayerMask(UINT _LayerIdx, bool _bMask)
{
    if (_bMask)
    {
        m_depthMaskingLayerMask |= (1 << _LayerIdx);
    }
    else
    {
        m_depthMaskingLayerMask &= ~(1 << _LayerIdx);
    }
}

Camera* RenderMgr::GetCamera(int _Idx) const
{
    if (m_vecCam.size() <= _Idx)
        return nullptr;

    return m_vecCam[_Idx];
}

void RenderMgr::CopyRTTexToRTCopyTex()
{
    Ptr<Texture> pRTTex = AssetMgr::GetInst()->FindAsset<Texture>(L"RenderTargetTex");
    CONTEXT->CopyResource(m_rTCopyTex->GetTex2D().Get(), pRTTex->GetTex2D().Get());
}

void RenderMgr::CopyToPostProcessTex_LDRI()
{
    Ptr<Texture> pRTTex = AssetMgr::GetInst()->FindAsset<Texture>(L"RenderTargetTex");
    CONTEXT->CopyResource(m_postProcessTex_LDRI->GetTex2D().Get(), pRTTex->GetTex2D().Get());
}

void RenderMgr::CopyToPostProcessTex_HDRI()
{
    CONTEXT->CopyResource(m_postProcessTex_HDRI->GetTex2D().Get(), m_floatRTTex->GetTex2D().Get());
}

void RenderMgr::BlurTexture(Ptr<Texture> _BlurTargetTex, UINT _BlurLevel, bool ApplyThreshold)
{
    if (_BlurLevel <= 0)
        return;

    // clamp to max bloom level
    if (_BlurLevel > m_bloomLevels)
    {
        _BlurLevel = m_bloomLevels;
    }

    // apply threshold only on first sample pass
    static Ptr<Material> pSamplingMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"SamplingMtrl");
    float Threshold = pSamplingMtrl->GetMtrlConst().arrFloat[0];

    // Down Sampling
    for (UINT i = 0; i < _BlurLevel - 1; i++)
    {
        if (i == 0)
        {
            m_samplingObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, _BlurTargetTex);
            if (!ApplyThreshold)
            {
                pSamplingMtrl->SetScalarParam(SCALAR_PARAM::FLOAT_0, 0.f);
            }
        }
        else
        {
            m_samplingObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_bloomTextures_LDRI[i - 1]);
            pSamplingMtrl->SetScalarParam(SCALAR_PARAM::FLOAT_0, 0.f);
        }

        Device::GetInst()->SetViewport((float)m_bloomTextures_LDRI[i]->GetWidth(), (float)m_bloomTextures_LDRI[i]->GetHeight());
        CONTEXT->OMSetRenderTargets(1, m_bloomTextures_LDRI[i]->GetRTV().GetAddressOf(), NULL);
        m_samplingObj->render();
        Texture::Clear(0);
    }

    // UP Sampling + Blur
    for (UINT i = 0; i < _BlurLevel - 1; i++)
    {
        int level = _BlurLevel - 2 - i;

        // Blur X
        m_blurXObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_bloomTextures_LDRI[level]);
        Device::GetInst()->SetViewport((float)m_blurTextures[level]->GetWidth(), (float)m_blurTextures[level]->GetHeight());
        CONTEXT->OMSetRenderTargets(1, m_blurTextures[level]->GetRTV().GetAddressOf(), NULL);
        m_blurXObj->render();
        Texture::Clear(0);

        // Blur Y
        m_blurYObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_blurTextures[level]);
        Device::GetInst()->SetViewport((float)m_bloomTextures_LDRI[level]->GetWidth(), (float)m_bloomTextures_LDRI[level]->GetHeight());
        CONTEXT->OMSetRenderTargets(1, m_bloomTextures_LDRI[level]->GetRTV().GetAddressOf(), NULL);
        m_blurYObj->render();
        Texture::Clear(0);

        // Up Sampling
        m_samplingObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_bloomTextures_LDRI[level]);

        if (i == _BlurLevel - 2)
        {
            Device::GetInst()->SetViewport((float)_BlurTargetTex->GetWidth(), (float)_BlurTargetTex->GetHeight());
            CONTEXT->OMSetRenderTargets(1, _BlurTargetTex->GetRTV().GetAddressOf(), NULL);
        }
        else
        {
            Device::GetInst()->SetViewport((float)m_bloomTextures_LDRI[level - 1]->GetWidth(), (float)m_bloomTextures_LDRI[level - 1]->GetHeight());
            CONTEXT->OMSetRenderTargets(1, m_bloomTextures_LDRI[level - 1]->GetRTV().GetAddressOf(), NULL);
        }

        m_samplingObj->render();
        Texture::Clear(0);
    }

    // restore original threshold
    pSamplingMtrl->SetScalarParam(SCALAR_PARAM::FLOAT_0, Threshold);

    m_arrMRT[(UINT)MRT_TYPE::SWAPCHAIN]->OMSet();
}

void RenderMgr::CreateRTCopyTex(Vec2 Resolution)
{
    m_rTCopyTex = AssetMgr::GetInst()->CreateTexture(L"RTCopyTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R8G8B8A8_UNORM,
                                                      D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT);
}

void RenderMgr::CreatePostProcessTex(Vec2 Resolution)
{
    m_postProcessTex_HDRI =
        AssetMgr::GetInst()->CreateTexture(L"PostProessTex_HDRI", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R16G16B16A16_FLOAT,
                                            D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT);
    m_postProcessTex_LDRI =
        AssetMgr::GetInst()->CreateTexture(L"PostProessTex_LDRI", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R8G8B8A8_UNORM,
                                            D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT);
}

void RenderMgr::CreateBloomTextures(Vec2 Resolution)
{
    // LDRI
    m_bloomRTTex_LDRI = nullptr;
    m_bloomTextures_LDRI.clear();

    m_bloomRTTex_LDRI =
        AssetMgr::GetInst()->CreateTexture(L"LDRI_BloomRenderTexture", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R8G8B8A8_UNORM,
                                            D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT);

    for (UINT i = 0; i < m_bloomLevels - 1; i++)
    {
        int div = int(pow(2, 1 + i));
        m_bloomTextures_LDRI.push_back(AssetMgr::GetInst()->CreateTexture(
            L"LDRI_BloomTexture " + std::to_wstring(i), UINT(Resolution.x / div), UINT(Resolution.y / div), DXGI_FORMAT_R8G8B8A8_UNORM,
            D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT));
        m_blurTextures.push_back(AssetMgr::GetInst()->CreateTexture(L"BlurTexture " + std::to_wstring(i), UINT(Resolution.x / div),
                                                                     UINT(Resolution.y / div), DXGI_FORMAT_R8G8B8A8_UNORM,
                                                                     D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT));
    }

    // HDRI
    m_bloomTextures_HDRI.clear();

    for (UINT i = 0; i < m_bloomLevels - 1; i++)
    {
        int div = int(pow(2, 1 + i));
        m_bloomTextures_HDRI.push_back(AssetMgr::GetInst()->CreateTexture(
            L"HDRI_BloomTexture " + std::to_wstring(i), UINT(Resolution.x / div), UINT(Resolution.y / div), DXGI_FORMAT_R16G16B16A16_FLOAT,
            D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT));
    }
}

void RenderMgr::CreateCameraPreviewTex(Vec2 Resolution)
{
    m_cameraPreviewTex = AssetMgr::GetInst()->CreateTexture(L"CameraPreviewTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R8G8B8A8_UNORM,
                                                             D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT);
}

void RenderMgr::CreateMRT(Vec2 Resolution)
{
    // =============
    // SwapChain MRT
    // =============
    {
        Ptr<Texture> arrRTTex[1] = {AssetMgr::GetInst()->FindAsset<Texture>(L"RenderTargetTex")};
        Vec4 arrClear[1] = {Vec4(0.f, 0.f, 0.f, 1.f)};
        Ptr<Texture> DSTex = AssetMgr::GetInst()->FindAsset<Texture>(L"DepthStencilTex");

        m_arrMRT[(UINT)MRT_TYPE::SWAPCHAIN] = new MRT;
        m_arrMRT[(UINT)MRT_TYPE::SWAPCHAIN]->Create(arrRTTex, arrClear, 1, DSTex);
    }

    // =============
    // LDRI MRT
    // =============
    {
        Ptr<Texture> arrRTTex[2] = {AssetMgr::GetInst()->FindAsset<Texture>(L"RenderTargetTex"), m_motionVectorTex};
        Vec4 arrClear[2] = {Vec4(0.f, 0.f, 0.f, 1.f), Vec4(0.f, 0.f, 0.f, 0.f)};
        Ptr<Texture> DSTex = AssetMgr::GetInst()->FindAsset<Texture>(L"DepthStencilTex");

        m_arrMRT[(UINT)MRT_TYPE::LDRI] = new MRT;
        m_arrMRT[(UINT)MRT_TYPE::LDRI]->Create(arrRTTex, arrClear, 2, DSTex);
    }

    // =============
    // HDRI MRT
    // =============
    {
        Ptr<Texture> arrRTTex[2] = {AssetMgr::GetInst()->FindAsset<Texture>(L"FloatRenderTargetTexture"), m_motionVectorTex};
        Vec4 arrClear[2] = {Vec4(0.f, 0.f, 0.f, 1.f), Vec4(0.f, 0.f, 0.f, 0.f)};
        Ptr<Texture> DSTex = AssetMgr::GetInst()->FindAsset<Texture>(L"DepthStencilTex");

        m_arrMRT[(UINT)MRT_TYPE::HDRI] = new MRT;
        m_arrMRT[(UINT)MRT_TYPE::HDRI]->Create(arrRTTex, arrClear, 2, DSTex);
    }

    // ============
    // Deferred MRT
    // ============
    {
        Ptr<Texture> arrRTTex[8] = {
            AssetMgr::GetInst()->CreateTexture(L"AlbedoTargetTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R8G8B8A8_UNORM,
                                                D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT),
            AssetMgr::GetInst()->CreateTexture(L"PositionTargetTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R32G32B32A32_FLOAT,
                                                D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT),
            AssetMgr::GetInst()->CreateTexture(L"NormalTargetTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R32G32B32A32_FLOAT,
                                                D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT),
            AssetMgr::GetInst()->CreateTexture(L"TangentTargetTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R32G32B32A32_FLOAT,
                                                D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT),
            AssetMgr::GetInst()->CreateTexture(L"BitangentTargetTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R32G32B32A32_FLOAT,
                                                D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT),
            AssetMgr::GetInst()->CreateTexture(L"EmissiveTargetTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R32G32B32A32_FLOAT,
                                                D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT),
            AssetMgr::GetInst()->CreateTexture(L"MRATargetTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R8G8B8A8_UNORM,
                                                D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT),
            m_motionVectorTex};

        Vec4 arrClearColor[8] = {Vec4(0.f, 0.f, 0.f, 1.f), Vec4(0.f, 0.f, 0.f, 1.f), Vec4(0.f, 0.f, 0.f, 1.f), Vec4(0.f, 0.f, 0.f, 1.f),
                                 Vec4(0.f, 0.f, 0.f, 1.f), Vec4(0.f, 0.f, 0.f, 1.f), Vec4(0.f, 0.f, 1.f, 1.f), Vec4(0.f, 0.f, 0.f, 0.f)};

        Ptr<Texture> DSTex = AssetMgr::GetInst()->FindAsset<Texture>(L"DepthStencilTex");

        m_arrMRT[(UINT)MRT_TYPE::DEFERRED] = new MRT;
        m_arrMRT[(UINT)MRT_TYPE::DEFERRED]->Create(arrRTTex, arrClearColor, 8, DSTex);

        Ptr<Material> pPBRDirLightMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredDirLightingMtrl");
        pPBRDirLightMtrl->SetTexParam(TEX_PARAM::TEX_0, arrRTTex[0]);
        pPBRDirLightMtrl->SetTexParam(TEX_PARAM::TEX_1, arrRTTex[1]);
        pPBRDirLightMtrl->SetTexParam(TEX_PARAM::TEX_2, arrRTTex[2]);
        pPBRDirLightMtrl->SetTexParam(TEX_PARAM::TEX_3, arrRTTex[6]);

        Ptr<Material> pPBRPointLightMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredPointLightingMtrl");
        pPBRPointLightMtrl->SetTexParam(TEX_PARAM::TEX_0, arrRTTex[0]);
        pPBRPointLightMtrl->SetTexParam(TEX_PARAM::TEX_1, arrRTTex[1]);
        pPBRPointLightMtrl->SetTexParam(TEX_PARAM::TEX_2, arrRTTex[2]);
        pPBRPointLightMtrl->SetTexParam(TEX_PARAM::TEX_3, arrRTTex[6]);

        Ptr<Material> pPBRSpotLightMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredSpotLightingMtrl");
        pPBRSpotLightMtrl->SetTexParam(TEX_PARAM::TEX_0, arrRTTex[0]);
        pPBRSpotLightMtrl->SetTexParam(TEX_PARAM::TEX_1, arrRTTex[1]);
        pPBRSpotLightMtrl->SetTexParam(TEX_PARAM::TEX_2, arrRTTex[2]);
        pPBRSpotLightMtrl->SetTexParam(TEX_PARAM::TEX_3, arrRTTex[6]);
    }

    // ============
    // Deferred Phong MRT
    // ============
    {
        Ptr<Texture> arrRTTex[8] = {
            AssetMgr::GetInst()->FindAsset<Texture>(L"AlbedoTargetTex"),
            AssetMgr::GetInst()->FindAsset<Texture>(L"PositionTargetTex"),
            AssetMgr::GetInst()->FindAsset<Texture>(L"NormalTargetTex"),
            AssetMgr::GetInst()->FindAsset<Texture>(L"TangentTargetTex"),
            AssetMgr::GetInst()->FindAsset<Texture>(L"BitangentTargetTex"),
            AssetMgr::GetInst()->FindAsset<Texture>(L"EmissiveTargetTex"),
            AssetMgr::GetInst()->CreateTexture(L"DiffuseTargetTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R8G8B8A8_UNORM,
                                                D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT),
            AssetMgr::GetInst()->CreateTexture(L"SpecularTargetTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R8G8B8A8_UNORM,
                                                D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT),
        };

        Vec4 arrClearColor[8] = {Vec4(0.f, 0.f, 0.f, 1.f), Vec4(0.f, 0.f, 0.f, 1.f), Vec4(0.f, 0.f, 0.f, 1.f),
                                 Vec4(0.f, 0.f, 0.f, 1.f), Vec4(0.f, 0.f, 0.f, 1.f), Vec4(0.f, 0.f, 0.f, 1.f)};

        Ptr<Texture> DSTex = AssetMgr::GetInst()->FindAsset<Texture>(L"DepthStencilTex");

        m_arrMRT[(UINT)MRT_TYPE::DEFERRED_PHONG] = new MRT;
        m_arrMRT[(UINT)MRT_TYPE::DEFERRED_PHONG]->Create(arrRTTex, arrClearColor, 8, DSTex);

        Ptr<Material> pDirLightMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"DirLight_deferredMtrl");
        pDirLightMtrl->SetTexParam(TEX_PARAM::TEX_0, arrRTTex[1]);
        pDirLightMtrl->SetTexParam(TEX_PARAM::TEX_1, arrRTTex[2]);
        pDirLightMtrl->SetTexParam(TEX_PARAM::TEX_2, arrRTTex[6]);
        pDirLightMtrl->SetTexParam(TEX_PARAM::TEX_3, arrRTTex[7]);

        Ptr<Material> pPointLightMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"PointLight_deferredMtrl");
        pPointLightMtrl->SetTexParam(TEX_PARAM::TEX_0, arrRTTex[1]);
        pPointLightMtrl->SetTexParam(TEX_PARAM::TEX_1, arrRTTex[2]);
        pPointLightMtrl->SetTexParam(TEX_PARAM::TEX_2, arrRTTex[6]);
        pPointLightMtrl->SetTexParam(TEX_PARAM::TEX_3, arrRTTex[7]);

        Ptr<Material> pSpotLightMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"SpotLight_deferredMtrl");
        pSpotLightMtrl->SetTexParam(TEX_PARAM::TEX_0, arrRTTex[1]);
        pSpotLightMtrl->SetTexParam(TEX_PARAM::TEX_1, arrRTTex[2]);
        pSpotLightMtrl->SetTexParam(TEX_PARAM::TEX_2, arrRTTex[6]);
        pSpotLightMtrl->SetTexParam(TEX_PARAM::TEX_3, arrRTTex[7]);
    }

    // =========
    // Decal MRT
    // =========
    {
        Ptr<Texture> pRTTex[4] = {
            AssetMgr::GetInst()->FindAsset<Texture>(L"AlbedoTargetTex"),
            AssetMgr::GetInst()->FindAsset<Texture>(L"MRATargetTex"),
            AssetMgr::GetInst()->FindAsset<Texture>(L"NormalTargetTex"),
            AssetMgr::GetInst()->FindAsset<Texture>(L"EmissiveTargetTex"),
        };

        Vec4 arrClearColor[4] = {
            Vec4(0.f, 0.f, 0.f, 1.f),
            Vec4(0.f, 0.f, 0.f, 1.f),
            Vec4(0.f, 0.f, 0.f, 1.f),
        };

        m_arrMRT[(UINT)MRT_TYPE::DECAL] = new MRT;
        m_arrMRT[(UINT)MRT_TYPE::DECAL]->Create(pRTTex, arrClearColor, 4, nullptr);

        Ptr<Material> pDecalMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"DecalMtrl");
        pDecalMtrl->SetTexParam(TEX_PARAM::TEX_0, AssetMgr::GetInst()->FindAsset<Texture>(L"PositionTargetTex"));
        pDecalMtrl->SetTexParam(TEX_PARAM::TEX_1, AssetMgr::GetInst()->FindAsset<Texture>(L"TangentTargetTex"));
        pDecalMtrl->SetTexParam(TEX_PARAM::TEX_2, AssetMgr::GetInst()->FindAsset<Texture>(L"BitangentTargetTex"));
    }

    // ============
    // Light MRT
    // ============
    {
        Ptr<Texture> arrRTTex[1] = {AssetMgr::GetInst()->CreateTexture(L"LightRadianceTargetTex", (UINT)Resolution.x, (UINT)Resolution.y,
                                                                         DXGI_FORMAT_R8G8B8A8_UNORM,
                                                                         D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT)};

        Vec4 arrClearColor[1] = {Vec4(0.f, 0.f, 0.f, 1.f)};

        m_arrMRT[(UINT)MRT_TYPE::LIGHT] = new MRT;
        m_arrMRT[(UINT)MRT_TYPE::LIGHT]->Create(arrRTTex, arrClearColor, 1, nullptr);

        // PBR
        Ptr<Material> pPBRDeferredMergeMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredMergeMtrl");
        pPBRDeferredMergeMtrl->SetTexParam(TEX_PARAM::TEX_0, AssetMgr::GetInst()->FindAsset<Texture>(L"AlbedoTargetTex"));
        pPBRDeferredMergeMtrl->SetTexParam(TEX_PARAM::TEX_1, AssetMgr::GetInst()->FindAsset<Texture>(L"PositionTargetTex"));
        pPBRDeferredMergeMtrl->SetTexParam(TEX_PARAM::TEX_2, AssetMgr::GetInst()->FindAsset<Texture>(L"NormalTargetTex"));
        pPBRDeferredMergeMtrl->SetTexParam(TEX_PARAM::TEX_3, AssetMgr::GetInst()->FindAsset<Texture>(L"EmissiveTargetTex"));
        pPBRDeferredMergeMtrl->SetTexParam(TEX_PARAM::TEX_4, AssetMgr::GetInst()->FindAsset<Texture>(L"MRATargetTex"));
        pPBRDeferredMergeMtrl->SetTexParam(TEX_PARAM::TEX_5, arrRTTex[0]);

        // Phong
        Ptr<Material> pMerge_DeferredMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"Merge_DeferredMtrl");
        pMerge_DeferredMtrl->SetTexParam(TEX_PARAM::TEX_0, AssetMgr::GetInst()->FindAsset<Texture>(L"AlbedoTargetTex"));
        pMerge_DeferredMtrl->SetTexParam(TEX_PARAM::TEX_1, arrRTTex[0]);
        pMerge_DeferredMtrl->SetTexParam(TEX_PARAM::TEX_2, AssetMgr::GetInst()->FindAsset<Texture>(L"PositionTargetTex"));
        pMerge_DeferredMtrl->SetTexParam(TEX_PARAM::TEX_3, AssetMgr::GetInst()->FindAsset<Texture>(L"NormalTargetTex"));
        pMerge_DeferredMtrl->SetTexParam(TEX_PARAM::TEX_4, AssetMgr::GetInst()->FindAsset<Texture>(L"DiffuseTargetTex"));
        pMerge_DeferredMtrl->SetTexParam(TEX_PARAM::TEX_5, AssetMgr::GetInst()->FindAsset<Texture>(L"SpecularTargetTex"));
    }

    // =============
    // IDMap MRT
    // =============
    {
        Ptr<Texture> arrRTTex[1] = {m_iDMapTex};
        Vec4 arrClear[1] = {Vec4(0.f, 0.f, 0.f, 1.f)};
        Ptr<Texture> DSTex = m_iDMapDSTex;

        m_arrMRT[(UINT)MRT_TYPE::IDMAP] = new MRT;
        m_arrMRT[(UINT)MRT_TYPE::IDMAP]->Create(arrRTTex, arrClear, 1, DSTex);
    }

    // =============
    // SSAO MRT
    // =============
    {
        Ptr<Texture> arrRTTex[1] = {AssetMgr::GetInst()->CreateTexture(L"SSAOTex", (UINT)Resolution.x, (UINT)Resolution.y,
                                                                         DXGI_FORMAT_R8G8B8A8_UNORM,
                                                                         D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT)};

        Vec4 arrClearColor[1] = {Vec4(1.f, 1.f, 1.f, 1.f)};

        m_arrMRT[(UINT)MRT_TYPE::SSAO] = new MRT;
        m_arrMRT[(UINT)MRT_TYPE::SSAO]->Create(arrRTTex, arrClearColor, 1, nullptr);

        Ptr<Material> pSSAOMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"SSAOMtrl");
        pSSAOMtrl->SetTexParam(TEX_PARAM::TEX_1, AssetMgr::GetInst()->FindAsset<Texture>(L"PositionTargetTex"));
        pSSAOMtrl->SetTexParam(TEX_PARAM::TEX_2, AssetMgr::GetInst()->FindAsset<Texture>(L"NormalTargetTex"));
    }
}

void RenderMgr::CreateIDMapTex(Vec2 Resolution)
{
    m_iDMapTex = AssetMgr::GetInst()->CreateTexture(L"IDMapTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R8G8B8A8_UNORM,
                                                     D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT);

    m_iDMapDSTex = AssetMgr::GetInst()->CreateTexture(L"IDMapDSTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_D24_UNORM_S8_UINT,
                                                       D3D11_BIND_DEPTH_STENCIL, D3D11_USAGE_DEFAULT);
}

void RenderMgr::CreateDepthOnlyTex(Vec2 Resolution)
{
    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc;
    ZeroMemory(&dsvDesc, sizeof(dsvDesc));
    dsvDesc.Format = DXGI_FORMAT_D32_FLOAT;
    dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
    ZeroMemory(&srvDesc, sizeof(srvDesc));
    srvDesc.Format = DXGI_FORMAT_R32_FLOAT;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;

    m_depthOnlyTex =
        AssetMgr::GetInst()->CreateTexture(L"DepthOnlyTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R32_TYPELESS,
                                            D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_DEPTH_STENCIL, D3D11_USAGE_DEFAULT, &dsvDesc, nullptr, &srvDesc);
    m_depthMaskingTex =
        AssetMgr::GetInst()->CreateTexture(L"DepthMaskingTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R32_TYPELESS,
                                            D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_DEPTH_STENCIL, D3D11_USAGE_DEFAULT, &dsvDesc, nullptr, &srvDesc);
}

void RenderMgr::CreateMotionVectorTex(Vec2 Resolution)
{
    m_motionVectorTex = AssetMgr::GetInst()->CreateTexture(L"MotionVectorTex", (UINT)Resolution.x, (UINT)Resolution.y, DXGI_FORMAT_R8G8B8A8_SNORM,
                                                            D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT);
}

void RenderMgr::Resize_Release()
{
    // MRT Texture
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"AlbedoTargetTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"PositionTargetTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"NormalTargetTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"TangentTargetTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"BitangentTargetTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"EmissiveTargetTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"DiffuseTargetTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"SpecularTargetTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"MRATargetTex");

    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"LightRadianceTargetTex");

    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"SSAOTex");

    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"RTCopyTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"IDMapTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"IDMapDSTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"DepthOnlyTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"DepthMaskingTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"MotionVectorTex");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"PostProessTex_LDRI");
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"PostProessTex_HDRI");

    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"LDRI_BloomRenderTexture");
    for (UINT i = 0; i < m_bloomLevels - 1; i++)
    {
        AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"LDRI_BloomTexture " + std::to_wstring(i));
        AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"HDRI_BloomTexture " + std::to_wstring(i));
        AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"BlurTexture " + std::to_wstring(i));
    }
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::TEXTURE, L"CameraPreviewTex");

    Delete_Array(m_arrMRT);
    m_rTCopyTex = nullptr;
    m_depthOnlyTex = nullptr;
    m_depthMaskingTex = nullptr;
    m_motionVectorTex = nullptr;
    m_postProcessTex_LDRI = nullptr;
    m_postProcessTex_HDRI = nullptr;
    m_floatRTTex = nullptr;
    m_cameraPreviewTex = nullptr;
}

void RenderMgr::Resize(Vec2 Resolution)
{
    CreateRTCopyTex(Resolution);
    CreateIDMapTex(Resolution);
    CreateDepthOnlyTex(Resolution);
    CreateMotionVectorTex(Resolution);
    CreatePostProcessTex(Resolution);
    CreateBloomTextures(Resolution);
    CreateCameraPreviewTex(Resolution);
    CreateMRT(Resolution);

    m_floatRTTex = AssetMgr::GetInst()->FindAsset<Texture>(L"FloatRenderTargetTexture");

    for (size_t i = 0; i < m_vecCam.size(); i++)
    {
        if (nullptr == m_vecCam[i])
            continue;

        m_vecCam[i]->Resize(Resolution);
    }

    m_combineObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_rTCopyTex);
    m_combineObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_1, m_bloomRTTex_LDRI);

    m_toneMappingObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_floatRTTex);
    m_toneMappingObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_1, m_postProcessTex_HDRI);

    m_postEffectObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_floatRTTex);

    m_depthMaskingObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_floatRTTex);

    m_dOFObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_rTCopyTex);

    m_motionBlurObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_motionVectorTex);
}

} // namespace forest
