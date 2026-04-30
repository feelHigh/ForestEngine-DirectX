#include "pch.h"
#include "pch.h"
#include "Physics2DMgr.h"

#include "Rigidbody2D.h"
#include <box2d/b2_body.h>
#include "Transform.h"


namespace forest
{
Rigidbody2D::Rigidbody2D()
    : Component(COMPONENT_TYPE::RIGIDBODY2D)
    , m_runtimeBody(nullptr)
    , m_bodyType(BODY_TYPE::Dynamic)
    , m_bSimulated(true)
    , m_bAutoMass(false)
    , m_mass(1.f)
    , m_linearDrag(0.f)
    , m_angularDrag(0.05f)
    , m_gravityScale(1.f)
    , m_bFreezeRotation(false)
{
}

Rigidbody2D::Rigidbody2D(const Rigidbody2D& origin)
    : Component(origin)
    , m_runtimeBody(nullptr)
    , m_bodyType(origin.m_bodyType)
    , m_bSimulated(origin.m_bSimulated)
    , m_bAutoMass(origin.m_bAutoMass)
    , m_mass(origin.m_mass)
    , m_linearDrag(origin.m_linearDrag)
    , m_angularDrag(origin.m_angularDrag)
    , m_gravityScale(origin.m_gravityScale)
    , m_bFreezeRotation(origin.m_bFreezeRotation)
{
}

Rigidbody2D::~Rigidbody2D()
{
}

void Rigidbody2D::finaltick()
{
    if (nullptr == m_runtimeBody)
        return;

    // sync Box2D body pose from Transform
    b2Body* body = (b2Body*)m_runtimeBody;
    float PPM = Physics2DMgr::GetInst()->GetPPM();
    body->SetTransform(b2Vec2(GetTransform()->GetWorldPos().x / PPM, GetTransform()->GetWorldPos().y / PPM), GetTransform()->GetWorldRotation().z);
}

void Rigidbody2D::SetBodyType(BODY_TYPE _type)
{
    m_bodyType = _type;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

void Rigidbody2D::AddForce(Vec2 _Force, ForceMode2D _Mode)
{
    if (nullptr == m_runtimeBody)
        return;

    b2Body* body = (b2Body*)m_runtimeBody;

    switch (_Mode)
    {
    case ForceMode2D::Force:
        body->ApplyForceToCenter(_Force, true);
        break;
    case ForceMode2D::Impulse:
        body->ApplyLinearImpulseToCenter(_Force, true);
        break;
    }
}

void Rigidbody2D::AddTorque(float _Torque, ForceMode2D _Mode)
{
    if (nullptr == m_runtimeBody)
        return;

    b2Body* body = (b2Body*)m_runtimeBody;

    switch (_Mode)
    {
    case ForceMode2D::Force:
        body->ApplyTorque(_Torque, true);
        break;
    case ForceMode2D::Impulse:
        body->ApplyAngularImpulse(_Torque, true);
        break;
    }
}

Vec2 Rigidbody2D::GetVelocity()
{
    if (nullptr == m_runtimeBody)
        return Vec2();

    b2Body* body = (b2Body*)m_runtimeBody;
    b2Vec2 velocity = body->GetLinearVelocity();

    return velocity;
}

void Rigidbody2D::SetVelocity(Vec2 _Velocity)
{
    if (nullptr == m_runtimeBody)
        return;

    b2Body* body = (b2Body*)m_runtimeBody;
    body->SetLinearVelocity(_Velocity);
}

void Rigidbody2D::SetSimulated(bool _bSimulated)
{
    if (m_bSimulated == _bSimulated)
        return;

    m_bSimulated = _bSimulated;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

void Rigidbody2D::SetAutoMass(bool _Use)
{
    if (m_bAutoMass == _Use)
        return;

    m_bAutoMass = _Use;

    if (nullptr == m_runtimeBody)
        return;

    b2Body* body = (b2Body*)m_runtimeBody;
    body->ResetMassData();
    if (!m_bAutoMass)
    {
        SetMass(m_mass);
    }
}

void Rigidbody2D::SetMass(float _Mass)
{
    if (m_mass == _Mass)
        return;

    m_mass = _Mass;

    if (nullptr == m_runtimeBody)
        return;

    b2Body* body = (b2Body*)m_runtimeBody;
    b2MassData MassData = body->GetMassData();
    MassData.mass = m_mass;
    body->SetMassData(&MassData);
}

void Rigidbody2D::SetLinearDrag(float _Drag)
{
    if (m_linearDrag == _Drag)
        return;

    m_linearDrag = _Drag;

    if (nullptr == m_runtimeBody)
        return;

    b2Body* body = (b2Body*)m_runtimeBody;
    body->SetLinearDamping(m_linearDrag);
}

void Rigidbody2D::SetAngularDrag(float _Drag)
{
    if (m_angularDrag == _Drag)
        return;

    m_angularDrag = _Drag;

    if (nullptr == m_runtimeBody)
        return;

    b2Body* body = (b2Body*)m_runtimeBody;
    body->SetAngularDamping(m_angularDrag);
}

void Rigidbody2D::SetGravityScale(float _Scale)
{
    if (m_gravityScale == _Scale)
        return;

    m_gravityScale = _Scale;

    if (nullptr == m_runtimeBody)
        return;

    b2Body* body = (b2Body*)m_runtimeBody;
    body->SetGravityScale(m_gravityScale);
}

void Rigidbody2D::SetFreezeRotation(bool _bFreeze)
{
    if (m_bFreezeRotation == _bFreeze)
        return;

    m_bFreezeRotation = _bFreeze;

    if (nullptr == m_runtimeBody)
        return;

    b2Body* body = (b2Body*)m_runtimeBody;
    body->SetFixedRotation(m_bFreezeRotation);
}

UINT Rigidbody2D::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fwrite(&m_bodyType, sizeof(BODY_TYPE), 1, _File);
    fwrite(&m_bSimulated, sizeof(bool), 1, _File);
    fwrite(&m_bAutoMass, sizeof(bool), 1, _File);
    fwrite(&m_mass, sizeof(float), 1, _File);
    fwrite(&m_linearDrag, sizeof(float), 1, _File);
    fwrite(&m_angularDrag, sizeof(float), 1, _File);
    fwrite(&m_gravityScale, sizeof(float), 1, _File);
    fwrite(&m_bFreezeRotation, sizeof(bool), 1, _File);

    MemoryByte += sizeof(BODY_TYPE);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

UINT Rigidbody2D::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fread(&m_bodyType, sizeof(BODY_TYPE), 1, _File);
    fread(&m_bSimulated, sizeof(bool), 1, _File);
    fread(&m_bAutoMass, sizeof(bool), 1, _File);
    fread(&m_mass, sizeof(float), 1, _File);
    fread(&m_linearDrag, sizeof(float), 1, _File);
    fread(&m_angularDrag, sizeof(float), 1, _File);
    fread(&m_gravityScale, sizeof(float), 1, _File);
    fread(&m_bFreezeRotation, sizeof(bool), 1, _File);

    MemoryByte += sizeof(BODY_TYPE);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

} // namespace forest
