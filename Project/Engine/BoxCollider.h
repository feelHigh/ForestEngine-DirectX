#pragma once
#include "Collider.h"


namespace forest
{
class BoxCollider : public Collider
{
private:
    Vec3 m_size;

public:
    virtual void begin() override;
    virtual void finaltick() override;

public:
    Vec3 GetSize() const { return m_size; }
    void SetSize(Vec3 _size);

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(BoxCollider);

public:
    BoxCollider();
    virtual ~BoxCollider();

    friend class PhysicsMgr;
};

} // namespace forest
