#include "pch.h"
#include "CharacterController.h"
#include "physx/PxPhysicsAPI.h"

#include "PhysicsMgr.h"
#include "LevelMgr.h"
#include "TimeMgr.h"

#include "Transform.h"
#include "Script.h"
#include "Level.h"


namespace forest
{
CharacterController::CharacterController()
    : Collider(COMPONENT_TYPE::CHARACTERCONTROLLER)
    , m_slopeLimit(45.f)
    , m_stepOffset(0.3f)
    , m_skinWidth(0.08f)
    , m_minMoveDistance(0.f)
    , m_radius(0.5f)
    , m_height(2.f)
    , m_bGrounded(false)
{
}

CharacterController::~CharacterController()
{
}

void CharacterController::begin()
{
    Collider::begin();
}

void CharacterController::finaltick()
{
    m_center = m_nextCenter;

    // controller is geometry-baked at creation; rebuild when Transform scale changes
    Vec3 TransformWorldScale = GetTransform()->GetTransformWorldScale();
    if ((m_prevScale - TransformWorldScale).Length() > 1e-3f)
    {
        GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
    }

    m_prevScale = TransformWorldScale;
    const float WorldRatio = GetTransform()->GetWorldRatio();

    if (nullptr != m_runtimeShape)
    {
        const float PPM = PhysicsMgr::GetInst()->GetPPM();
        Vec3 WorldPos = GetTransform()->GetWorldPos();
        WorldPos += WorldRatio * m_center;
        WorldPos /= PPM;

        physx::PxController* PxCharacterController = (physx::PxController*)m_runtimeShape;
        PxCharacterController->setPosition(physx::PxVec3d(WorldPos.x, WorldPos.y, WorldPos.z));
    }

    // skip debug draw when disabled
    if (!m_bEnabled)
        return;

    // during Play/Simulate, suppress draw until the PxController has been created
    if (nullptr == m_runtimeShape)
    {
        LEVEL_STATE CurLevelState = LevelMgr::GetInst()->GetCurrentLevel()->GetState();
        if (CurLevelState == LEVEL_STATE::PLAY || CurLevelState == LEVEL_STATE::SIMULATE)
        {
            return;
        }
    }

    Vec3 worldpos = GetTransform()->GetWorldPos();
    Vec3 scale = GetTransform()->GetWorldScale();

    float HalfHeight = m_height / 2.f - m_radius;

    float RadiusScale = 1.f;
    float HeightScale = 1.f;

    RadiusScale = scale.x > scale.z ? scale.x : scale.z;
    HeightScale = scale.y;
    Matrix matPhysXScale = XMMatrixScaling(RadiusScale, HeightScale, RadiusScale);

    Matrix matCenterTrans = XMMatrixTranslation(WorldRatio * m_center.x, WorldRatio * m_center.y, WorldRatio * m_center.z);
    Matrix matWorldScaleInv = XMMatrixScaling(1.f / scale.x, 1.f / scale.y, 1.f / scale.z);
    Vec3 color = m_collisionCount > 0 || m_triggerCount > 0 ? Vec3(1.f, 0.f, 0.f) : Vec3(0.f, 1.f, 0.f);

    Matrix matWorldTrans = XMMatrixTranslation(worldpos.x, worldpos.y, worldpos.z);
    Matrix matWorldScale = XMMatrixScaling(scale.x, scale.y, scale.z);

    // PhysX SRT * Transform ST
    GamePlayStatic::DrawDebugCapsule(matPhysXScale * matCenterTrans * matWorldScaleInv * matWorldScale * matWorldTrans, m_radius, HalfHeight,
                                     AXIS_TYPE::Y, color, true);
}

void CharacterController::Move(Vec3 _Motion)
{
    if (nullptr == m_runtimeShape || _Motion == Vector3::Zero)
        return;

    int LayerIdx = GetOwner()->GetLayerIdx();
    physx::PxFilterData filterData;
    filterData.word0 = PhysicsMgr::GetInst()->GetCollisionLayer(LayerIdx); // collision mask for this layer

    physx::PxControllerCollisionFlags MoveFlags =
        ((physx::PxController*)m_runtimeShape)->move(_Motion, m_minMoveDistance, DT, physx::PxControllerFilters(&filterData));

    m_bGrounded = physx::PxControllerCollisionFlag::eCOLLISION_DOWN & MoveFlags;

    // write controller pose back to Transform
    const float PPM = PhysicsMgr::GetInst()->GetPPM();
    const float WorldRatio = GetTransform()->GetWorldRatio();

    physx::PxController* PxCharacterController = (physx::PxController*)m_runtimeShape;
    physx::PxVec3d PxPos = PxCharacterController->getPosition();
    Vec3 vPosOffset = Vec3((float)PxPos.x, (float)PxPos.y, (float)PxPos.z);
    vPosOffset -= (GetTransform()->GetWorldRatio() * m_center) / PPM;
    vPosOffset *= PPM;

    vPosOffset = GetTransform()->GetWorldPos() - vPosOffset;

    GetTransform()->SetLocalPos(GetTransform()->GetLocalPos() - vPosOffset);
}

void CharacterController::SetSlopeLimit(float _Limit)
{
    if (m_slopeLimit == _Limit)
        return;

    m_slopeLimit = _Limit;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

void CharacterController::SetStepOffset(float _Offset)
{
    if (m_stepOffset == _Offset)
        return;

    m_stepOffset = _Offset;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

void CharacterController::SetSkinWidth(float _Width)
{
    if (m_skinWidth == _Width)
        return;

    m_skinWidth = _Width;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

void CharacterController::SetMinMoveDistance(float _Dist)
{
    if (m_minMoveDistance == _Dist)
        return;

    m_minMoveDistance = _Dist;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

void CharacterController::SetRadius(float _Radius)
{
    if (m_radius == _Radius)
        return;

    m_radius = _Radius;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

void CharacterController::SetHeight(float _Height)
{
    if (m_height == _Height)
        return;

    m_height = _Height;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

Vec3 CharacterController::GetControllerPos()
{
    if (nullptr == m_runtimeShape)
        return Vec3();

    physx::PxController* PxCharacterController = (physx::PxController*)m_runtimeShape;
    Vec3 pos = physx::toVec3(PxCharacterController->getPosition());
    float PPM = PhysicsMgr::GetInst()->GetPPM();
    pos *= PPM;

    return pos;
}

Vec3 CharacterController::GetFootPos()
{
    if (nullptr == m_runtimeShape)
        return Vec3();

    physx::PxController* PxCharacterController = (physx::PxController*)m_runtimeShape;
    Vec3 FootPos = physx::toVec3(PxCharacterController->getFootPosition());
    float PPM = PhysicsMgr::GetInst()->GetPPM();
    FootPos *= PPM;

    return FootPos;
}

UINT CharacterController::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider::SaveToLevelFile(_File);

    fwrite(&m_slopeLimit, sizeof(float), 1, _File);
    fwrite(&m_stepOffset, sizeof(float), 1, _File);
    fwrite(&m_skinWidth, sizeof(float), 1, _File);
    fwrite(&m_minMoveDistance, sizeof(float), 1, _File);
    fwrite(&m_radius, sizeof(float), 1, _File);
    fwrite(&m_height, sizeof(float), 1, _File);

    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);

    return MemoryByte;
}

UINT CharacterController::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider::LoadFromLevelFile(_File);

    fread(&m_slopeLimit, sizeof(float), 1, _File);
    fread(&m_stepOffset, sizeof(float), 1, _File);
    fread(&m_skinWidth, sizeof(float), 1, _File);
    fread(&m_minMoveDistance, sizeof(float), 1, _File);
    fread(&m_radius, sizeof(float), 1, _File);
    fread(&m_height, sizeof(float), 1, _File);

    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);

    return MemoryByte;
}

} // namespace forest
