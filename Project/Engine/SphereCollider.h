#pragma once
#include "Collider.h"


namespace forest
{
class SphereCollider : public Collider
{
private:
    float m_radius;

public:
    virtual void begin() override;
    virtual void finaltick() override;

public:
    float GetRadius() const { return m_radius; }
    void SetRadius(float _Radius);

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(SphereCollider);

public:
    SphereCollider();
    virtual ~SphereCollider();

    friend class PhysicsMgr;
};

} // namespace forest
