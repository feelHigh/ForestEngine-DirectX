#pragma once
#pragma once
#include "Collider2D.h"


namespace forest
{
class BoxCollider2D : public Collider2D
{
private:
    Vec2 m_size;
    
public:
    virtual void begin() override;
    virtual void finaltick() override;

public:
    Vec2 GetSize() const { return m_size; }
    void SetSize(Vec2 _size);

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(BoxCollider2D);

public:
    BoxCollider2D();
    virtual ~BoxCollider2D();

    friend class Physics2DMgr;
};

} // namespace forest
