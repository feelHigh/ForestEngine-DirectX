#pragma once
#include "Component.h"


namespace forest
{
class Collider : public Component
{
protected:
    void* m_runtimeShape;
    bool m_bTrigger;
    Ptr<PhysicMaterial> m_mtrl;
    Vec3 m_center;

    // read-only runtime counters
    int m_collisionCount;
    int m_triggerCount;

protected:
    Vec3 m_prevScale;
    bool m_bEnabled;
    Vec3 m_nextCenter; // staged Center, committed after the physics step

public:
    virtual void begin() override;
    virtual void finaltick() override;

public:
    bool IsTrigger() const { return m_bTrigger; }
    void SetTrigger(bool _Trigger);

    Ptr<PhysicMaterial> GetMaterial() const { return m_mtrl; }
    void SetMaterial(Ptr<PhysicMaterial> _Mtrl);

    Vec3 GetCenter() const { return m_center; }
    void SetCenter(Vec3 _Center);

public:
    bool IsEnabled() const { return m_bEnabled; };
    void SetEnabled(bool _bEnabled);

private:
    void OnCollisionEnter(Collider* _OtherCollider);
    void OnCollisionStay(Collider* _OtherCollider);
    void OnCollisionExit(Collider* _OtherCollider);

    void OnTriggerEnter(Collider* _OtherCollider);
    void OnTriggerStay(Collider* _OtherCollider);
    void OnTriggerExit(Collider* _OtherCollider);

    void OnControllerColliderHit(struct ControllerColliderHit Hit);

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    virtual Collider* Clone() = 0;

public:
    Collider(COMPONENT_TYPE _Type);
    Collider(const Collider& origin);
    virtual ~Collider();

    friend class PhysicsMgr;
    friend class CollisionCallback;
    friend class ControllerHitCallback;
};

} // namespace forest
