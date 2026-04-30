#pragma once
#include "Collider2D.h"


namespace forest
{
class CircleCollider2D : public Collider2D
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

    CLONE(CircleCollider2D);

public:
    CircleCollider2D();
    virtual ~CircleCollider2D();

    friend class Physics2DMgr;
};

} // namespace forest
