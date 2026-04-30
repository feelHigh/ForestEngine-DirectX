#include "pch.h"
#include "Physics2DMgr.h"
#include "LevelMgr.h"
#include "TimeMgr.h"

#include "Level.h"
#include "GameObject.h"
#include "components.h"

#include <box2d/b2_world.h>
#include <box2d/b2_body.h>
#include <box2d/b2_fixture.h>
#include <box2d/b2_polygon_shape.h>
#include <box2d/b2_circle_shape.h>
#include <box2d/b2_edge_shape.h>

#include <box2d/b2_contact.h>


namespace forest
{
void Collision2DCallback::BeginContact(b2Contact* contact)
{
    Collider2D* pColliderA = (Collider2D*)contact->GetFixtureA()->GetUserData().pointer;
    Collider2D* pColliderB = (Collider2D*)contact->GetFixtureB()->GetUserData().pointer;

    if (pColliderA->IsTrigger() || pColliderB->IsTrigger())
    {
        pColliderA->OnTriggerEnter(pColliderB);
        pColliderB->OnTriggerEnter(pColliderA);
    }
    else
    {
        pColliderA->OnCollisionEnter(pColliderB);
        pColliderB->OnCollisionEnter(pColliderA);
    }
}

void Collision2DCallback::EndContact(b2Contact* contact)
{
    Collider2D* pColliderA = (Collider2D*)contact->GetFixtureA()->GetUserData().pointer;
    Collider2D* pColliderB = (Collider2D*)contact->GetFixtureB()->GetUserData().pointer;

    if (pColliderA->IsTrigger() || pColliderB->IsTrigger())
    {
        pColliderA->OnTriggerExit(pColliderB);
        pColliderB->OnTriggerExit(pColliderA);
    }
    else
    {
        pColliderA->OnCollisionExit(pColliderB);
        pColliderB->OnCollisionExit(pColliderA);
    }
}

static b2BodyType Rigidbody2DTypeTob2BodyType(BODY_TYPE bodyType)
{
    switch (bodyType)
    {
    case BODY_TYPE::Dynamic:
        return b2_dynamicBody;
    case BODY_TYPE::Kinematic:
        return b2_kinematicBody;
    case BODY_TYPE::Static:
        return b2_staticBody;
    }

    LOG(Error, "Unknown body type");
    return b2_dynamicBody;
}

Physics2DMgr::Physics2DMgr()
    : m_physicsWorld(nullptr)
    , m_callbackInst()
    , m_vecPhysicsObj{}
    , m_matrix{}
    , m_accumulator(0.f)
    , m_stepSize(0.01666f) // 1.f / 60.f
    , m_gravity(Vec2(0.f, -9.8f))
    , m_pPM(1.f)
{
    EnableAllLayer();
}

Physics2DMgr::~Physics2DMgr()
{
    if (nullptr != m_physicsWorld)
    {
        delete m_physicsWorld;
        m_physicsWorld = nullptr;
    }
}

void Physics2DMgr::tick()
{
    if (nullptr == m_physicsWorld || m_vecPhysicsObj.empty())
        return;

    // fixed-timestep accumulator for stable simulation
    m_accumulator += DT;
    while (m_accumulator < m_stepSize)
    {
        m_accumulator -= m_stepSize;

        const int32_t velocityIterations = 6; // velocity constraint solver iterations
        const int32_t positionIterations = 2; // position constraint solver iterations

        m_physicsWorld->Step(m_stepSize, velocityIterations, positionIterations);

        // dispatch Stay events for contacts that persisted across the step
        b2Contact* contact = m_physicsWorld->GetContactList();
        while (contact)
        {
            Collider2D* pColliderA = (Collider2D*)contact->GetFixtureA()->GetUserData().pointer;
            Collider2D* pColliderB = (Collider2D*)contact->GetFixtureB()->GetUserData().pointer;

            if (pColliderA->IsTrigger() || pColliderB->IsTrigger())
            {
                if (pColliderA->m_triggerCount > 0)
                    pColliderA->OnTriggerStay(pColliderB);
                if (pColliderB->m_triggerCount > 0)
                    pColliderB->OnTriggerStay(pColliderA);
            }
            else
            {
                if (pColliderA->m_collisionCount > 0)
                    pColliderA->OnCollisionStay(pColliderB);
                if (pColliderB->m_collisionCount > 0)
                    pColliderB->OnCollisionStay(pColliderA);
            }

            contact = contact->GetNext();
        }

        // write simulated body poses back to game-object Transforms
        for (UINT i = 0; i < m_vecPhysicsObj.size(); i++)
        {
            Rigidbody2D* rb2d = m_vecPhysicsObj[i]->GetRigidbody2D();
            if (nullptr == rb2d)
                continue;

            Transform* pTr = m_vecPhysicsObj[i]->GetTransform();

            b2Body* body = (b2Body*)rb2d->m_runtimeBody;
            const auto& position = body->GetPosition();
            Vec3 pos = pTr->GetLocalPos();
            Vec3 rot = pTr->GetLocalRotation();

            pos.x += (position.x * m_pPM) - pTr->GetWorldPos().x;
            pos.y += (position.y * m_pPM) - pTr->GetWorldPos().y;

            rot.z += body->GetAngle() - pTr->GetWorldRotation().z;

            pTr->SetLocalPos(pos);
            pTr->SetLocalRotation(rot);
        }
    }
}

void Physics2DMgr::OnPhysics2DStart()
{
    m_physicsWorld = new b2World(m_gravity);
    m_physicsWorld->SetContactListener(&m_callbackInst);

    // walk the level hierarchy and register every object with the b2World
    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();
    for (UINT i = 0; i < LAYER_MAX; i++)
    {
        const vector<GameObject*>& vecParentObj = pCurLevel->GetLayer(i)->GetParentObjects();

        for (const auto& ParentObj : vecParentObj)
        {
            list<GameObject*> queue;
            queue.push_back(ParentObj);

            while (!queue.empty())
            {
                GameObject* pObject = queue.front();
                queue.pop_front();

                const vector<GameObject*>& vecChildObj = pObject->GetChildObject();

                for (size_t i = 0; i < vecChildObj.size(); ++i)
                {
                    queue.push_back(vecChildObj[i]);
                }

                AddPhysicsObject(pObject);
            }
        }
    }
}

void Physics2DMgr::OnPhysics2DStop()
{
    // clear runtime handles cached on components (Box2D world torn down)
    for (size_t i = 0; i < m_vecPhysicsObj.size(); i++)
    {
        Rigidbody2D* rb2d = m_vecPhysicsObj[i]->GetRigidbody2D();
        BoxCollider2D* bc2d = m_vecPhysicsObj[i]->GetBoxCollider2D();
        CircleCollider2D* cc2d = m_vecPhysicsObj[i]->GetCircleCollider2D();
        PolygonCollider2D* pc2d = m_vecPhysicsObj[i]->GetPolygonCollider2D();
        EdgeCollider2D* ec2d = m_vecPhysicsObj[i]->GetEdgeCollider2D();

        if (nullptr != rb2d)
            rb2d->m_runtimeBody = nullptr;
        if (nullptr != bc2d)
            bc2d->m_runtimeFixture = nullptr;
        if (nullptr != cc2d)
            cc2d->m_runtimeFixture = nullptr;
        if (nullptr != pc2d)
            pc2d->m_runtimeFixture = nullptr;
        if (nullptr != ec2d)
            ec2d->m_runtimeFixture = nullptr;
    }

    if (nullptr != m_physicsWorld)
    {
        delete m_physicsWorld;
        m_physicsWorld = nullptr;
    }

    m_vecPhysicsObj.clear();
}

void Physics2DMgr::AddPhysicsObject(GameObject* _GameObject)
{
    if (nullptr == m_physicsWorld || nullptr == _GameObject || !_GameObject->IsActive() || _GameObject->IsDead())
        return;

    Transform* pTr = _GameObject->GetTransform();
    Rigidbody2D* rb2d = _GameObject->GetRigidbody2D();
    BoxCollider2D* bc2d = _GameObject->GetBoxCollider2D();
    CircleCollider2D* cc2d = _GameObject->GetCircleCollider2D();
    PolygonCollider2D* pc2d = _GameObject->GetPolygonCollider2D();
    EdgeCollider2D* ec2d = _GameObject->GetEdgeCollider2D();

    if (nullptr == rb2d && nullptr == bc2d && nullptr == cc2d && nullptr == pc2d && nullptr == ec2d)
        return;

    b2BodyDef bodyDef;
    bodyDef.position.Set(pTr->GetWorldPos().x / m_pPM, pTr->GetWorldPos().y / m_pPM);
    bodyDef.angle = pTr->GetWorldRotation().z;
    b2Body* body = nullptr;

    // Rigidbody 2D
    if (nullptr != rb2d)
    {
        bodyDef.type = Rigidbody2DTypeTob2BodyType(rb2d->m_bodyType);
        bodyDef.linearDamping = rb2d->m_linearDrag;
        bodyDef.angularDamping = rb2d->m_angularDrag;
        bodyDef.gravityScale = rb2d->m_gravityScale;
        bodyDef.enabled = rb2d->m_bSimulated;
        bodyDef.allowSleep = false; // Sleep Mode Disable

        body = m_physicsWorld->CreateBody(&bodyDef);
        rb2d->m_runtimeBody = body;

        body->SetFixedRotation(rb2d->m_bFreezeRotation);
    }
    else
    {
        body = m_physicsWorld->CreateBody(&bodyDef);
    }

    // Box Collider 2D
    if (nullptr != bc2d)
    {
        Vec3 scale = pTr->GetWorldScale();
        b2PolygonShape boxShape;
        boxShape.SetAsBox(bc2d->m_size.x * scale.x / m_pPM, bc2d->m_size.y * scale.y / m_pPM, bc2d->m_offset * Vec2(scale.x, scale.y) / m_pPM, 0.f);

        b2FixtureDef fixtureDef;
        fixtureDef.shape = &boxShape;
        fixtureDef.userData.pointer = reinterpret_cast<uintptr_t>(bc2d);
        Ptr<Physics2DMaterial> Mtrl = bc2d->GetMaterial();
        if (nullptr != Mtrl)
        {
            fixtureDef.friction = Mtrl->m_friction;
            fixtureDef.restitution = Mtrl->m_bounciness;
        }
        fixtureDef.density = 1.f;
        fixtureDef.isSensor = nullptr == rb2d ? true : bc2d->m_bTrigger;

        fixtureDef.filter.categoryBits = (1 << _GameObject->GetLayerIdx());
        fixtureDef.filter.maskBits = m_matrix[_GameObject->GetLayerIdx()];

        bc2d->m_runtimeFixture = body->CreateFixture(&fixtureDef);
        body->SetEnabled(bc2d->IsEnabled());
    }

    // Circle Collider 2D
    if (nullptr != cc2d)
    {
        Vec3 scale = pTr->GetWorldScale();
        b2CircleShape circleShape;
        circleShape.m_p.Set(cc2d->m_offset.x * scale.x / m_pPM, cc2d->m_offset.y * scale.y / m_pPM);
        circleShape.m_radius = scale.x * cc2d->m_radius / m_pPM;

        b2FixtureDef fixtureDef;
        fixtureDef.shape = &circleShape;
        fixtureDef.userData.pointer = reinterpret_cast<uintptr_t>(cc2d);
        Ptr<Physics2DMaterial> Mtrl = cc2d->GetMaterial();
        if (nullptr != Mtrl)
        {
            fixtureDef.friction = Mtrl->m_friction;
            fixtureDef.restitution = Mtrl->m_bounciness;
        }
        fixtureDef.density = 1.f;
        fixtureDef.isSensor = nullptr == rb2d ? true : cc2d->m_bTrigger;

        fixtureDef.filter.categoryBits = (1 << _GameObject->GetLayerIdx());
        fixtureDef.filter.maskBits = m_matrix[_GameObject->GetLayerIdx()];

        cc2d->m_runtimeFixture = body->CreateFixture(&fixtureDef);
        body->SetEnabled(cc2d->IsEnabled());
    }

    // Polygon Collider 2D
    if (nullptr != pc2d)
    {
        const vector<Vec2>& Points = pc2d->GetPoints();
        vector<b2Vec2> vertices;
        vertices.resize(Points.size());

        for (size_t i = 0; i < vertices.size(); i++)
        {
            vertices[i].x = (Points[i].x + pc2d->m_offset.x) * pTr->GetWorldScale().x / m_pPM;
            vertices[i].y = (Points[i].y + pc2d->m_offset.y) * pTr->GetWorldScale().y / m_pPM;
        }

        b2PolygonShape PolygonShape;
        PolygonShape.Set(vertices.data(), (int)vertices.size());

        // only create when polygon validates
        if (PolygonShape.Validate())
        {
            b2FixtureDef fixtureDef;
            fixtureDef.shape = &PolygonShape;
            fixtureDef.userData.pointer = reinterpret_cast<uintptr_t>(pc2d);
            Ptr<Physics2DMaterial> Mtrl = pc2d->GetMaterial();
            if (nullptr != Mtrl)
            {
                fixtureDef.friction = Mtrl->m_friction;
                fixtureDef.restitution = Mtrl->m_bounciness;
            }
            fixtureDef.density = 1.f;
            fixtureDef.isSensor = nullptr == rb2d ? true : pc2d->m_bTrigger;

            fixtureDef.filter.categoryBits = (1 << _GameObject->GetLayerIdx());
            fixtureDef.filter.maskBits = m_matrix[_GameObject->GetLayerIdx()];

            pc2d->m_runtimeFixture = body->CreateFixture(&fixtureDef);
            body->SetEnabled(pc2d->IsEnabled());
        }
    }

    // Edge Collider 2D
    if (nullptr != ec2d)
    {
        Vec2 Scale = Vec2(pTr->GetWorldScale().x, pTr->GetWorldScale().y);
        b2EdgeShape EdgeShape;
        EdgeShape.m_radius = ec2d->GetEdgeRadius();
        EdgeShape.m_vertex1 = (ec2d->GetStartPoint() + ec2d->m_offset) * Scale / m_pPM;
        EdgeShape.m_vertex2 = (ec2d->GetEndPoint() + ec2d->m_offset) * Scale / m_pPM;

        if (ec2d->IsUseAdjacentStartPoint())
        {
            EdgeShape.m_vertex0 = (ec2d->GetAdjacentStartPoint() + ec2d->m_offset) * Scale / m_pPM;
            EdgeShape.m_oneSided = true;
        }

        if (ec2d->IsUseAdjacentEndPoint())
        {
            EdgeShape.m_vertex3 = (ec2d->GetAdjacentEndPoint() + ec2d->m_offset) * Scale / m_pPM;
            EdgeShape.m_oneSided = true;
        }

        b2FixtureDef fixtureDef;
        fixtureDef.shape = &EdgeShape;
        fixtureDef.userData.pointer = reinterpret_cast<uintptr_t>(ec2d);
        Ptr<Physics2DMaterial> Mtrl = ec2d->GetMaterial();
        if (nullptr != Mtrl)
        {
            fixtureDef.friction = Mtrl->m_friction;
            fixtureDef.restitution = Mtrl->m_bounciness;
        }
        fixtureDef.density = 1.f;
        fixtureDef.isSensor = nullptr == rb2d ? true : ec2d->m_bTrigger;

        fixtureDef.filter.categoryBits = (1 << _GameObject->GetLayerIdx());
        fixtureDef.filter.maskBits = m_matrix[_GameObject->GetLayerIdx()];

        ec2d->m_runtimeFixture = body->CreateFixture(&fixtureDef);
        body->SetEnabled(ec2d->IsEnabled());
    }

    // override auto mass if user supplied a value
    if (nullptr != rb2d)
    {
        if (!rb2d->m_bAutoMass)
        {
            b2MassData MassData = b2MassData();
            MassData.mass = rb2d->m_mass;
            body->SetMassData(&MassData);
        }

        body->SetEnabled(rb2d->m_bSimulated);
    }

    m_vecPhysicsObj.push_back(_GameObject);
}

void Physics2DMgr::RemovePhysicsObject(GameObject* _GameObject)
{
    if (nullptr == m_physicsWorld)
        return;

    for (UINT i = 0; i < m_vecPhysicsObj.size(); i++)
    {
        if (m_vecPhysicsObj[i] != _GameObject)
            continue;

        Rigidbody2D* rb2d = _GameObject->GetRigidbody2D();
        BoxCollider2D* bc2d = _GameObject->GetBoxCollider2D();
        CircleCollider2D* cc2d = _GameObject->GetCircleCollider2D();
        PolygonCollider2D* pc2d = _GameObject->GetPolygonCollider2D();
        EdgeCollider2D* ec2d = _GameObject->GetEdgeCollider2D();

        b2Body* body = nullptr;

        if (nullptr != rb2d)
            body = (b2Body*)rb2d->m_runtimeBody;
        else if (nullptr != bc2d && nullptr != bc2d->m_runtimeFixture)
            body = ((b2Fixture*)bc2d->m_runtimeFixture)->GetBody();
        else if (nullptr != cc2d && nullptr != cc2d->m_runtimeFixture)
            body = ((b2Fixture*)cc2d->m_runtimeFixture)->GetBody();
        else if (nullptr != pc2d && nullptr != pc2d->m_runtimeFixture)
            body = ((b2Fixture*)pc2d->m_runtimeFixture)->GetBody();
        else if (nullptr != ec2d && nullptr != ec2d->m_runtimeFixture)
            body = ((b2Fixture*)ec2d->m_runtimeFixture)->GetBody();

        if (nullptr != body)
        {
            m_physicsWorld->DestroyBody(body);
        }

        m_vecPhysicsObj.erase(m_vecPhysicsObj.begin() + i);

        if (nullptr != rb2d)
            rb2d->m_runtimeBody = nullptr;
        if (nullptr != bc2d)
            bc2d->m_runtimeFixture = nullptr;
        if (nullptr != cc2d)
            cc2d->m_runtimeFixture = nullptr;
        if (nullptr != pc2d)
            pc2d->m_runtimeFixture = nullptr;
        if (nullptr != ec2d)
            ec2d->m_runtimeFixture = nullptr;

        break;
    }
}

void Physics2DMgr::LayerCheck(UINT _LeftLayer, UINT _RightLayer, bool _bCheck)
{
    UINT iRow = (UINT)_LeftLayer;
    UINT iCol = (UINT)_RightLayer;

    if (_bCheck)
    {
        m_matrix[iRow] |= (1 << iCol);
        m_matrix[iCol] |= (1 << iRow);
    }
    else
    {
        m_matrix[iRow] &= ~(1 << iCol);
        m_matrix[iCol] &= ~(1 << iRow);
    }
}

void Physics2DMgr::LayerCheck(Level* _CurLevel, const wstring& _LeftLayer, const wstring& _RightLayer)
{
    Layer* pLeftLayer = _CurLevel->GetLayer(_LeftLayer);
    Layer* pRightLayer = _CurLevel->GetLayer(_RightLayer);

    // bail if either layer name is unknown
    if (nullptr == pLeftLayer || nullptr == pRightLayer)
    {
        assert(nullptr);
        return;
    }

    LayerCheck(pLeftLayer->GetLayerIdx(), pRightLayer->GetLayerIdx());
}

void Physics2DMgr::EnableAllLayer()
{
    for (int i = 0; i < LAYER_MAX; ++i)
    {
        m_matrix[i] = 0xFFFF;
    }
}

void Physics2DMgr::DisableAllLayer()
{
    for (int i = 0; i < LAYER_MAX; ++i)
    {
        m_matrix[i] = 0;
    }
}

GameObject* Physics2DMgr::CollisionCheck(Vec2 _Point)
{
    bool IsRunning = nullptr != m_physicsWorld;
    GameObject* pCollisionObj = nullptr;

    if (!IsRunning)
        OnPhysics2DStart();

    for (UINT i = 0; i < m_vecPhysicsObj.size(); i++)
    {
        BoxCollider2D* bc2d = m_vecPhysicsObj[i]->GetBoxCollider2D();
        CircleCollider2D* cc2d = m_vecPhysicsObj[i]->GetCircleCollider2D();
        PolygonCollider2D* pc2d = m_vecPhysicsObj[i]->GetPolygonCollider2D();
        EdgeCollider2D* ec2d = m_vecPhysicsObj[i]->GetEdgeCollider2D();

        b2Fixture* fixture = nullptr;

        if (nullptr != bc2d && bc2d->IsCollision(_Point))
        {
            pCollisionObj = m_vecPhysicsObj[i];
            break;
        }

        if (nullptr != cc2d && cc2d->IsCollision(_Point))
        {
            pCollisionObj = m_vecPhysicsObj[i];
            break;
        }

        if (nullptr != pc2d && pc2d->IsCollision(_Point))
        {
            pCollisionObj = m_vecPhysicsObj[i];
            break;
        }

        if (nullptr != ec2d && ec2d->IsCollision(_Point))
        {
            pCollisionObj = m_vecPhysicsObj[i];
            break;
        }
    }

    if (!IsRunning)
        OnPhysics2DStop();

    return pCollisionObj;
}

RaycastHit2D Physics2DMgr::RayCast(Vec2 _Origin, Vec2 _Direction, float _Distance, WORD _LayerMask)
{
    RaycastHit2D Hit;
    Hit.Centroid = _Origin;
    Hit.Distance = 0.f;
    Hit.Fraction = 1.f;
    Hit.Normal = Vec2();
    Hit.Point = Vec2();
    Hit.pCollisionObj = nullptr;

    bool IsRunning = nullptr != m_physicsWorld;
    if (!IsRunning)
        OnPhysics2DStart();

    for (UINT i = 0; i < m_vecPhysicsObj.size(); i++)
    {
        // skip objects whose layer is not in the query mask
        if (!(_LayerMask & (1 << m_vecPhysicsObj[i]->GetLayerIdx())))
            continue;

        BoxCollider2D* bc2d = m_vecPhysicsObj[i]->GetBoxCollider2D();
        CircleCollider2D* cc2d = m_vecPhysicsObj[i]->GetCircleCollider2D();
        PolygonCollider2D* pc2d = m_vecPhysicsObj[i]->GetPolygonCollider2D();
        EdgeCollider2D* ec2d = m_vecPhysicsObj[i]->GetEdgeCollider2D();

        b2Fixture* fixture = nullptr;

        if (nullptr != bc2d && bc2d->RayCast(_Origin, _Direction, _Distance, Hit))
            break;

        if (nullptr != cc2d && cc2d->RayCast(_Origin, _Direction, _Distance, Hit))
            break;

        if (nullptr != pc2d && pc2d->RayCast(_Origin, _Direction, _Distance, Hit))
            break;

        if (nullptr != ec2d && ec2d->RayCast(_Origin, _Direction, _Distance, Hit))
            break;
    }

    if (!IsRunning)
        OnPhysics2DStop();

    return Hit;
}

RaycastHit2D Physics2DMgr::RayCast(Vec2 _Origin, Vec2 _Direction, float _Distance, const vector<wstring>& _LayerNames)
{
    WORD LayerMask = 0;

    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();

    for (const wstring& LayerName : _LayerNames)
    {
        Layer* pCurLayer = pCurLevel->GetLayer(LayerName);

        // skip unknown layer names
        if (nullptr == pCurLayer)
            continue;

        int LayerIdx = pCurLayer->GetLayerIdx();
        LayerMask |= (1 << LayerIdx);
    }

    if (0 == LayerMask)
        return RaycastHit2D();

    return RayCast(_Origin, _Direction, _Distance, LayerMask);
}
} // namespace forest
