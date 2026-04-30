#include "pch.h"
#include "Collider.h"
#include "Script.h"
#include "physx/PxPhysicsAPI.h"

#include "PhysicsMgr.h"

#include "Transform.h"


namespace forest
{
Collider::Collider(COMPONENT_TYPE _Type)
    : Component(_Type)
    , m_runtimeShape(nullptr)
    , m_bTrigger(false)
    , m_mtrl(nullptr)
    , m_center(Vec3())
    , m_collisionCount(0)
    , m_triggerCount(0)
    , m_bEnabled(true)
    , m_prevScale(Vec3())
    , m_nextCenter(Vec3())
{
}

Collider::Collider(const Collider& origin)
    : Component(origin)
    , m_runtimeShape(nullptr)
    , m_bTrigger(origin.m_bTrigger)
    , m_mtrl(origin.m_mtrl)
    , m_center(origin.m_center)
    , m_collisionCount(0)
    , m_triggerCount(0)
    , m_bEnabled(origin.m_bEnabled)
    , m_prevScale(Vec3())
    , m_nextCenter(origin.m_nextCenter)
{
}

Collider::~Collider()
{
}

void Collider::begin()
{
    m_prevScale = GetTransform()->GetTransformWorldScale();
}

void Collider::finaltick()
{
    m_center = m_nextCenter;

    // shape is geometry-baked at creation; rebuild when Transform scale changes
    Vec3 TransformWorldScale = GetTransform()->GetTransformWorldScale();
    if ((m_prevScale - TransformWorldScale).Length() > 1e-3f)
    {
        GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
    }

    m_prevScale = TransformWorldScale;

    if (nullptr == m_runtimeShape)
        return;

    // sync PhysX actor pose from Transform
    const float PPM = PhysicsMgr::GetInst()->GetPPM();

    Vec3 WorldPos = GetTransform()->GetWorldPos();
    Quat WorldQuat = GetTransform()->GetWorldQuaternion();

    WorldPos /= PPM;

    physx::PxTransform PxTr = physx::PxTransform(WorldPos, physx::PxQuat(WorldQuat.x, WorldQuat.y, WorldQuat.z, WorldQuat.w));

    physx::PxShape* shape = (physx::PxShape*)m_runtimeShape;
    physx::PxRigidActor* body = shape->getActor();
    body->setGlobalPose(PxTr);

    physx::PxTransform LocalPos = shape->getLocalPose();
    LocalPos.p = GetTransform()->GetWorldRatio() * m_center;
    LocalPos.p /= PPM;
    shape->setLocalPose(LocalPos);
}

void Collider::SetTrigger(bool _Trigger)
{
    if (m_bTrigger == _Trigger)
        return;

    m_bTrigger = _Trigger;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

void Collider::SetMaterial(Ptr<PhysicMaterial> _Mtrl)
{
    if (m_mtrl == _Mtrl)
        return;

    m_mtrl = _Mtrl;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

void Collider::SetCenter(Vec3 _Center)
{
    if (m_nextCenter == _Center)
        return;

    m_nextCenter = _Center;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

void Collider::SetEnabled(bool _bEnabled)
{
    if (m_bEnabled == _bEnabled)
        return;

    m_bEnabled = _bEnabled;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

void Collider::OnCollisionEnter(Collider* _OtherCollider)
{
    ++m_collisionCount;

    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnCollisionEnter(_OtherCollider);
}

void Collider::OnCollisionStay(Collider* _OtherCollider)
{
    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnCollisionStay(_OtherCollider);
}

void Collider::OnCollisionExit(Collider* _OtherCollider)
{
    --m_collisionCount;

    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnCollisionExit(_OtherCollider);
}

void Collider::OnTriggerEnter(Collider* _OtherCollider)
{
    ++m_triggerCount;

    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnTriggerEnter(_OtherCollider);
}

void Collider::OnTriggerStay(Collider* _OtherCollider)
{
    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnTriggerStay(_OtherCollider);
}

void Collider::OnTriggerExit(Collider* _OtherCollider)
{
    --m_triggerCount;

    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnTriggerExit(_OtherCollider);
}

void Collider::OnControllerColliderHit(ControllerColliderHit Hit)
{
    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnControllerColliderHit(Hit);
}

UINT Collider::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fwrite(&m_bTrigger, sizeof(bool), 1, _File);
    MemoryByte += SaveAssetRef(m_mtrl, _File);
    fwrite(&m_center, sizeof(Vec3), 1, _File);
    fwrite(&m_bEnabled, sizeof(bool), 1, _File);

    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(Vec3);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

UINT Collider::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fread(&m_bTrigger, sizeof(bool), 1, _File);
    MemoryByte += LoadAssetRef(m_mtrl, _File);
    fread(&m_center, sizeof(Vec3), 1, _File);
    fread(&m_bEnabled, sizeof(bool), 1, _File);

    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(Vec3);
    MemoryByte += sizeof(bool);

    m_nextCenter = m_center;

    return MemoryByte;
}

} // namespace forest
