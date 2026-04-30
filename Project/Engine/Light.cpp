#include "pch.h"
#include "Light.h"
#include "Transform.h"

#include "AssetMgr.h"
#include "RenderMgr.h"
#include "LevelMgr.h"

#include "MeshRender.h"
#include "Camera.h"
#include "GameObjectEx.h"


namespace forest
{
Light::Light()
    : Component(COMPONENT_TYPE::LIGHT)
    , m_info{}
    , m_pLightCam(nullptr)
    , m_volumeMesh(nullptr)
    , m_lightMtrl(nullptr)
{
    m_info.vRadiance = Vec4(1.f, 1.f, 1.f, 1.f);

    m_info.fRadius = 0.f;
    m_info.fAngle = 0.f;

    m_info.LightType = (int)LIGHT_TYPE::POINT;

    m_info.fallOffStart = 0.f;
    m_info.fallOffEnd = 10.f;
    m_info.spotPower = 100.f;

    m_info.ShadowIndex = -1;

    CreateDepthMapTex();

    m_pLightCam = new GameObjectEx;
    m_pLightCam->AddComponent(new Transform);
    m_pLightCam->AddComponent(new Camera);

    SetLightType((LIGHT_TYPE)m_info.LightType);
}

Light::Light(const Light& origin)
    : Component(origin)
    , m_info(origin.m_info)
    , m_depthMapTex(nullptr)
    , m_pLightCam(nullptr)
    , m_volumeMesh(origin.m_volumeMesh)
    , m_lightMtrl(origin.m_lightMtrl)
{
    CreateDepthMapTex();
    m_pLightCam = origin.m_pLightCam->Clone();
    SetLightType((LIGHT_TYPE)m_info.LightType);
}

Light::~Light()
{
    if (nullptr != m_pLightCam)
    {
        delete m_pLightCam;
        m_pLightCam = nullptr;
    }
}

void Light::finaltick()
{
    // Register light to GPU constant buffer slot
    RenderMgr::GetInst()->RegisterLight(this);

    m_info.vWorldPos = GetTransform()->GetWorldPos();
    m_info.vWorldDir = GetTransform()->GetWorldDir(DIR_TYPE::FRONT);

    // Sync the light camera transform to the light
    m_pLightCam->GetTransform()->SetLocalPos(m_info.vWorldPos);
    m_pLightCam->GetTransform()->SetLocalRotation(GetTransform()->GetWorldRotation());

    m_pLightCam->finaltick();

    // Cache light matrices for the shader
    m_info.viewMat = m_pLightCam->GetCamera()->GetViewMat();
    m_info.projMat = m_pLightCam->GetCamera()->GetProjMat();
    m_info.invProj = m_info.projMat.Invert();

    if (LIGHT_TYPE::DIRECTIONAL != (LIGHT_TYPE)m_info.LightType)
    {
        GetTransform()->SetLocalScale(Vec3(m_info.fallOffEnd, m_info.fallOffEnd, m_info.fallOffEnd));
    }

    // Debug-render light range
    if (LIGHT_TYPE::POINT == (LIGHT_TYPE)m_info.LightType)
    {
        GamePlayStatic::DrawDebugSphere(m_info.vWorldPos, m_info.fallOffEnd, Vec3(1.f, 1.f, 1.f), true);
    }
    else if (LIGHT_TYPE::SPOT == (LIGHT_TYPE)m_info.LightType)
    {
        GamePlayStatic::DrawDebugCone(GetTransform()->GetWorldMat(), Vec3(1.f, 1.f, 1.f), true);
    }
}

void Light::SetLightType(LIGHT_TYPE _type)
{
    m_info.LightType = (int)_type;

    if (LIGHT_TYPE::DIRECTIONAL == (LIGHT_TYPE)m_info.LightType)
    {
        m_volumeMesh = AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh");
        m_lightMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredDirLightingMtrl");
        // m_lightMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"DirLight_deferredMtrl"); // Phong
    }

    else if (LIGHT_TYPE::POINT == (LIGHT_TYPE)m_info.LightType)
    {
        m_volumeMesh = AssetMgr::GetInst()->FindAsset<Mesh>(L"SphereMesh");
        m_lightMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredPointLightingMtrl");
        // m_lightMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"PointLight_deferredMtrl"); // Phong
    }

    else if (LIGHT_TYPE::SPOT == (LIGHT_TYPE)m_info.LightType)
    {
        m_volumeMesh = AssetMgr::GetInst()->FindAsset<Mesh>(L"ConeMesh");
        m_lightMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRDeferredSpotLightingMtrl");
        // m_lightMtrl = AssetMgr::GetInst()->FindAsset<Material>(L"SpotLight_deferredMtrl"); // Phong
    }

    // Camera setup matching the shader
    if (LIGHT_TYPE::DIRECTIONAL == (LIGHT_TYPE)m_info.LightType)
    {
        m_pLightCam->GetCamera()->SetProjType(PROJ_TYPE::ORTHOGRAPHIC);
    }
    else
    {
        m_pLightCam->GetCamera()->SetProjType(PROJ_TYPE::PERSPECTIVE);
    }

    m_pLightCam->GetCamera()->LayerMaskAll();
    m_pLightCam->GetCamera()->LayerMask(LevelMgr::GetInst()->GetCurrentLevel(), L"UI", false);
    m_pLightCam->GetCamera()->SetFOV(XMConvertToRadians(120.f));
    m_pLightCam->GetCamera()->SetScale(1.f);
    m_pLightCam->GetCamera()->SetNear(1.f);
    m_pLightCam->GetCamera()->SetFar(3000.f);
    m_pLightCam->GetCamera()->Resize(Vec2(m_depthMapTex->GetWidth(), m_depthMapTex->GetHeight()));

    // Mesh render setup
    if (nullptr == GetOwner() || nullptr == GetMeshRender())
        return;

    GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"PointMesh"));

    if (LIGHT_TYPE::DIRECTIONAL == (LIGHT_TYPE)m_info.LightType)
    {
        GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"DirectionalLightMtrl"), 0);
    }
    else if (LIGHT_TYPE::POINT == (LIGHT_TYPE)m_info.LightType)
    {
        GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"PointLightMtrl"), 0);
    }
    else if (LIGHT_TYPE::SPOT == (LIGHT_TYPE)m_info.LightType)
    {
        GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"SpotLightMtrl"), 0);
    }
}

void Light::render_Deferred(int _LightIdx)
{
    if (nullptr == m_volumeMesh || nullptr == m_lightMtrl)
    {
        return;
    }

    GetTransform()->UpdateData();

    m_lightMtrl->SetScalarParam(SCALAR_PARAM::INT_0, _LightIdx);

    if (LIGHT_TYPE::DIRECTIONAL != (LIGHT_TYPE)m_info.LightType)
    {
        Matrix matWorldInv = GetTransform()->GetWorldInvMat();
        m_lightMtrl->SetScalarParam(SCALAR_PARAM::MAT_0, matWorldInv);
    }

    m_lightMtrl->UpdateData();

    m_volumeMesh->render(0);
}

void Light::render_ShadowDepth(UINT _MobilityType)
{
    m_pLightCam->GetCamera()->SortShadowMapObject(_MobilityType);
    m_pLightCam->GetCamera()->render_DepthOnly(m_depthMapTex);
}

void Light::CreateDepthMapTex()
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

    wstring name = L"LightDepthTex";
    name += std::to_wstring(GetID());
    m_depthMapTex =
        AssetMgr::GetInst()->CreateTexture(name, 4096, 4096, DXGI_FORMAT_R32_TYPELESS, D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_DEPTH_STENCIL,
                                            D3D11_USAGE_DEFAULT, &dsvDesc, nullptr, &srvDesc);
}

UINT Light::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fwrite(&m_info, sizeof(tLightInfo), 1, _File);

    MemoryByte += sizeof(tLightInfo);

    return MemoryByte;
}

UINT Light::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fread(&m_info, sizeof(tLightInfo), 1, _File);
    SetLightType((LIGHT_TYPE)m_info.LightType);

    MemoryByte += sizeof(tLightInfo);

    return MemoryByte;
}

} // namespace forest
