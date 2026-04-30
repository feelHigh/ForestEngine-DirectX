#pragma once
#include "Component.h"


namespace forest
{
enum class ForceMode
{
    Force,          // continuous force, mass-dependent
    Acceleration,   // continuous acceleration, ignores mass
    Impulse,        // instant impulse, mass-dependent
    VelocityChange, // instant velocity delta, ignores mass
};

enum class CollisionDetection_TYPE
{
    Discrete,
    Continuous,
    ContinuousSpecutive,
};

class Rigidbody : public Component
{
private:
    void* m_runtimeBody;
    float m_mass;
    float m_drag;
    float m_angularDrag;
    bool m_bGravity;
    bool m_bKinematic;
    CollisionDetection_TYPE m_collisionDetectionType;
    bool m_freezePosition[3];
    bool m_freezeRotation[3];

public:
    virtual void finaltick() override;

public:
    void AddForce(Vec3 _Force, ForceMode _Mode = ForceMode::Force);
    void AddTorque(Vec3 _Torque, ForceMode _Mode = ForceMode::Force);

    float GetSpeed();

    Vec3 GetVelocity();
    void SetVelocity(Vec3 _vel);

    Vec3 GetAngularVelocity();
    void SetAngularVelocity(Vec3 _vel);

    Vec3 GetInertiaTensor();
    void SetInertiaTensor(Vec3 _Tensor);

    Vec3 GetLocalCenterOfMass();
    void SetLocalCenterOfMass(Vec3 _Center);

    bool IsSleeping();
    void Sleep();
    void WakeUp();

public:
    float GetMass() const { return m_mass; }
    void SetMass(float _Mass);

    float GetDrag() const { return m_drag; }
    void SetDrag(float _Drag);

    float GetAngularDrag() const { return m_angularDrag; }
    void SetAngularDrag(float _Drag);

    bool IsUseGravity() const { return m_bGravity; }
    void SetUseGravity(bool _bGravity);

    bool IsKinematic() const { return m_bKinematic; }
    void SetKinematic(bool _kinematic);
    CollisionDetection_TYPE GetCollisionDetectionType() { return m_collisionDetectionType; }
    void SetCollisionDetectionType(CollisionDetection_TYPE _ColDet);

    bool IsFreezePosition(AXIS_TYPE _Axis) { return m_freezePosition[(UINT)_Axis]; }
    void SetFreezePosition(AXIS_TYPE _Axis, bool _Freeze);

    bool IsFreezeRotation(AXIS_TYPE _Axis) { return m_freezeRotation[(UINT)_Axis]; }
    void SetFreezeRotation(AXIS_TYPE _Axis, bool _Freeze);

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(Rigidbody);

public:
    Rigidbody();
    Rigidbody(const Rigidbody& origin);
    virtual ~Rigidbody();

    friend class PhysicsMgr;
};

} // namespace forest
