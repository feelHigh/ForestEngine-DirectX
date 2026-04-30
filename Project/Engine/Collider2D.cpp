#include "pch.h"
#include "Collider2D.h"

#include "Physics2DMgr.h"

#include <box2d/b2_fixture.h>
#include "Script.h"


namespace forest
{
Collider2D::Collider2D(COMPONENT_TYPE _Type)
    : Component(_Type)
    , m_runtimeFixture(nullptr)
    , m_mtrl(nullptr)
    , m_bTrigger(false)
    , m_offset(Vec2(0.f, 0.f))
    , m_triggerCount(0)
    , m_collisionCount(0)
    , m_prevScale()
    , m_bEnabled(true)
{
}

Collider2D::Collider2D(const Collider2D& origin)
    : Component(origin)
    , m_runtimeFixture(nullptr)
    , m_mtrl(origin.m_mtrl)
    , m_bTrigger(origin.m_bTrigger)
    , m_offset(origin.m_offset)
    , m_triggerCount(0)
    , m_collisionCount(0)
    , m_prevScale()
    , m_bEnabled(origin.m_bEnabled)
{
}

Collider2D::~Collider2D()
{
}

void Collider2D::begin()
{
    m_prevScale = GetTransform()->GetWorldScale();
}

void Collider2D::finaltick()
{
    // fixture is geometry-baked at creation; rebuild when Transform scale changes
    Vec3 TransformWorldScale = GetTransform()->GetTransformWorldScale();
    if ((m_prevScale - TransformWorldScale).Length() > 1e-3f)
    {
        GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
    }

    m_prevScale = TransformWorldScale;

    if (nullptr == m_runtimeFixture)
        return;

    // sync Box2D body pose from Transform
    b2Body* body = ((b2Fixture*)m_runtimeFixture)->GetBody();
    float PPM = Physics2DMgr::GetInst()->GetPPM();
    Vec3 WorldPos = GetTransform()->GetWorldPos();
    body->SetTransform(b2Vec2(WorldPos.x / PPM, WorldPos.y / PPM), GetTransform()->GetWorldRotation().z);
}

void Collider2D::SetMaterial(Ptr<Physics2DMaterial> _Mtrl)
{
    if (m_mtrl == _Mtrl)
        return;

    m_mtrl = _Mtrl;

    if (nullptr != m_runtimeFixture)
    {
        ((b2Fixture*)m_runtimeFixture)->SetFriction(m_mtrl->GetFriction());
        ((b2Fixture*)m_runtimeFixture)->SetRestitution(m_mtrl->GetBounciness());
    }
}

void Collider2D::SetOffset(Vec2 _offset)
{
    if (m_offset == _offset)
        return;

    m_offset = _offset;
    GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

bool Collider2D::IsEnabled()
{
    if (nullptr != GetRigidbody2D())
        return GetRigidbody2D()->IsSimulated();
    else
        return m_bEnabled;
}

void Collider2D::SetEnabled(bool _bEnabled)
{
    if (m_bEnabled == _bEnabled)
        return;

    m_bEnabled = _bEnabled;

    if (nullptr != GetRigidbody2D())
        GetRigidbody2D()->SetSimulated(m_bEnabled);
    else
        GamePlayStatic::Physics2D_Event(GetOwner(), Physics2D_EVENT_TYPE::RESPAWN);
}

bool Collider2D::IsCollision(Vec2 _Point)
{
    if (nullptr == m_runtimeFixture)
        return false;

    float PPM = Physics2DMgr::GetInst()->GetPPM();
    return ((b2Fixture*)m_runtimeFixture)->TestPoint(_Point / PPM);
}

bool Collider2D::RayCast(Vec2 _Origin, Vec2 _Dirction, float _Distance, RaycastHit2D& _Hit)
{
    if (nullptr == m_runtimeFixture)
        return false;

    float PPM = Physics2DMgr::GetInst()->GetPPM();

    _Dirction.Normalize();
    Vec2 p1 = _Origin / PPM;
    Vec2 p2 = (_Origin + _Dirction * _Distance) / PPM;

    b2RayCastInput input = b2RayCastInput();
    input.p1 = p1;
    input.p2 = p2;
    input.maxFraction = 1.f;

    b2RayCastOutput output = b2RayCastOutput();
    if (((b2Fixture*)m_runtimeFixture)->RayCast(&output, input, 0))
    {
        b2Vec2 HitPoint = input.p1 + output.fraction * (input.p2 - input.p1);
        HitPoint *= PPM;

        _Hit.Centroid = _Origin;
        _Hit.Fraction = output.fraction;
        _Hit.Normal = output.normal;
        _Hit.Point = HitPoint;
        _Hit.Distance = (_Hit.Point - _Origin).Length();
        _Hit.pCollisionObj = GetOwner();

        return true;
    }

    return false;
}

void Collider2D::SetTrigger(bool _trigger)
{
    if (m_bTrigger == _trigger)
        return;

    m_bTrigger = _trigger;

    if (nullptr != m_runtimeFixture)
        ((b2Fixture*)m_runtimeFixture)->SetSensor(m_bTrigger);
}

void Collider2D::OnCollisionEnter(Collider2D* _OtherCollider)
{
    ++m_collisionCount;

    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnCollisionEnter(_OtherCollider);
}

void Collider2D::OnCollisionStay(Collider2D* _OtherCollider)
{
    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnCollisionStay(_OtherCollider);
}

void Collider2D::OnCollisionExit(Collider2D* _OtherCollider)
{
    --m_collisionCount;

    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnCollisionExit(_OtherCollider);
}

void Collider2D::OnTriggerEnter(Collider2D* _OtherCollider)
{
    ++m_triggerCount;

    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnTriggerEnter(_OtherCollider);
}

void Collider2D::OnTriggerStay(Collider2D* _OtherCollider)
{
    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnTriggerStay(_OtherCollider);
}

void Collider2D::OnTriggerExit(Collider2D* _OtherCollider)
{
    --m_triggerCount;

    const vector<Script*>& vecScript = GetOwner()->GetScripts();
    for (UINT i = 0; i < vecScript.size(); i++)
        vecScript[i]->OnTriggerExit(_OtherCollider);
}

UINT Collider2D::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += SaveAssetRef(m_mtrl, _File);
    fwrite(&m_offset, sizeof(Vec2), 1, _File);
    fwrite(&m_bTrigger, sizeof(bool), 1, _File);
    fwrite(&m_bEnabled, sizeof(bool), 1, _File);

    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

UINT Collider2D::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += LoadAssetRef(m_mtrl, _File);
    fread(&m_offset, sizeof(Vec2), 1, _File);
    fread(&m_bTrigger, sizeof(bool), 1, _File);
    fread(&m_bEnabled, sizeof(bool), 1, _File);

    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

} // namespace forest
