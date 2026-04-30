#pragma once

#include <box2d/b2_world_callbacks.h>

// Box2D `b2World` is third-party; declared at global scope so the
// `b2World*` member below references the same type as the .cpp's
// `new b2World(...)` (which sees the full definition via the box2d
// header).
class b2World;

// RayCast

namespace forest
{
struct RaycastHit2D
{
    Vec2 Centroid;              // ray origin
    float Distance;             // distance from origin to hit point
    float Fraction;             // fraction along the ray where the hit occurred
    Vec2 Normal;                // surface normal at hit
    Vec2 Point;                 // world-space hit point
    GameObject* pCollisionObj; // object owning the hit collider
};

// collision callback
class Collision2DCallback : public b2ContactListener
{
public:
    virtual void BeginContact(b2Contact* contact) override;
    virtual void EndContact(b2Contact* contact) override;
};

class GameObject;
class Collider2D;

class Physics2DMgr : public Singleton<Physics2DMgr>
{
    SINGLE(Physics2DMgr);

private:
    // Box2D
    b2World* m_physicsWorld;
    Collision2DCallback m_callbackInst;

private:
    vector<GameObject*> m_vecPhysicsObj;

    WORD m_matrix[LAYER_MAX];

    float m_accumulator;
    const float m_stepSize;

    Vec2 m_gravity;
    float m_pPM; // PixelPerMeter

public:
    void tick();

    void OnPhysics2DStart();
    void OnPhysics2DStop();

public:
    void LayerCheck(UINT _LeftLayer, UINT _RightLayer, bool _bCheck = true);
    void LayerCheck(Level* _CurLevel, const wstring& _LeftLayer, const wstring& _RightLayer);

    void EnableAllLayer();
    void DisableAllLayer();

    WORD GetCollisionLayer(UINT idx) const { return m_matrix[idx]; }
    void SetCollisionLayer(UINT idx, UINT row) { m_matrix[idx] = row; }

    GameObject* CollisionCheck(Vec2 _Point);
    RaycastHit2D RayCast(Vec2 _Origin, Vec2 _Direction, float _Distance, WORD _LayerMask = 0xFFFF);
    RaycastHit2D RayCast(Vec2 _Origin, Vec2 _Direction, float _Distance, const vector<wstring>& _LayerNames);

public:
    Vec2 GetGravity() const { return m_gravity; }
    void SetGravity(Vec2 _Gravity) { m_gravity = _Gravity; }

    float GetPPM() const { return m_pPM; }
    void SetPPM(float _PPM) { m_pPM = _PPM; }

private:
    void AddPhysicsObject(GameObject* _GameObject);
    void RemovePhysicsObject(GameObject* _GameObject);

    friend class TaskMgr;
    friend class Rigidbody2D;
};

} // namespace forest
