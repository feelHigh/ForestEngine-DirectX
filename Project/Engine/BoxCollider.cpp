#include "pch.h"
#include "BoxCollider.h"
#include "components.h"


namespace forest
{
BoxCollider::BoxCollider()
    : Collider(COMPONENT_TYPE::BOXCOLLIDER)
    , m_size(Vec3(1.f, 1.f, 1.f))
{
}

BoxCollider::~BoxCollider()
{
}

void BoxCollider::begin()
{
    Collider::begin();
}

void BoxCollider::finaltick()
{
    Collider::finaltick();

    // skip debug draw when disabled
    if (!m_bEnabled)
        return;

    Vec3 scale = GetTransform()->GetWorldScale();
    const float WorldRatio = GetTransform()->GetWorldRatio();

    Matrix matPhysXScale = XMMatrixScaling(scale.x * m_size.x, scale.y * m_size.y, scale.z * m_size.z);
    Matrix matWorldScaleInv = XMMatrixScaling(1.f / scale.x, 1.f / scale.y, 1.f / scale.z);
    Matrix matCenterTrans = XMMatrixTranslation(WorldRatio * m_center.x, WorldRatio * m_center.y, WorldRatio * m_center.z);
    Vec3 color = m_collisionCount > 0 || m_triggerCount > 0 ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f);

    // PhysX SRT * Transform SRT
    GamePlayStatic::DrawDebugBox(matPhysXScale * matCenterTrans * matWorldScaleInv * GetTransform()->GetWorldMat(), color, true);
}

void BoxCollider::SetSize(Vec3 _size)
{
    if (m_size == _size)
        return;

    m_size = _size;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

UINT BoxCollider::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider::SaveToLevelFile(_File);
    fwrite(&m_size, sizeof(Vec3), 1, _File);

    MemoryByte += sizeof(Vec3);

    return MemoryByte;
}

UINT BoxCollider::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider::LoadFromLevelFile(_File);
    fread(&m_size, sizeof(Vec3), 1, _File);

    MemoryByte += sizeof(Vec3);

    return MemoryByte;
}

} // namespace forest
