#pragma once
#include "Collider2D.h"


namespace forest
{
class PolygonCollider2D : public Collider2D
{
private:
    vector<Vec2> m_points; // CCW convex polygon, up to 8 vertices (Box2D limit)

public:
    void AddPoint(Vec2 _Point = Vec2());
    const vector<Vec2>& GetPoints() const { return m_points; }
    void SetPoint(int _Idx, Vec2 _Point);
    void PointReSize(int _size);

public:
    virtual void begin() override;
    virtual void finaltick() override;

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(PolygonCollider2D);

public:
    PolygonCollider2D();
    virtual ~PolygonCollider2D();

    friend class Physics2DMgr;
};

} // namespace forest
