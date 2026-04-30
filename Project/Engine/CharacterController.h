#pragma once
#include "Collider.h"
#include "PhysicsMgr.h"


namespace forest
{
class CharacterController : public Collider
{
private:
    float m_slopeLimit;
    float m_stepOffset;
    float m_skinWidth;
    float m_minMoveDistance;
    float m_radius;
    float m_height;

private:
    bool m_bGrounded; 

public:
    virtual void begin() override;
    virtual void finaltick() override;

public:
    void Move(Vec3 _Motion);
    bool IsGrounded() const { return m_bGrounded; }

public:
    float GetSlopeLimit() const { return m_slopeLimit; }
    void SetSlopeLimit(float _Limit);

    float GetStepOffset() const { return m_stepOffset; }
    void SetStepOffset(float _Offset);

    float GetSkinWidth() const { return m_skinWidth; }
    void SetSkinWidth(float _Width);

    float GetMinMoveDistance() const { return m_minMoveDistance; }
    void SetMinMoveDistance(float _Dist);

    float GetRadius() const { return m_radius; }
    void SetRadius(float _Radius);

    float GetHeight() const { return m_height; }
    void SetHeight(float _Height);

    Vec3 GetControllerPos();
    Vec3 GetFootPos();

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(CharacterController);

public:
    CharacterController();
    virtual ~CharacterController();

    friend class PhysicsMgr;
};

} // namespace forest
