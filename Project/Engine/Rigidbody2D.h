#pragma once
#include "Component.h"


namespace forest
{
enum class BODY_TYPE
{
    Dynamic = 0,
    Kinematic,
    Static,
};

enum class ForceMode2D
{
    Force,
    Impulse,
};

class Rigidbody2D : public Component
{
private:
    void* m_runtimeBody;
    BODY_TYPE m_bodyType;
    bool m_bSimulated;
    bool m_bAutoMass;
    float m_mass;
    float m_linearDrag;
    float m_angularDrag;
    float m_gravityScale;
    bool m_bFreezeRotation;

public:
    virtual void finaltick() override;

public:
    void AddForce(Vec2 _Force, ForceMode2D _Mode = ForceMode2D::Force);
    void AddTorque(float _Torque, ForceMode2D _Mode = ForceMode2D::Force);
    Vec2 GetVelocity();
    void SetVelocity(Vec2 _Velocity);

public:
    BODY_TYPE GetBodyType() const { return m_bodyType; }
    void SetBodyType(BODY_TYPE _type);

    bool IsSimulated() const { return m_bSimulated; }
    void SetSimulated(bool _bSimulated);

    bool IsUseAutoMass() const { return m_bAutoMass; }
    void SetAutoMass(bool _Use);

    float GetMass() const { return m_mass; }
    void SetMass(float _Mass);

    float GetLinearDrag() const { return m_linearDrag; }
    void SetLinearDrag(float _Drag);

    float GetAngularDrag() const { return m_angularDrag; }
    void SetAngularDrag(float _Drag);

    float GetGravityScale() const { return m_gravityScale; }
    void SetGravityScale(float _Scale);

    bool IsFreezeRotation() const { return m_bFreezeRotation; }
    void SetFreezeRotation(bool _bFreeze);

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(Rigidbody2D);

public:
    Rigidbody2D();
    Rigidbody2D(const Rigidbody2D& origin);
    virtual ~Rigidbody2D();

    friend class Physics2DMgr;
};

} // namespace forest
