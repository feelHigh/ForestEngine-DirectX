#include "pch.h"
#include "TextRender.h"

#include "FontMgr.h"
#include "RenderMgr.h"
#include "LevelMgr.h"

#include "Device.h"
#include "Level.h"
#include "components.h"


namespace forest
{
TextRender::TextRender()
    : RenderComponent(COMPONENT_TYPE::TEXTRENDER)
    , m_text()
    , m_size(10.f)
    , m_color(Vec4(255.f, 255.f, 255.f, 255.f))
    , m_cameraIdx(0)
{
    SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"Std2DMtrl"), 0); // Not Use

    SetFrustumCheck(false);
    SetCastShadow(false);
}

TextRender::~TextRender()
{
}

void TextRender::finaltick()
{
    RenderComponent::finaltick();
}

void TextRender::render()
{
    Camera* pCam = nullptr;

    if (LevelMgr::GetInst()->GetCurrentLevel()->GetState() == LEVEL_STATE::PLAY)
        pCam = RenderMgr::GetInst()->GetCamera(m_cameraIdx);
    else
        pCam = RenderMgr::GetInst()->GetEditorCamera();

    if (nullptr == pCam)
        return;

    // World Coordinate → Ndc Coordinate
    Vec3 WorldPos = GetTransform()->GetWorldPos();
    Matrix viewMat = pCam->GetViewMat();
    Matrix projMat = pCam->GetProjMat();

    Vec4 viewpos = XMVector3Transform(WorldPos, viewMat);
    Vec4 projPos = XMVector4Transform(viewpos, projMat);

    Vec3 NdcPos = Vec3();
    NdcPos.x = projPos.x / projPos.w;
    NdcPos.y = projPos.y / projPos.w;
    NdcPos.z = projPos.z / projPos.w;

    // Skip if outside the visible NDC volume
    if (NdcPos.x < -1.0 || NdcPos.y < -1.0 || NdcPos.x > 1.0 || NdcPos.y > 1.0 || NdcPos.z > 1.0 || NdcPos.z < 0.f)
        return;

    // Ndc Coordinate → Screen Coordinate
    Vec2 Resolution = Device::GetInst()->GetRenderResolution();

    float x_screen = (NdcPos.x + 1.0f) * 0.5f * Resolution.x;
    float y_screen = (1.0f - NdcPos.y) * 0.5f * Resolution.y;

    FontMgr::GetInst()->DrawFont(m_text.c_str(), x_screen, y_screen, m_size, FontRGBA(m_color.x, m_color.y, m_color.z, m_color.w));
}

void TextRender::render(Ptr<Material> _mtrl)
{
    render();
}

void TextRender::render(UINT _Subset)
{
    render();
}

UINT TextRender::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += SaveWStringToFile(m_text, _File);
    fwrite(&m_size, sizeof(float), 1, _File);
    fwrite(&m_color, sizeof(Vec4), 1, _File);
    fwrite(&m_cameraIdx, sizeof(int), 1, _File);

    MemoryByte += sizeof(float);
    MemoryByte += sizeof(Vec4);
    MemoryByte += sizeof(int);

    return MemoryByte;
}

UINT TextRender::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += LoadWStringFromFile(m_text, _File);
    fread(&m_size, sizeof(float), 1, _File);
    fread(&m_color, sizeof(Vec4), 1, _File);
    fread(&m_cameraIdx, sizeof(int), 1, _File);

    MemoryByte += sizeof(float);
    MemoryByte += sizeof(Vec4);
    MemoryByte += sizeof(int);

    return MemoryByte;
}

} // namespace forest
