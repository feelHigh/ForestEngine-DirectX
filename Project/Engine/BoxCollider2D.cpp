#include "pch.h"
#include "BoxCollider2D.h"

#include "components.h"


namespace forest
{
BoxCollider2D::BoxCollider2D()
    : Collider2D(COMPONENT_TYPE::BOXCOLLIDER2D)
    , m_size(Vec2(0.5f, 0.5f))
{
}

BoxCollider2D::~BoxCollider2D()
{
}

void BoxCollider2D::begin()
{
    Collider2D::begin();
}

void BoxCollider2D::finaltick()
{
    Collider2D::finaltick();

    // skip debug draw when disabled
    if (!m_bEnabled)
        return;

    Vec3 scale = GetTransform()->GetWorldScale();

    Matrix matWorld = GetTransform()->GetWorldMat();
    Matrix matTranslation = XMMatrixTranslation(m_offset.x * scale.x, m_offset.y * scale.y, 0.0f);
    Matrix matScale = XMMatrixScaling(2.f * m_size.x * scale.x, 2.f * m_size.y * scale.y, 1.f);
    Matrix matInvScale = XMMatrixScaling(1.f / scale.x, 1.f / scale.y, 1.f / scale.z);

    Vec3 color = m_collisionCount > 0 || m_triggerCount > 0 ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f);

    GamePlayStatic::DrawDebugRect(matScale * matTranslation * matInvScale * matWorld, color, false);
}

void BoxCollider2D::SetSize(Vec2 _size)
{
    if (m_size == _size)
        return;

    m_size = _size;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

UINT BoxCollider2D::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider2D::SaveToLevelFile(_File);
    fwrite(&m_size, sizeof(Vec2), 1, _File);

    MemoryByte += sizeof(Vec2);

    return MemoryByte;
}

UINT BoxCollider2D::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider2D::LoadFromLevelFile(_File);
    fread(&m_size, sizeof(Vec2), 1, _File);

    MemoryByte += sizeof(Vec2);

    return MemoryByte;
}

} // namespace forest
