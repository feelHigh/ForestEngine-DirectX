#include "pch.h"
#include "CircleCollider2D.h"

#include "components.h"


namespace forest
{
CircleCollider2D::CircleCollider2D()
    : Collider2D(COMPONENT_TYPE::CIRCLECOLLIDER2D)
    , m_radius(1.f)

{
}

CircleCollider2D::~CircleCollider2D()
{
}

void CircleCollider2D::begin()
{
    Collider2D::begin();
}

void CircleCollider2D::finaltick()
{
    Collider2D::finaltick();

    // skip debug draw when disabled
    if (!m_bEnabled)
        return;

    Vec3 sacle = GetTransform()->GetWorldScale();

    Matrix matWorld = GetTransform()->GetWorldMat();
    Matrix matTranslation = XMMatrixTranslation(m_offset.x * sacle.x, m_offset.y * sacle.y, 0.0f);
    Matrix matScale = XMMatrixScaling(m_radius * sacle.x, m_radius * sacle.x, 1.f);
    Matrix matInvScale = XMMatrixScaling(1.f / sacle.x, 1.f / sacle.y, 1.f / sacle.z);

    Vec3 color = m_collisionCount > 0 || m_triggerCount > 0 ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f);

    GamePlayStatic::DrawDebugCircle(matScale * matTranslation * matInvScale * matWorld, color, false);
}

void CircleCollider2D::SetRadius(float _Radius)
{
    if (m_radius == _Radius)
        return;

    m_radius = _Radius;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

UINT CircleCollider2D::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider2D::SaveToLevelFile(_File);
    fwrite(&m_radius, sizeof(float), 1, _File);

    MemoryByte += sizeof(float);

    return MemoryByte;
}

UINT CircleCollider2D::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider2D::LoadFromLevelFile(_File);
    fread(&m_radius, sizeof(float), 1, _File);

    MemoryByte += sizeof(float);

    return MemoryByte;
}

} // namespace forest
