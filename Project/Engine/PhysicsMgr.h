#pragma once

#include <physx/PxPhysicsAPI.h>
#include <physx/PxSimulationEventCallback.h>


namespace forest
{
class GameObject;
class Collider;

// RayCast
struct RaycastHit
{
    Vec3 Centroid;              // ray origin
    float Distance;             // distance from origin to hit point
    Vec3 Normal;                // surface normal at hit
    Vec3 Point;                 // world-space hit point
    GameObject* pCollisionObj; // object owning the hit collider
};

struct ControllerColliderHit
{
    Collider* Collider;
    class CharacterController* Controller;
    Vec3 MoveDirection;
    float MoveLength;
    Vec3 Normal;
    Vec3 Point;
};

// collision callback
class CollisionCallback : public physx::PxSimulationEventCallback
{
    virtual void onContact(const physx::PxContactPairHeader& pairHeader, const physx::PxContactPair* pairs, physx::PxU32 nbPairs) override;
    virtual void onTrigger(physx::PxTriggerPair* pairs, physx::PxU32 count) override;

    // Not Use
    virtual void onConstraintBreak(physx::PxConstraintInfo* constraints, physx::PxU32 count) override{};
    virtual void onWake(physx::PxActor** actors, physx::PxU32 count) override{};
    virtual void onSleep(physx::PxActor** actors, physx::PxU32 count) override{};
    virtual void onAdvance(const physx::PxRigidBody* const* bodyBuffer, const physx::PxTransform* poseBuffer, const physx::PxU32 count) override{};
};

// character controller hit callback
class ControllerHitCallback : public physx::PxUserControllerHitReport
{
    virtual void onShapeHit(const physx::PxControllerShapeHit& hit) override;

    virtual void onControllerHit(const physx::PxControllersHit& hit) override{};
    virtual void onObstacleHit(const physx::PxControllerObstacleHit& hit) override{};
};

#ifndef PX_RELEASE
    #define PX_RELEASE(x)                                                                                                                            \
        if (x)                                                                                                                                       \
        {                                                                                                                                            \
            x->release();                                                                                                                            \
            x = NULL;                                                                                                                                \
        }

#endif // PX_RELEASE

#ifndef PVD_HOST
    #define PVD_HOST "127.0.0.1"
#endif // PVD_HOST

class PhysicsMgr : public Singleton<PhysicsMgr>
{
    SINGLE(PhysicsMgr);

private:
    // PhysX
    physx::PxDefaultAllocator m_allocator;
    physx::PxDefaultErrorCallback m_errorCallback;
    physx::PxFoundation* m_foundation;
    physx::PxPhysics* m_physics;
    physx::PxDefaultCpuDispatcher* m_dispatcher;
    physx::PxScene* m_scene;
    physx::PxPvd* m_pvd;
    physx::PxControllerManager* m_controllerMgr;

private:
    vector<GameObject*> m_vecPhysicsObj;
    CollisionCallback m_callbackInst;
    ControllerHitCallback m_controllerHitCallback;
    WORD m_matrix[LAYER_MAX];

    float m_accumulator;    // accumulated delta time
    const float m_stepSize; // fixed simulation timestep

    Vec3 m_gravity;
    float m_pPM; // PixelPerMeter

    std::list<std::pair<Collider*, Collider*>> m_listTrigger;

public:
    void tick();

    void OnPhysicsStart();
    void OnPhysicsStop();

public:
    void LayerCheck(UINT _LeftLayer, UINT _RightLayer, bool _bCheck = true);
    void LayerCheck(Level* _CurLevel, const wstring& _LeftLayer, const wstring& _RightLayer);

    void EnableAllLayer();
    void DisableAllLayer();

    WORD GetCollisionLayer(UINT idx) const { return m_matrix[idx]; }
    void SetCollisionLayer(UINT idx, UINT row) { m_matrix[idx] = row; }

    RaycastHit RayCast(Vec3 _Origin, Vec3 _Direction, float _Distance, WORD _LayerMask = 0xFFFF);
    RaycastHit RayCast(Vec3 _Origin, Vec3 _Direction, float _Distance, const vector<wstring>& _LayerNames);

public:
    Vec3 GetGravity() const { return m_gravity; }
    void SetGravity(Vec3 _Gravity) { m_gravity = _Gravity; }

    float GetPPM() const { return m_pPM; }
    void SetPPM(float _PPM) { m_pPM = _PPM; }

private:
    void AddPhysicsObject(GameObject* _GameObject);
    void AddCharacterControllerObject(GameObject* _GameObject);
    void RemovePhysicsObject(GameObject* _GameObject);

    friend class TaskMgr;
    friend class CollisionCallback;
};

} // namespace forest
