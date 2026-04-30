#include "pch.h"
#include "RigidBody.h"
#include "physx/PxPhysicsAPI.h"

#include "PhysicsMgr.h"

#include "Transform.h"


namespace forest
{
Rigidbody::Rigidbody()
    : Component(COMPONENT_TYPE::RIGIDBODY)
    , m_runtimeBody(nullptr)
    , m_mass(1.f)
    , m_drag(0.f)
    , m_angularDrag(0.05f)
    , m_bGravity(true)
    , m_bKinematic(false)
    , m_collisionDetectionType(CollisionDetection_TYPE::Discrete)
    , m_freezePosition{}
    , m_freezeRotation{}
{
}

Rigidbody::Rigidbody(const Rigidbody& origin)
    : Component(origin)
    , m_runtimeBody(nullptr)
    , m_mass(origin.m_mass)
    , m_drag(origin.m_drag)
    , m_angularDrag(origin.m_angularDrag)
    , m_bGravity(origin.m_bGravity)
    , m_bKinematic(origin.m_bKinematic)
    , m_collisionDetectionType(origin.m_collisionDetectionType)
    , m_freezePosition{origin.m_freezePosition[0], origin.m_freezePosition[1], origin.m_freezePosition[2]}
    , m_freezeRotation{origin.m_freezeRotation[0], origin.m_freezeRotation[1], origin.m_freezeRotation[2]}
{
}

Rigidbody::~Rigidbody()
{
}

void Rigidbody::finaltick()
{
    if (nullptr == m_runtimeBody)
        return;

    // sync PhysX actor pose from Transform
    float PPM = PhysicsMgr::GetInst()->GetPPM();

    Vec3 WorldPos = GetTransform()->GetWorldPos();
    Quat WorldQuat = GetTransform()->GetWorldQuaternion();

    WorldPos /= PPM;

    physx::PxTransform PxTr = physx::PxTransform(WorldPos, physx::PxQuat(WorldQuat.x, WorldQuat.y, WorldQuat.z, WorldQuat.w));

    physx::PxRigidActor* body = (physx::PxRigidActor*)m_runtimeBody;
    body->setGlobalPose(PxTr);
}

void Rigidbody::AddForce(Vec3 _Force, ForceMode _Mode)
{
    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;

    switch (_Mode)
    {
    case ForceMode::Force:
        body->addForce(physx::PxVec3(_Force.x, _Force.y, _Force.z), physx::PxForceMode::eFORCE);
        break;
    case ForceMode::Acceleration:
        body->addForce(physx::PxVec3(_Force.x, _Force.y, _Force.z), physx::PxForceMode::eACCELERATION);
        break;
    case ForceMode::Impulse:
        body->addForce(physx::PxVec3(_Force.x, _Force.y, _Force.z), physx::PxForceMode::eIMPULSE);
    break;
    case ForceMode::VelocityChange:
        body->addForce(physx::PxVec3(_Force.x, _Force.y, _Force.z), physx::PxForceMode::eVELOCITY_CHANGE);
        break;
    }
}

void Rigidbody::AddTorque(Vec3 _Torque, ForceMode _Mode)
{
    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;

    switch (_Mode)
    {
    case ForceMode::Force:
        body->addTorque(physx::PxVec3(_Torque.x, _Torque.y, _Torque.z), physx::PxForceMode::eFORCE);
        break;
    case ForceMode::Acceleration:
        body->addTorque(physx::PxVec3(_Torque.x, _Torque.y, _Torque.z), physx::PxForceMode::eACCELERATION);
        break;
    case ForceMode::Impulse:
        body->addTorque(physx::PxVec3(_Torque.x, _Torque.y, _Torque.z), physx::PxForceMode::eIMPULSE);
        break;
    case ForceMode::VelocityChange:
        body->addTorque(physx::PxVec3(_Torque.x, _Torque.y, _Torque.z), physx::PxForceMode::eVELOCITY_CHANGE);
        break;
    }
}

float Rigidbody::GetSpeed()
{
    if (nullptr == m_runtimeBody)
        return 0.f;

    return GetVelocity().Length();
}

Vec3 Rigidbody::GetVelocity()
{
    if (nullptr == m_runtimeBody)
        return Vec3();

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    return body->getLinearVelocity();
}

void Rigidbody::SetVelocity(Vec3 _vel)
{
    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    body->setLinearVelocity(_vel);
}

Vec3 Rigidbody::GetAngularVelocity()
{
    if (nullptr == m_runtimeBody)
        return Vec3();

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    return body->getAngularVelocity();
}

void Rigidbody::SetAngularVelocity(Vec3 _vel)
{
    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    body->setAngularVelocity(_vel);
}

Vec3 Rigidbody::GetInertiaTensor()
{
    if (nullptr == m_runtimeBody)
        return Vec3();

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    return body->getMassSpaceInertiaTensor();
}

void Rigidbody::SetInertiaTensor(Vec3 _Tensor)
{
    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    body->setMassSpaceInertiaTensor(_Tensor);
}

Vec3 Rigidbody::GetLocalCenterOfMass()
{
    if (nullptr == m_runtimeBody)
        return Vec3();

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    return body->getCMassLocalPose().p;
}

void Rigidbody::SetLocalCenterOfMass(Vec3 _Center)
{
    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    physx::PxTransform PxTr = body->getCMassLocalPose();
    PxTr.p = _Center;
    body->setCMassLocalPose(PxTr);
}

bool Rigidbody::IsSleeping()
{
    if (nullptr == m_runtimeBody)
        return false;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    return body->isSleeping();
}

void Rigidbody::Sleep()
{
    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    body->putToSleep();
}

void Rigidbody::WakeUp()
{
    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    body->wakeUp();
}

void Rigidbody::SetMass(float _Mass)
{
    m_mass = _Mass;

    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    body->setMass(m_mass);
}

void Rigidbody::SetDrag(float _Drag)
{
    m_drag = _Drag;

    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    body->setLinearDamping(m_drag);
}

void Rigidbody::SetAngularDrag(float _Drag)
{
    m_angularDrag = _Drag;

    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    body->setAngularDamping(m_angularDrag);
}

void Rigidbody::SetUseGravity(bool _bGravity)
{
    m_bGravity = _bGravity;

    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    body->setActorFlag(physx::PxActorFlag::eDISABLE_GRAVITY, !m_bGravity);
}

void Rigidbody::SetKinematic(bool _kinematic)
{
    m_bKinematic = _kinematic;

    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;
    body->setRigidBodyFlag(physx::PxRigidBodyFlag::eKINEMATIC, m_bKinematic);
}

void Rigidbody::SetCollisionDetectionType(CollisionDetection_TYPE _ColDet)
{
    m_collisionDetectionType = _ColDet;

    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;

    switch (m_collisionDetectionType)
    {
    case CollisionDetection_TYPE::Discrete: {
        body->setRigidBodyFlag(physx::PxRigidBodyFlag::eENABLE_CCD, false);
        body->setRigidBodyFlag(physx::PxRigidBodyFlag::eENABLE_SPECULATIVE_CCD, false);
    }
    break;
    case CollisionDetection_TYPE::Continuous: {
        body->setRigidBodyFlag(physx::PxRigidBodyFlag::eENABLE_CCD, true);
        body->setRigidBodyFlag(physx::PxRigidBodyFlag::eENABLE_SPECULATIVE_CCD, false);
    }
    break;
    case CollisionDetection_TYPE::ContinuousSpecutive: {
        body->setRigidBodyFlag(physx::PxRigidBodyFlag::eENABLE_CCD, true);
        body->setRigidBodyFlag(physx::PxRigidBodyFlag::eENABLE_SPECULATIVE_CCD, true);
    }
    break;
    }
}

void Rigidbody::SetFreezePosition(AXIS_TYPE _Axis, bool _Freeze)
{
    m_freezePosition[(UINT)_Axis] = _Freeze;

    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;

    body->setRigidDynamicLockFlag(physx::PxRigidDynamicLockFlag::eLOCK_LINEAR_X, m_freezePosition[0]);
    body->setRigidDynamicLockFlag(physx::PxRigidDynamicLockFlag::eLOCK_LINEAR_Y, m_freezePosition[1]);
    body->setRigidDynamicLockFlag(physx::PxRigidDynamicLockFlag::eLOCK_LINEAR_Z, m_freezePosition[2]);
}

void Rigidbody::SetFreezeRotation(AXIS_TYPE _Axis, bool _Freeze)
{
    m_freezeRotation[(UINT)_Axis] = _Freeze;

    if (nullptr == m_runtimeBody)
        return;

    physx::PxRigidDynamic* body = (physx::PxRigidDynamic*)m_runtimeBody;

    body->setRigidDynamicLockFlag(physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_X, m_freezeRotation[0]);
    body->setRigidDynamicLockFlag(physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y, m_freezeRotation[1]);
    body->setRigidDynamicLockFlag(physx::PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z, m_freezeRotation[2]);
}

UINT Rigidbody::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fwrite(&m_mass, sizeof(float), 1, _File);
    fwrite(&m_drag, sizeof(float), 1, _File);
    fwrite(&m_angularDrag, sizeof(float), 1, _File);
    fwrite(&m_bGravity, sizeof(bool), 1, _File);
    fwrite(&m_bKinematic, sizeof(bool), 1, _File);
    fwrite(&m_collisionDetectionType, sizeof(CollisionDetection_TYPE), 1, _File);
    fwrite(&m_freezePosition, sizeof(bool), 3, _File);
    fwrite(&m_freezeRotation, sizeof(bool), 3, _File);

    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(CollisionDetection_TYPE);
    MemoryByte += sizeof(bool) * 3;
    MemoryByte += sizeof(bool) * 3;

    return MemoryByte;
}

UINT Rigidbody::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fread(&m_mass, sizeof(float), 1, _File);
    fread(&m_drag, sizeof(float), 1, _File);
    fread(&m_angularDrag, sizeof(float), 1, _File);
    fread(&m_bGravity, sizeof(bool), 1, _File);
    fread(&m_bKinematic, sizeof(bool), 1, _File);
    fread(&m_collisionDetectionType, sizeof(CollisionDetection_TYPE), 1, _File);
    fread(&m_freezePosition, sizeof(bool), 3, _File);
    fread(&m_freezeRotation, sizeof(bool), 3, _File);

    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(CollisionDetection_TYPE);
    MemoryByte += sizeof(bool) * 3;
    MemoryByte += sizeof(bool) * 3;

    return MemoryByte;
}

} // namespace forest
