#include "pch.h"
#include "Light2D.h"

#include "RenderMgr.h"
#include "Transform.h"
#include "MeshRender.h"


namespace forest
{
Light2D::Light2D()
    : Component(COMPONENT_TYPE::LIGHT2D)
    , m_info{}
{
    m_info.vRadiance = Vec4(1.f, 1.f, 1.f, 1.f);

    m_info.fRadius = 0.f;
    m_info.fAngle = 0.f;

    m_info.LightType = (int)LIGHT_TYPE::POINT;

    m_info.fallOffStart = 0.f;
    m_info.fallOffEnd = 1000.f;
    m_info.spotPower = 100.f;
}

Light2D::~Light2D()
{
}

void Light2D::finaltick()
{
    // Register light to GPU constant buffer slot
    RenderMgr::GetInst()->RegisterLight2D(this);

    m_info.vWorldPos = GetTransform()->GetWorldPos();
    m_info.vWorldDir = GetTransform()->GetWorldDir(DIR_TYPE::RIGHT);

    GamePlayStatic::DrawDebugCircle(m_info.vWorldPos, m_info.fRadius, Vec3(1.f, 1.f, 1.f), false);
}

UINT Light2D::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fwrite(&m_info, sizeof(tLightInfo), 1, _File);

    MemoryByte += sizeof(tLightInfo);

    return MemoryByte;
}

UINT Light2D::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fread(&m_info, sizeof(tLightInfo), 1, _File);

    MemoryByte += sizeof(tLightInfo);

    return MemoryByte;
}

} // namespace forest
