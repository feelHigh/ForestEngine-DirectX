#pragma once
#include "Component.h"
#include "Physics2DMgr.h"


namespace forest
{
class Collider2D : public Component
{
protected:
    void* m_runtimeFixture;

    Ptr<Physics2DMaterial> m_mtrl;
    bool m_bTrigger;
    Vec2 m_offset;

    int m_collisionCount;
    int m_triggerCount;

protected:
    Vec3 m_prevScale;
    bool m_bEnabled; // ignored when a Rigidbody2D is attached (delegates to its simulated state)

public:
    virtual void begin() override;
    virtual void finaltick() override;

public:
    Ptr<Physics2DMaterial> GetMaterial() const { return m_mtrl; }
    void SetMaterial(Ptr<Physics2DMaterial> _Mtrl);

    bool IsTrigger() const { return m_bTrigger; }
    void SetTrigger(bool _trigger);

    Vec2 GetOffset() const { return m_offset; }
    void SetOffset(Vec2 _offset);

public:
    bool IsEnabled();
    void SetEnabled(bool _bEnabled);

public:
    bool IsCollision(Vec2 _Point);
    bool RayCast(Vec2 _Origin, Vec2 _Dirction, float _Distance, RaycastHit2D& _Hit);

private:
    void OnCollisionEnter(Collider2D* _OtherCollider);
    void OnCollisionStay(Collider2D* _OtherCollider);
    void OnCollisionExit(Collider2D* _OtherCollider);

    void OnTriggerEnter(Collider2D* _OtherCollider);
    void OnTriggerStay(Collider2D* _OtherCollider);
    void OnTriggerExit(Collider2D* _OtherCollider);

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    virtual Collider2D* Clone() = 0;

public:
    Collider2D(COMPONENT_TYPE _Type);
    Collider2D(const Collider2D& origin);
    virtual ~Collider2D();

    friend class Physics2DMgr;
    friend class Collision2DCallback;
};

} // namespace forest
