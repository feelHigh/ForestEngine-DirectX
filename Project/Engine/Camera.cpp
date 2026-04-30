#include "pch.h"
#include "Camera.h"

#include "AssetMgr.h"
#include "EditorMgr.h"
#include "KeyMgr.h"
#include "InstancingBuffer.h"

#include "Device.h"
#include "Transform.h"

#include "RenderMgr.h"
#include "LevelMgr.h"
#include "Level.h"
#include "Layer.h"
#include "GameObject.h"

#include "MeshRender.h"
#include "SkyBox.h"
#include "Material.h"

#include "RenderComponent.h"
#include "ConstBuffer.h"
#include "MRT.h"
#include "Light.h"
#include "Animator.h"


namespace forest
{
Camera::Camera()
    : Component(COMPONENT_TYPE::CAMERA)
    , m_frustum(this)
    , m_projType(PROJ_TYPE::ORTHOGRAPHIC)
    , m_fOV(XM_PI / 2.f)
    , m_width(0.f)
    , m_scale(1.f)
    , m_aspectRatio(1.f)
    , m_near(1.f)
    , m_far(10000.f)
    , m_layerMask(0)
    , m_iCamPriority(-1)
    , m_bHDRI(false)
    , m_matPrevView()
    , m_matView()
    , m_matViewInv()
    , m_matProj()
    , m_matProjInv()
    , m_mapInstGroup_D{}
    , m_mapInstGroup_F{}
    , m_mapSingleObj{}
    , m_vecSkybox{}
    , m_vecDecal{}
    , m_vecTransparent{}
    , m_vecPostProcess{}
    , m_vecShadow{}
{
    Vec2 vResol = Device::GetInst()->GetRenderResolution();
    m_width = vResol.x;
    m_aspectRatio = vResol.x / vResol.y;
}

Camera::Camera(const Camera& origin)
    : Component(origin)
    , m_frustum(this)
    , m_projType(origin.m_projType)
    , m_fOV(origin.m_fOV)
    , m_width(origin.m_width)
    , m_scale(origin.m_scale)
    , m_aspectRatio(origin.m_aspectRatio)
    , m_near(origin.m_near)
    , m_far(origin.m_far)
    , m_layerMask(origin.m_layerMask)
    , m_iCamPriority(-1)
    , m_bHDRI(origin.m_bHDRI)
    , m_matPrevView()
    , m_matView()
    , m_matViewInv()
    , m_matProj()
    , m_matProjInv()
    , m_mapInstGroup_D{}
    , m_mapInstGroup_F{}
    , m_mapSingleObj{}
    , m_vecSkybox{}
    , m_vecDecal{}
    , m_vecTransparent{}
    , m_vecPostProcess{}
    , m_vecShadow{}
{
}

Camera::~Camera()
{
}

void Camera::begin()
{
    RenderMgr::GetInst()->RegisterCamera(this, m_iCamPriority);
}

void Camera::finaltick()
{
    // =====================
    // View matrix
    // =====================
    // translation that moves the camera to the origin
    Vec3 vCamPos = GetTransform()->GetWorldPos();
    Matrix matTrans = XMMatrixTranslation(-vCamPos.x, -vCamPos.y, -vCamPos.z);

    // rotation that aligns camera right/up/forward with world basis axes
    Vec3 vCamRot = GetTransform()->GetWorldRotation();
    Matrix matRotate = Matrix::CreateRotationX(vCamRot.x) * Matrix::CreateRotationY(vCamRot.y) * Matrix::CreateRotationZ(vCamRot.z);
    matRotate = matRotate.Transpose(); // inverse of an orthogonal matrix is its transpose

    // view = translation * rotation
    m_matPrevView = m_matView;
    m_matView = matTrans * matRotate;
    m_matViewInv = m_matView.Invert();

    // ===============================
    // Projection matrix
    // ===============================
    m_matProj = XMMatrixIdentity();

    if (PROJ_TYPE::ORTHOGRAPHIC == m_projType)
    {
        // clamp minimum scale
        if (m_scale <= 0.f)
            m_scale = 1e-5f;

        // orthographic
        m_matProj = XMMatrixOrthographicLH(m_width * m_scale, (m_width / m_aspectRatio) * m_scale, m_near, m_far);
    }
    else
    {
        // clamp FOV
        float offset = XM_1DIV2PI; // 1/2pi ~= 1 degree minimum
        if (m_fOV < XM_1DIV2PI)
            m_fOV = offset;
        else if (m_fOV > XM_PI - offset)
            m_fOV = XM_PI - offset;

        // perspective
        m_matProj = XMMatrixPerspectiveFovLH(m_fOV, m_aspectRatio, m_near, m_far);
    }

    m_matProjInv = m_matProj.Invert();

    m_frustum.finaltick();
}

void Camera::LayerMask(UINT _LayerIdx, bool _bMask)
{
    if (_bMask)
    {
        m_layerMask |= (1 << _LayerIdx);
    }
    else
    {
        m_layerMask &= ~(1 << _LayerIdx);
    }
}

void Camera::LayerMask(Level* _CurLevel, const wstring& _strLayerName, bool _bMask)
{
    Layer* pLayer = _CurLevel->GetLayer(_strLayerName);

    if (nullptr == pLayer)
        return;

    int idx = pLayer->GetLayerIdx();
    LayerMask(idx, _bMask);
}

void Camera::SortObject()
{
    // clear last frame's classification
    render_Clear();

    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();

    for (UINT i = 0; i < LAYER_MAX; ++i)
    {
        // skip layers not enabled by this camera's mask
        if (false == (m_layerMask & (1 << i)))
            continue;

        Layer* pLayer = pCurLevel->GetLayer(i);
        const vector<GameObject*>& vecObjects = pLayer->GetLayerObjects();
        for (size_t j = 0; j < vecObjects.size(); ++j)
        {
            if (!vecObjects[j]->IsActive())
                continue;

            RenderComponent* pRenderCom = vecObjects[j]->GetRenderComponent();

            // skip non-renderable objects
            if (nullptr == pRenderCom || nullptr == pRenderCom->GetMesh())
                continue;

            // Enable Check
            if (!pRenderCom->IsEnabled())
            {
                continue;
            }

            // FrustumCheck
            if (pRenderCom->IsFrustumCheck())
            {
                if (!m_frustum.FrustumCheckBySphere(vecObjects[j]->GetTransform()->GetWorldPos(),
                                                    vecObjects[j]->GetTransform()->GetWorldRatio() *
                                                        vecObjects[j]->GetRenderComponent()->GetBoundingRadius()))
                    continue;
            }

            // iterate over each material slot
            UINT iMtrlCount = pRenderCom->GetMtrlCount();
            for (UINT iMtrl = 0; iMtrl < iMtrlCount; ++iMtrl)
            {
                // skip slots with missing material or shader
                if (nullptr == pRenderCom->GetMaterial(iMtrl) || nullptr == pRenderCom->GetMaterial(iMtrl)->GetShader())
                {
                    continue;
                }

                // classify by shader domain
                Ptr<GraphicsShader> pShader = pRenderCom->GetMaterial(iMtrl)->GetShader();
                SHADER_DOMAIN eDomain = pShader->GetDomain();

                switch (eDomain)
                {
                case SHADER_DOMAIN::DOMAIN_SKYBOX:
                    m_vecSkybox.push_back(vecObjects[j]);
                    break;
                case SHADER_DOMAIN::DOMAIN_DEFERRED:
                case SHADER_DOMAIN::DOMAIN_OPAQUE:
                case SHADER_DOMAIN::DOMAIN_MASKED: {
                    // pick instancing bucket based on shader domain
                    map<ULONG64, vector<tInstObj>>* pMap = NULL;

                    if (eDomain == SHADER_DOMAIN::DOMAIN_DEFERRED)
                    {
                        pMap = &m_mapInstGroup_D;
                    }
                    else if (eDomain == SHADER_DOMAIN::DOMAIN_OPAQUE || eDomain == SHADER_DOMAIN::DOMAIN_MASKED)
                    {
                        pMap = &m_mapInstGroup_F;
                    }
                    else
                    {
                        assert(nullptr);
                        continue;
                    }

                    uInstID uID = {};
                    uID.llID = pRenderCom->GetInstID(iMtrl);

                    // ID == 0 means mesh or material is missing
                    if (0 == uID.llID)
                        continue;

                    map<ULONG64, vector<tInstObj>>::iterator iter = pMap->find(uID.llID);
                    if (iter == pMap->end())
                    {
                        pMap->insert(make_pair(uID.llID, vector<tInstObj>{tInstObj{vecObjects[j], iMtrl}}));
                    }
                    else
                    {
                        iter->second.push_back(tInstObj{vecObjects[j], iMtrl});
                    }
                }
                break;
                case SHADER_DOMAIN::DOMAIN_DECAL:
                    m_vecDecal.push_back(vecObjects[j]);
                    break;
                case SHADER_DOMAIN::DOMAIN_TRANSPARENT:
                case SHADER_DOMAIN::DOMAIN_TRANSPARENT_BACKGROUND:
                    m_vecTransparent.push_back(tInstObj{vecObjects[j], iMtrl});
                    break;
                case SHADER_DOMAIN::DOMAIN_POSTPROCESS:
                    m_vecPostProcess.push_back(vecObjects[j]);
                    break;
                }
            }
        }
    }
}

void Camera::SortShadowMapObject(UINT _MobilityType)
{
    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();

    for (int i = 0; i < LAYER_MAX; ++i)
    {
        // skip layers not enabled by this camera's mask
        if (false == (m_layerMask & (1 << i)))
            continue;

        Layer* pLayer = pCurLevel->GetLayer(i);
        const vector<GameObject*>& vecObjects = pLayer->GetLayerObjects();
        for (size_t j = 0; j < vecObjects.size(); ++j)
        {
            if (!vecObjects[j]->IsActive())
                continue;

            RenderComponent* pRenderCom = vecObjects[j]->GetRenderComponent();

            // skip non-renderable objects
            if (nullptr == pRenderCom || nullptr == pRenderCom->GetMesh())
                continue;

            // Enable, CastShadow Check
            if (!pRenderCom->IsEnabled() || !vecObjects[j]->GetRenderComponent()->IsCastShadow())
            {
                continue;
            }

            // _MobilityType == 0: include unconditionally
            // otherwise: only objects whose mobility matches the mask
            if (0 == _MobilityType || (UINT)vecObjects[j]->GetTransform()->GetMobilityType() & _MobilityType)
            {
                m_vecShadow.push_back(vecObjects[j]);
            }
        }
    }
}

void Camera::render_Deferred()
{
    // publish view/proj matrices to the global transform CB
    g_Transform.matPrevView = m_matPrevView;
    g_Transform.matView = m_matView;
    g_Transform.matViewInv = m_matViewInv;
    g_Transform.matProj = m_matProj;
    g_Transform.matProjInv = m_matProjInv;

    // SkyBox Bind
    for (size_t i = 0; i < m_vecSkybox.size(); ++i)
    {
        m_vecSkybox[i]->GetSkyBox()->UpdateData();
    }

    // Deferred Render Pass
    RenderMgr::GetInst()->GetMRT(MRT_TYPE::DEFERRED)->OMSet();
    render_Inst(m_mapInstGroup_D);

    // Decal Pass
    render_Decal();

    // SSAO Pass
    render_SSAO();

    // Light Pass
    render_Light();

    // bind render target
    if (m_bHDRI)
    {
        RenderMgr::GetInst()->GetMRT(MRT_TYPE::HDRI)->OMSet();
    }
    else
    {
        RenderMgr::GetInst()->GetMRT(MRT_TYPE::LDRI)->OMSet();
    }

    // Merge Pass
    render_Merge();
}

void Camera::render_Forward()
{
    // publish view/proj matrices to the global transform CB
    g_Transform.matPrevView = m_matPrevView;
    g_Transform.matView = m_matView;
    g_Transform.matViewInv = m_matViewInv;
    g_Transform.matProj = m_matProj;
    g_Transform.matProjInv = m_matProjInv;

    // bind render target
    if (m_bHDRI)
    {
        RenderMgr::GetInst()->GetMRT(MRT_TYPE::HDRI)->OMSet();
    }
    else
    {
        RenderMgr::GetInst()->GetMRT(MRT_TYPE::LDRI)->OMSet();
    }

    // SkyBox Bind
    for (size_t i = 0; i < m_vecSkybox.size(); ++i)
    {
        m_vecSkybox[i]->GetSkyBox()->UpdateData();
    }

#ifndef DISTRIBUTE
    // OutLine Pass
    render_OutLine();
#endif // DISTRIBUTE

    // Main Render Pass
    render(m_vecSkybox);
    render_Inst(m_mapInstGroup_F);

    // Transparent
    render_Transparent();

#ifndef DISTRIBUTE
    // IDMap Pass
    if (0 == g_Global.g_MousePickingMode)
    {
        RenderMgr::GetInst()->GetMRT(MRT_TYPE::IDMAP)->OMSet();
        render_IDMap();
    }
#endif // DISTRIBUTE

    // SkyBox Clear
    for (size_t i = 0; i < m_vecSkybox.size(); ++i)
    {
        m_vecSkybox[i]->GetSkyBox()->ClearData();
    }

    // Clear
    render_Clear();
}

void Camera::render_Inst(const map<ULONG64, vector<tInstObj>>& _Group)
{
    m_mapSingleObj.clear();

    // Deferred object render
    tInstancingData tInstData = {};

    for (auto& pair : _Group)
    {
        if (pair.second.empty())
            continue;

        // fall back to single-render when:
        // - below instancing count threshold
        // - 2D sprite animation object
        // - render component is not a MeshRender
        // - shader has no instancing VS
        constexpr UINT InstanceCount = 5;
        if (pair.second.size() <= InstanceCount || pair.second[0].pObj->GetAnimator2D() ||
            pair.second[0].pObj->GetRenderComponent() != pair.second[0].pObj->GetMeshRender() ||
            nullptr == pair.second[0].pObj->GetRenderComponent()->GetMaterial(pair.second[0].iMtrlIdx)->GetShader()->GetVSInst())
        {
            // route these objects to single-render path
            for (UINT i = 0; i < pair.second.size(); ++i)
            {
                map<INT_PTR, vector<tInstObj>>::iterator iter = m_mapSingleObj.find((INT_PTR)pair.second[i].pObj);

                if (iter != m_mapSingleObj.end())
                {
                    iter->second.push_back(pair.second[i]);
                }
                else
                {
                    m_mapSingleObj.insert(make_pair((INT_PTR)pair.second[i].pObj, vector<tInstObj>{pair.second[i]}));
                }
            }
            continue;
        }

        GameObject* pObj = pair.second[0].pObj;
        Ptr<Mesh> pMesh = pObj->GetRenderComponent()->GetMesh();
        Ptr<Material> pMtrl = pObj->GetRenderComponent()->GetMaterial(pair.second[0].iMtrlIdx);

        InstancingBuffer::GetInst()->Clear();

        int iRowIdx = 0;
        bool bHasAnim3D = false;
        for (UINT i = 0; i < pair.second.size(); ++i)
        {
            tInstData.matWorld = pair.second[i].pObj->GetTransform()->GetWorldMat();
            tInstData.matWorldInvTranspose = tInstData.matWorld;
            tInstData.matWorldInvTranspose.Translation(Vec3(0.0f));
            tInstData.matWorldInvTranspose = tInstData.matWorldInvTranspose.Transpose().Invert();
            tInstData.matViewProj = m_matView * m_matProj;
            tInstData.matPrevTransform = pair.second[i].pObj->GetTransform()->GetPrevWorldMat() * m_matPrevView * m_matProj;

            if (pair.second[i].pObj->GetAnimator() && pair.second[i].pObj->GetAnimator()->IsValid())
            {
                pair.second[i].pObj->GetAnimator()->UpdateData();
                tInstData.iRowIdx = iRowIdx++;
                InstancingBuffer::GetInst()->AddInstancingBoneMat(pair.second[i].pObj->GetAnimator()->GetFinalBoneMatBuffer(),
                                                                   pair.second[i].pObj->GetAnimator()->GetPrevFinalBoneMatBuffer());
                bHasAnim3D = true;
            }
            else
            {
                tInstData.iRowIdx = -1;
            }

            if (pair.second[i].pObj->GetMeshRender() && pair.second[i].pObj->GetMeshRender()->IsUseMotionBlur())
            {
                tInstData.iMotionBlur = true;
            }
            else
            {
                tInstData.iMotionBlur = false;
            }

            InstancingBuffer::GetInst()->AddInstancingData(tInstData);
        }

        // upload instance data (SysMem -> GPU Mem)
        InstancingBuffer::GetInst()->SetData();

        if (bHasAnim3D)
        {
            pMtrl->SetAnim3D(true); // flag material as animated mesh
            pMtrl->SetBoneCount(pMesh->GetBoneCount());
        }

#ifdef DISTRIBUTE
        pMtrl->UpdateData_Inst();
        pMesh->render_instancing(pair.second[0].iMtrlIdx);
#else
        if (g_Global.g_DrawAsWireFrame)
        {
            RS_TYPE originRSType = pMtrl->GetShader()->GetRSType();
            pMtrl->GetShader()->SetRSType(RS_TYPE::WIRE_FRAME);
            pMtrl->UpdateData_Inst();
            pMesh->render_instancing(pair.second[0].iMtrlIdx);
            pMtrl->GetShader()->SetRSType(originRSType);
        }
        else
        {
            pMtrl->UpdateData_Inst();
            pMesh->render_instancing(pair.second[0].iMtrlIdx);
        }
#endif // DISTRIBUTE

        // cleanup
        if (bHasAnim3D)
        {
            pMtrl->SetAnim3D(false); // clear animated-mesh flag
            pMtrl->SetBoneCount(0);
        }
    }

    // single-object render
    for (auto& pair : m_mapSingleObj)
    {
        if (pair.second.empty())
            continue;

        for (auto& instObj : pair.second)
        {
#ifdef DISTRIBUTE
            instObj.pObj->GetRenderComponent()->render(instObj.iMtrlIdx);
#else
            if (g_Global.g_DrawAsWireFrame)
            {
                Ptr<GraphicsShader> pSingleObjShader = instObj.pObj->GetRenderComponent()->GetMaterial(instObj.iMtrlIdx)->GetShader();
                RS_TYPE originRSType = pSingleObjShader->GetRSType();
                pSingleObjShader->SetRSType(RS_TYPE::WIRE_FRAME);
                instObj.pObj->GetRenderComponent()->render(instObj.iMtrlIdx);
                pSingleObjShader->SetRSType(originRSType);
            }
            else
            {
                instObj.pObj->GetRenderComponent()->render(instObj.iMtrlIdx);
            }
#endif
        }
    }
}

void Camera::render_Decal()
{
    MRT* pDeferredPBRMRT = RenderMgr::GetInst()->GetMRT(MRT_TYPE::DEFERRED);

    static Ptr<Material> pDecalMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"DecalMtrl");

    RenderMgr::GetInst()->GetMRT(MRT_TYPE::DECAL)->OMSet();

    for (size_t i = 0; i < m_vecDecal.size(); ++i)
    {
        m_vecDecal[i]->render();
    }
}

void Camera::render_SSAO()
{
    MRT* pSSAOMRT = RenderMgr::GetInst()->GetMRT(MRT_TYPE::SSAO);
    Ptr<Texture> pSSAOTex = pSSAOMRT->GetRenderTargetTex(0);

    if (!g_Global.g_EnableSSAO)
    {
        pSSAOTex->UpdateData(30);
        return;
    }

    Texture::Clear(30);

    pSSAOMRT->OMSet();

    // SSAO
    static Ptr<Mesh> pMesh = AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh");
    static Ptr<Material> pMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"SSAOMtrl");
    pMtrl->UpdateData();
    pMesh->render(0);

    // Blur
    RenderMgr::GetInst()->BlurTexture(pSSAOTex, 3);

    // Bind
    CONTEXT->OMSetRenderTargets(0, NULL, NULL);
    pSSAOTex->UpdateData(30);
}

void Camera::render_Light()
{
    RenderMgr::GetInst()->GetMRT(MRT_TYPE::LIGHT)->OMSet();

    const vector<Light*>& vecLight = RenderMgr::GetInst()->GetvecLight();
    for (UINT Idx = 0; Idx < vecLight.size(); ++Idx)
    {
        vecLight[Idx]->render_Deferred(Idx);
    }
}

void Camera::render_Merge()
{
    static Ptr<Mesh> pMesh = AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh");
    static Ptr<Material> pMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredMergeMtrl");
    // static Ptr<Material> pMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"Merge_DeferredMtrl"); // Phong

    pMtrl->UpdateData();
    pMesh->render(0);
}

bool AlphaSortingComp(const tInstObj& _ObjA, const tInstObj& _ObjB)
{
    Vec4 ObjAViewPos = Vec4(0.f, 0.f, 0.f, 1.f);
    Vec4 ObjBViewPos = Vec4(0.f, 0.f, 0.f, 1.f);

    ObjAViewPos = Vec4::Transform(ObjAViewPos, _ObjA.pObj->GetTransform()->GetWorldMat() * g_Transform.matView);
    ObjBViewPos = Vec4::Transform(ObjBViewPos, _ObjB.pObj->GetTransform()->GetWorldMat() * g_Transform.matView);

    SHADER_DOMAIN ObjAShaderDomain = _ObjA.pObj->GetRenderComponent()->GetMaterial(_ObjA.iMtrlIdx)->GetShader()->GetDomain();
    SHADER_DOMAIN ObjBShaderDomain = _ObjB.pObj->GetRenderComponent()->GetMaterial(_ObjB.iMtrlIdx)->GetShader()->GetDomain();
    // when both are Transparent Background, fall through to depth sort
    if (!(ObjAShaderDomain == SHADER_DOMAIN::DOMAIN_TRANSPARENT_BACKGROUND && ObjBShaderDomain == SHADER_DOMAIN::DOMAIN_TRANSPARENT_BACKGROUND))
    {
        // exactly one is Transparent Background: it draws first
        if (ObjAShaderDomain == SHADER_DOMAIN::DOMAIN_TRANSPARENT_BACKGROUND)
        {
            return true;
        }
        else if (ObjBShaderDomain == SHADER_DOMAIN::DOMAIN_TRANSPARENT_BACKGROUND)
        {
            return false;
        }
    }

    // back-to-front
    return ObjAViewPos.z > ObjBViewPos.z;
}

void Camera::render_Transparent()
{
    // Alpha Sorting
    sort(m_vecTransparent.begin(), m_vecTransparent.end(), AlphaSortingComp);

    // Render
    for (tInstObj& instObj : m_vecTransparent)
    {
#ifdef DISTRIBUTE
        instObj.pObj->GetRenderComponent()->render(instObj.iMtrlIdx);
#else
        if (g_Global.g_DrawAsWireFrame)
        {
            Ptr<GraphicsShader> pSingleObjShader = instObj.pObj->GetRenderComponent()->GetMaterial(instObj.iMtrlIdx)->GetShader();
            RS_TYPE originRSType = pSingleObjShader->GetRSType();
            pSingleObjShader->SetRSType(RS_TYPE::WIRE_FRAME);
            instObj.pObj->GetRenderComponent()->render(instObj.iMtrlIdx);
            pSingleObjShader->SetRSType(originRSType);
        }
        else
        {
            instObj.pObj->GetRenderComponent()->render(instObj.iMtrlIdx);
        }
#endif
    }
}

void Camera::render_DepthOnly(Ptr<Texture> _DepthMapTex)
{
    g_Transform.matView = m_matView;
    g_Transform.matViewInv = m_matViewInv;
    g_Transform.matProj = m_matProj;
    g_Transform.matProjInv = m_matProjInv;

    CONTEXT->ClearDepthStencilView(_DepthMapTex->GetDSV().Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
    CONTEXT->OMSetRenderTargets(0, NULL, _DepthMapTex->GetDSV().Get());
    Device::GetInst()->SetViewport((float)_DepthMapTex->GetWidth(), (float)_DepthMapTex->GetHeight());

    render_DepthOnly(m_vecShadow);

    m_vecShadow.clear();

    CONTEXT->OMSetRenderTargets(0, NULL, NULL);
}

void Camera::render_Clear()
{
    m_mapInstGroup_D.clear();
    m_mapInstGroup_F.clear();
    m_mapSingleObj.clear();

    m_vecSkybox.clear();
    m_vecDecal.clear();
    m_vecTransparent.clear();
}

void Camera::render(vector<GameObject*>& _vecObj)
{
    for (size_t i = 0; i < _vecObj.size(); ++i)
    {
#ifdef DISTRIBUTE
        _vecObj[i]->render();
#else
        // Render Pass
        if (g_Global.g_DrawAsWireFrame)
        {
            RS_TYPE originRSType = _vecObj[i]->GetRenderComponent()->GetMaterial(0)->GetShader()->GetRSType();
            _vecObj[i]->GetRenderComponent()->GetMaterial(0)->GetShader()->SetRSType(RS_TYPE::WIRE_FRAME);
            _vecObj[i]->render();
            _vecObj[i]->GetRenderComponent()->GetMaterial(0)->GetShader()->SetRSType(originRSType);
        }
        else
        {
            _vecObj[i]->render();
        }
#endif // DISTRIBUTE
    }
}

void Camera::render_OutLine()
{
    GameObject* pSelectedObj = EditorMgr::GetInst()->GetSelectedObject();
    if (nullptr == pSelectedObj || !pSelectedObj->IsActive())
        return;

    RenderComponent* pRenderCom = pSelectedObj->GetRenderComponent();

    // skip non-renderable objects
    if (nullptr == pRenderCom || nullptr == pRenderCom->GetMesh() || g_Global.g_DrawAsWireFrame)
        return;

    // OutLine Pass
    static Ptr<Material> OutLineMtrl2D = AssetMgr::GetInst()->FindAsset<Material>(L"2D_OutLineMtrl");
    static Ptr<Material> OutLineMtrl3D = AssetMgr::GetInst()->FindAsset<Material>(L"3D_OutLineMtrl");
    if (g_Global.g_RenderOutline)
    {
        pSelectedObj->render(PROJ_TYPE::ORTHOGRAPHIC == m_projType ? OutLineMtrl2D : OutLineMtrl3D);
    }

    // NormalLine Pass
    static Ptr<Material> NormalLineMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"NormalLineMtrl");
    if (NormalLineMtrl->GetMtrlConst().arrInt[0])
    {
        pSelectedObj->render(NormalLineMtrl);
    }
}

void Camera::render_DepthOnly(vector<GameObject*>& _vecObj)
{
    static Ptr<Material> DepthOnlyMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"DepthOnlyMtrl");
    for (size_t i = 0; i < _vecObj.size(); i++)
    {
        _vecObj[i]->render(DepthOnlyMtrl);
    }
}

void Camera::render_IDMap()
{
    static Ptr<Material> IDMapMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"IDMapMtrl");
    static vector<GameObject*> vecIDMapObj = {};
    vecIDMapObj.clear();

    for (const auto& pair : m_mapInstGroup_D)
    {
        for (UINT i = 0; i < pair.second.size(); ++i)
        {
            vecIDMapObj.push_back(pair.second[i].pObj);
        }
    }

    for (const auto& pair : m_mapInstGroup_F)
    {
        for (UINT i = 0; i < pair.second.size(); ++i)
        {
            vecIDMapObj.push_back(pair.second[i].pObj);
        }
    }

    // Transparent
    for (tInstObj& instObj : m_vecTransparent)
    {
        vecIDMapObj.push_back(instObj.pObj);
    }

    // Render
    for (const auto& iter : vecIDMapObj)
    {
        if (iter->GetCamera() || iter->GetSkyBox())
            continue;

        // hash from object name + ID
        hash<wstring> hasher;
        int HashID = (int)hasher(iter->GetName()) + iter->GetID();

        IDMapMtrl->SetScalarParam(VEC4_0, HashIDToColor(HashID));
        iter->render(IDMapMtrl);
    }
}

void Camera::render_Postprocess()
{
    // post-process
    if (m_bHDRI)
    {
        RenderMgr::GetInst()->render_postprocess_HDRI();
    }
    else
    {
        RenderMgr::GetInst()->render_postprocess_LDRI();
    }

    RenderMgr::GetInst()->GetMRT(MRT_TYPE::SWAPCHAIN)->OMSet();

    for (int i = 0; i < m_vecPostProcess.size(); ++i)
    {
        // copy current LDRI render to the post-process source texture
        RenderMgr::GetInst()->CopyToPostProcessTex_LDRI();

        // bind that texture to t15
        RenderMgr::GetInst()->GetPostProcessTex_LDRI()->UpdateData(15);

        m_vecPostProcess[i]->render();
    }

    Texture::Clear(15);

    m_vecPostProcess.clear();
}

void Camera::Resize(Vec2 Resolution)
{
    if (Resolution.x <= 0.f || Resolution.y <= 0.f) // skip on window minimize
        return;

    m_width = Resolution.x;
    m_aspectRatio = Resolution.x / Resolution.y;
}

tRay Camera::GetRay()
{
    Vec2 vMousePos = KeyMgr::GetInst()->GetMousePos();

    float NdcMouseX = 0.0f;
    float NdcMouseY = 0.0f;

    // Mouse Pos → NDC
    if (EditorMgr::GetInst()->IsEnabled())
    {
        vMousePos = EditorMgr::GetInst()->GetViewportMousePos();
        Vec2 ViewportSize = EditorMgr::GetInst()->GetViewportSize();

        NdcMouseX = vMousePos.x * 2.0f / ViewportSize.x - 1.0f;
        NdcMouseY = -vMousePos.y * 2.0f / ViewportSize.y + 1.0f;
    }
    else
    {
        Vec2 WindowSize = Device::GetInst()->GetRenderResolution();
        NdcMouseX = vMousePos.x * 2.0f / WindowSize.x - 1.0f;
        NdcMouseY = -vMousePos.y * 2.0f / WindowSize.y + 1.0f;
    }

    // NDC → World
    Vector3 cursorNdcNear = Vector3(NdcMouseX, NdcMouseY, 0);
    Vector3 cursorNdcFar = Vector3(NdcMouseX, NdcMouseY, 1);
    Matrix inverseProjView = m_matProjInv * m_matViewInv;
    Vector3 NearWorld = Vector3::Transform(cursorNdcNear, inverseProjView);
    Vector3 FarWorld = Vector3::Transform(cursorNdcFar, inverseProjView);

    // ray in world space
    tRay ray = {};
    ray.vStart = GetTransform()->GetWorldPos();
    ray.vDir = (NearWorld - FarWorld).Normalize();

    return ray;
}

UINT Camera::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fwrite(&m_projType, sizeof(PROJ_TYPE), 1, _File);
    fwrite(&m_fOV, sizeof(float), 1, _File);
    fwrite(&m_width, sizeof(float), 1, _File);
    fwrite(&m_scale, sizeof(float), 1, _File);
    fwrite(&m_aspectRatio, sizeof(float), 1, _File);
    fwrite(&m_near, sizeof(float), 1, _File);
    fwrite(&m_far, sizeof(float), 1, _File);
    fwrite(&m_layerMask, sizeof(UINT), 1, _File);
    fwrite(&m_iCamPriority, sizeof(int), 1, _File);
    fwrite(&m_bHDRI, sizeof(bool), 1, _File);

    MemoryByte += sizeof(PROJ_TYPE);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(UINT);
    MemoryByte += sizeof(int);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

UINT Camera::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fread(&m_projType, sizeof(PROJ_TYPE), 1, _File);
    fread(&m_fOV, sizeof(float), 1, _File);
    fread(&m_width, sizeof(float), 1, _File);
    fread(&m_scale, sizeof(float), 1, _File);
    fread(&m_aspectRatio, sizeof(float), 1, _File);
    fread(&m_near, sizeof(float), 1, _File);
    fread(&m_far, sizeof(float), 1, _File);
    fread(&m_layerMask, sizeof(UINT), 1, _File);
    fread(&m_iCamPriority, sizeof(int), 1, _File);
    fread(&m_bHDRI, sizeof(bool), 1, _File);

    MemoryByte += sizeof(PROJ_TYPE);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(UINT);
    MemoryByte += sizeof(int);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

} // namespace forest
