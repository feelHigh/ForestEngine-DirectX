#pragma once
#include "Collider2D.h"


namespace forest
{
class EdgeCollider2D : public Collider2D
{
private:
    float m_edgeRadius;
    Vec2 m_startPoint;
    Vec2 m_endPoint;

    bool m_bUseAdjacentStartPoint;
    bool m_bUseAdjacentEndPoint;
    Vec2 m_adjacentStartPoint;
    Vec2 m_adjacentEndPoint;

public:
    float GetEdgeRadius() const { return m_edgeRadius; }
    void SetEdgeRadius(float _Radius);

    Vec2 GetStartPoint() const { return m_startPoint; }
    void SetStartPoint(Vec2 _Point);

    Vec2 GetEndPoint() const { return m_endPoint; }
    void SetEndPoint(Vec2 _Point);

    bool IsUseAdjacentStartPoint() const { return m_bUseAdjacentStartPoint; }
    void SetUseAdjacentStartPoint(bool _Use);

    bool IsUseAdjacentEndPoint() const { return m_bUseAdjacentEndPoint; }
    void SetUseAdjacentEndPoint(bool _Use);

    Vec2 GetAdjacentStartPoint() const { return m_adjacentStartPoint; }
    void SetAdjacentStartPoint(Vec2 _Point);

    Vec2 GetAdjacentEndPoint() const { return m_adjacentEndPoint; }
    void SetAdjacentEndPoint(Vec2 _Point);

public:
    virtual void begin() override;
    virtual void finaltick() override;

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(EdgeCollider2D);

public:
    EdgeCollider2D();
    virtual ~EdgeCollider2D();

    friend class Physics2DMgr;
};

} // namespace forest
