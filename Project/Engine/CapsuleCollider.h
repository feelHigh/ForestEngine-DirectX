#pragma once
#include "Collider.h"


namespace forest
{
class CapsuleCollider : public Collider
{
private:
    float m_radius;
    float m_height;
    AXIS_TYPE m_direction;

public:
    virtual void begin() override;
    virtual void finaltick() override;

public:
    float GetRadius() const { return m_radius; }
    void SetRadius(float _Radius);

    float GetHeight() const { return m_height; }
    void SetHeight(float _Height);

    AXIS_TYPE GetAxisDirection() const { return m_direction; }
    void SetAxisDirection(AXIS_TYPE _Dir);

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(CapsuleCollider);

public:
    CapsuleCollider();
    virtual ~CapsuleCollider();

    friend class PhysicsMgr;
};

} // namespace forest
