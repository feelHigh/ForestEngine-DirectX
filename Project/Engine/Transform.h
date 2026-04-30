#pragma once
#include "Component.h"


namespace forest
{
class Transform : public Component
{
private:
    Vec3 m_localPos;
    Vec3 m_localRotation;
    Quat m_localQuaternion;
    Vec3 m_localScale;

    Vec3 m_worldPos;
    Vec3 m_worldRotation;
    Quat m_worldQuaternion;
    Vec3 m_worldScale;

    Vec3 m_arrLocalDir[3]; // Right, Up, Front
    Vec3 m_arrWorldDir[3]; // Right, Up, Front

    Matrix m_matPrevWorld;
    Matrix m_matWorld;
    Matrix m_matWorldInv;

    MOBILITY_TYPE m_mobility;
    bool m_bAbsolute;

    Matrix m_matTransformation;

public:
    virtual void finaltick() override;
    virtual void UpdateData() override;

public:
    void SetDirection(Vec3 _Forward, Vec3 _Up = Vec3(0.f, 1.f, 0.f));
    void Slerp(Vec3 _TowardDir, float _t);

public:
    Vec3 GetLocalPos() const { return m_localPos; }
    void SetLocalPos(Vec3 _Pos) { m_localPos = _Pos; }
    Vec3 GetWorldPos() const { return m_worldPos; }
    void SetWorldPos(Vec3 _Pos);

    Vec3 GetLocalRotation() const { return m_localRotation; }
    void SetLocalRotation(Vec3 _Radian);
    void SetLocalRotation(Quat _Quaternion) { SetLocalRotation(QuaternionToEulerAngles(_Quaternion)); };

    Vec3 GetWorldRotation() const { return m_worldRotation; }
    void SetWorldRotation(Vec3 _Radian);
    void SetWorldRotation(Quat _Quaternion) { SetWorldRotation(QuaternionToEulerAngles(_Quaternion)); };

    Quat GetLocalQuaternion() const { return m_localQuaternion; }
    Quat GetWorldQuaternion() const { return m_worldQuaternion; }

    Vec3 GetLocalScale() const { return m_localScale; }
    void SetLocalScale(Vec3 _Scale) { m_localScale = _Scale; }
    Vec3 GetWorldScale() const { return m_worldScale; }
    void SetWorldScale(Vec3 _Scale);
    Vec3 GetTransformWorldScale() const;

    float GetWorldRatio() const { return (m_worldScale.x + m_worldScale.y + m_worldScale.z) / 3.f; };

    Vec3 GetLocalDir(DIR_TYPE _type) const { return m_arrLocalDir[(UINT)_type]; }
    Vec3 GetWorldDir(DIR_TYPE _type) const { return m_arrWorldDir[(UINT)_type]; }

    const Matrix& GetWorldMat() const { return m_matWorld; }
    const Matrix& GetPrevWorldMat() const { return m_matPrevWorld; }
    const Matrix& GetWorldInvMat() const { return m_matWorldInv; }
    void SetWorldMat(const Matrix _matWorld) { m_matWorld = _matWorld; }

    MOBILITY_TYPE GetMobilityType() const { return m_mobility; }
    void SetMobilityType(MOBILITY_TYPE _Type) { m_mobility = _Type; }

    bool IsAbsolute() const { return m_bAbsolute; }
    void SetAbsolute(bool _bAbsolute) { m_bAbsolute = _bAbsolute; }

    const Matrix& GetTransformationMat() const { return m_matTransformation; }

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(Transform)
public:
    Transform();
    Transform(const Transform& origin);
    virtual ~Transform();
};

} // namespace forest
