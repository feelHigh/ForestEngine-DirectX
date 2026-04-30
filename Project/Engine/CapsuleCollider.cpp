#include "pch.h"
#include "CapsuleCollider.h"
#include "components.h"


namespace forest
{
CapsuleCollider::CapsuleCollider()
    : Collider(COMPONENT_TYPE::CAPSULECOLLIDER)
    , m_radius(0.5f)
    , m_height(2.f)
    , m_direction(AXIS_TYPE::Y)
{
}

CapsuleCollider::~CapsuleCollider()
{
}

void CapsuleCollider::begin()
{
    Collider::begin();
}

void CapsuleCollider::finaltick()
{
    Collider::finaltick();

    // skip debug draw when disabled
    if (!m_bEnabled)
        return;

    Vec3 scale = GetTransform()->GetWorldScale();
    const float WorldRatio = GetTransform()->GetWorldRatio();

    float HalfHeight = m_height / 2.f - m_radius;

    float RadiusScale = 1.f;
    float HeightScale = 1.f;
    Matrix matPhysXScale = Matrix();

    switch (m_direction)
    {
    case AXIS_TYPE::X: {
        RadiusScale = scale.y > scale.z ? scale.y : scale.z;
        HeightScale = scale.x;

        matPhysXScale = XMMatrixScaling(HeightScale, RadiusScale, RadiusScale);
    }
    break;
    case AXIS_TYPE::Y: {
        RadiusScale = scale.x > scale.z ? scale.x : scale.z;
        HeightScale = scale.y;

        matPhysXScale = XMMatrixScaling(RadiusScale, HeightScale, RadiusScale);
    }
    break;
    case AXIS_TYPE::Z: {
        RadiusScale = scale.x > scale.y ? scale.x : scale.y;
        HeightScale = scale.z;

        matPhysXScale = XMMatrixScaling(RadiusScale, RadiusScale, HeightScale);
    }
    break;
    }

    Matrix matCenterTrans = XMMatrixTranslation(WorldRatio * m_center.x, WorldRatio * m_center.y, WorldRatio * m_center.z);
    Matrix matWorldScaleInv = XMMatrixScaling(1.f / scale.x, 1.f / scale.y, 1.f / scale.z);
    Vec3 color = m_collisionCount > 0 || m_triggerCount > 0 ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f);

    // PhysX SRT * Transform SRT
    GamePlayStatic::DrawDebugCapsule(matPhysXScale * matCenterTrans * matWorldScaleInv * GetTransform()->GetWorldMat(), m_radius, HalfHeight,
                                     m_direction, color, true);
}

void CapsuleCollider::SetRadius(float _Radius)
{
    if (m_radius == _Radius)
        return;

    m_radius = _Radius;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

void CapsuleCollider::SetHeight(float _Height)
{
    if (m_height == _Height)
        return;

    m_height = _Height;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

void CapsuleCollider::SetAxisDirection(AXIS_TYPE _Dir)
{
    if (m_direction == _Dir)
        return;

    m_direction = _Dir;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

UINT CapsuleCollider::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider::SaveToLevelFile(_File);
    fwrite(&m_radius, sizeof(float), 1, _File);
    fwrite(&m_height, sizeof(float), 1, _File);
    fwrite(&m_direction, sizeof(AXIS_TYPE), 1, _File);

    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(AXIS_TYPE);

    return MemoryByte;
}

UINT CapsuleCollider::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider::LoadFromLevelFile(_File);
    fread(&m_radius, sizeof(float), 1, _File);
    fread(&m_height, sizeof(float), 1, _File);
    fread(&m_direction, sizeof(AXIS_TYPE), 1, _File);

    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(AXIS_TYPE);

    return MemoryByte;
}

} // namespace forest
