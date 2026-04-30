#include "pch.h"
#include "SphereCollider.h"
#include "components.h"


namespace forest
{
SphereCollider::SphereCollider()
    : Collider(COMPONENT_TYPE::SPHERECOLLIDER)
    , m_radius(0.5f)
{
}

SphereCollider::~SphereCollider()
{
}

void SphereCollider::begin()
{
    Collider::begin();
}

void SphereCollider::finaltick()
{
    Collider::finaltick();

    // skip debug draw when disabled
    if (!m_bEnabled)
        return;

    Vec3 scale = GetTransform()->GetWorldScale();
    const float WorldRatio = GetTransform()->GetWorldRatio();

    Matrix matPhysXScale = XMMatrixScaling(scale.x * m_radius * 2.f, scale.y * m_radius * 2.f, scale.z * m_radius * 2.f);
    Matrix matWorldScaleInv = XMMatrixScaling(1.f / scale.x, 1.f / scale.y, 1.f / scale.z);
    Matrix matCenterTrans = XMMatrixTranslation(WorldRatio * m_center.x, WorldRatio * m_center.y, WorldRatio * m_center.z);
    Vec3 color = m_collisionCount > 0 || m_triggerCount > 0 ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f);

    // PhysX SRT * Transform SRT
    GamePlayStatic::DrawDebugSphere(matPhysXScale * matCenterTrans * matWorldScaleInv * GetTransform()->GetWorldMat(), color, true);
}

void SphereCollider::SetRadius(float _Radius)
{
    if (m_radius == _Radius)
        return;

    m_radius = _Radius;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

UINT SphereCollider::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider::SaveToLevelFile(_File);
    fwrite(&m_radius, sizeof(float), 1, _File);

    MemoryByte += sizeof(float);

    return MemoryByte;
}

UINT SphereCollider::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider::LoadFromLevelFile(_File);
    fread(&m_radius, sizeof(float), 1, _File);

    MemoryByte += sizeof(float);

    return MemoryByte;
}

} // namespace forest
