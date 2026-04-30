#include "pch.h"
#include "LandScape.h"

#include "KeyMgr.h"
#include "Transform.h"
#include "RenderMgr.h"

#include "Camera.h"


namespace forest
{
LandScape::LandScape()
    : RenderComponent(COMPONENT_TYPE::LANDSCAPE)
    , m_faceX(64)
    , m_faceZ(64)
    , m_cSHeightMap(nullptr)
    , m_heightMapTex(nullptr)
    , m_cSRaycast(nullptr)
    , m_crossBuffer(nullptr)
    , m_cSWeightMap(nullptr)
    , m_weightMapBuffer(nullptr)
    , m_weightWidth(0)
    , m_weightHeight(0)
    , m_weightIdx(0)
    , m_tileArrTex(nullptr)
    , m_mode(LANDSCAPE_MODE::NONE)
    , m_brushTex(nullptr)
    , m_brushStrength(1.f)
    , m_brushScale(Vec2(0.3f, 0.3f))

{
    Init();
    SetFrustumCheck(false);
}

LandScape::~LandScape()
{
    if (nullptr != m_crossBuffer)
    {
        delete m_crossBuffer;
        m_crossBuffer = nullptr;
    }

    if (nullptr != m_weightMapBuffer)
    {
        delete m_weightMapBuffer;
        m_weightMapBuffer = nullptr;
    }
}

void LandScape::finaltick()
{
    if (LANDSCAPE_MODE::NONE == m_mode)
    {
        return;
    }

    if (KEY_PRESSED(KEY::LBTN))
    {
        Raycasting();

        if (LANDSCAPE_MODE::HEIGHT_MAP == m_mode)
        {
            // Adjust height based on intersection point
            m_cSHeightMap->SetInputBuffer(m_crossBuffer); // Picking info for HeightMapShader

            m_cSHeightMap->SetBrushTex(m_brushTex);
            m_cSHeightMap->SetBrushIndex(0);

            // Shift inverts brush direction
            if (KEY_TAP(KEY::LSHIFT) || KEY_PRESSED(KEY::LSHIFT))
                m_cSHeightMap->SetBrushStrength(m_brushStrength * -1.f);
            else
                m_cSHeightMap->SetBrushStrength(m_brushStrength);

            m_cSHeightMap->SetBrushScale(m_brushScale);
            m_cSHeightMap->SetHeightMap(m_heightMapTex);
            m_cSHeightMap->Execute();
        }
        else if (LANDSCAPE_MODE::SPLAT == m_mode)
        {
            // Adjust weights based on picking position
            m_cSWeightMap->SetInputBuffer(m_crossBuffer); // Raycast hit position
            m_cSWeightMap->SetBrushArrTex(m_brushTex);
            m_cSWeightMap->SetBrushIndex(0);
            m_cSWeightMap->SetBrushScale(m_brushScale);
            m_cSWeightMap->SetWeightMap(m_weightMapBuffer, m_weightWidth, m_weightHeight); // Weight map with row/col counts
            m_cSWeightMap->SetWeightIdx(m_weightIdx);
            m_cSWeightMap->Execute();
        }
    }
}

void LandScape::render()
{
    UpdateData();

    GetMesh()->render(0);

    // Clear weight buffer (also used by compute shader)
    m_weightMapBuffer->Clear(17);
}

void LandScape::render(Ptr<Material> _mtrl)
{
    GetTransform()->UpdateData();
    _mtrl->UpdateData();

    GetMesh()->render(0);
}

void LandScape::render(UINT _Subset)
{
    render();
}

UINT LandScape::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fwrite(&m_brushStrength, 1, sizeof(float), _File);
    fwrite(&m_brushScale, 1, sizeof(Vec2), _File);

    MemoryByte += sizeof(float);
    MemoryByte += sizeof(Vec2);

    return MemoryByte;
}

UINT LandScape::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fread(&m_brushStrength, 1, sizeof(float), _File);
    fread(&m_brushScale, 1, sizeof(Vec2), _File);

    MemoryByte += sizeof(float);
    MemoryByte += sizeof(Vec2);

    return MemoryByte;
}

void LandScape::UpdateData()
{
    GetTransform()->UpdateData();

    GetMaterial(0)->SetScalarParam(SCALAR_PARAM::INT_0, m_faceX);
    GetMaterial(0)->SetScalarParam(SCALAR_PARAM::INT_1, m_faceZ);
    GetMaterial(0)->SetTexParam(TEX_PARAM::TEX_3, m_heightMapTex);

    // Bind weight buffer
    m_weightMapBuffer->UpdateData(17);

    // Send weight map resolution
    Vec2 vWeightMapResolution = Vec2((float)m_weightWidth, (float)m_weightHeight);
    GetMaterial(0)->SetScalarParam(SCALAR_PARAM::VEC2_0, vWeightMapResolution);

    // Send tile texture array
    if (nullptr != m_tileArrTex)
    {
        GetMaterial(0)->SetTexParam(TEX_PARAM::TEXARR_0, m_tileArrTex);

        // Tile count: divide by 2 because color and normal are combined
        float m_fTileCount = float(m_tileArrTex->GetArraySize() / 2);
        GetMaterial(0)->SetScalarParam(SCALAR_PARAM::FLOAT_0, m_fTileCount);
    }

    GetMaterial(0)->UpdateData();
}

void LandScape::Raycasting()
{
    Camera* pMainCam = RenderMgr::GetInst()->GetMainCamera();
    if (nullptr == pMainCam)
        return;

    // Transform world-space ray into landscape local space
    const Matrix& matWorldInv = GetTransform()->GetWorldInvMat();
    const tRay ray = pMainCam->GetRay();

    tRay CamRay = {};
    CamRay.vStart = XMVector3TransformCoord(ray.vStart, matWorldInv);
    CamRay.vDir = XMVector3TransformNormal(ray.vDir, matWorldInv);
    CamRay.vDir.Normalize();

    // Compute intersection of ray with terrain
    tRaycastOut out = {Vec2(0.f, 0.f), (float)0x7fffffff, 0};
    m_crossBuffer->SetData(&out, 1);

    m_cSRaycast->SetHeightMap(m_heightMapTex);
    m_cSRaycast->SetFaceCount(m_faceX, m_faceZ);
    m_cSRaycast->SetCameraRay(CamRay);
    m_cSRaycast->SetOuputBuffer(m_crossBuffer);

    m_cSRaycast->Execute();

    // Debug
    // m_crossBuffer->GetData(&out);
}
} // namespace forest
