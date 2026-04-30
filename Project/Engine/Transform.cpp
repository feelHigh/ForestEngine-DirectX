#include "pch.h"
#include "Transform.h"

#include "Device.h"
#include "ConstBuffer.h"

#include "Animator.h"


namespace forest
{
Transform::Transform()
    : Component(COMPONENT_TYPE::TRANSFORM)
    , m_localPos(Vec3())
    , m_localRotation(Vec3())
    , m_localQuaternion()
    , m_localScale(Vec3(1.f, 1.f, 1.f))
    , m_worldPos(m_localPos)
    , m_worldRotation(m_localRotation)
    , m_worldQuaternion(m_localQuaternion)
    , m_worldScale(m_localScale)
    , m_arrLocalDir{}
    , m_arrWorldDir{}
    , m_matPrevWorld()
    , m_matWorld()
    , m_matWorldInv()
    , m_mobility(MOBILITY_TYPE::MOVABLE)
    , m_bAbsolute(true)
    , m_matTransformation()
{
}

Transform::Transform(const Transform& origin)
    : Component(origin)
    , m_localPos(origin.m_localPos)
    , m_localRotation(origin.m_localRotation)
    , m_localQuaternion(origin.m_localQuaternion)
    , m_localScale(origin.m_localScale)
    , m_worldPos(origin.m_worldPos)
    , m_worldRotation(origin.m_worldRotation)
    , m_worldQuaternion(origin.m_worldQuaternion)
    , m_worldScale(origin.m_worldScale)
    , m_arrLocalDir{origin.m_arrLocalDir[0], origin.m_arrLocalDir[1], origin.m_arrLocalDir[2]}
    , m_arrWorldDir{origin.m_arrWorldDir[0], origin.m_arrWorldDir[1], origin.m_arrWorldDir[2]}
    , m_matPrevWorld()
    , m_matWorld()
    , m_matWorldInv()
    , m_mobility(origin.m_mobility)
    , m_bAbsolute(origin.m_bAbsolute)
    , m_matTransformation()
{
}

Transform::~Transform()
{
}

void Transform::finaltick()
{
    m_matPrevWorld = m_matWorld;

    Matrix matScale = XMMatrixScaling(m_localScale.x, m_localScale.y, m_localScale.z);

    Matrix matRot = Matrix::CreateFromAxisAngle(Vec3(1.f, 0.f, 0.f), m_localRotation.x) *
                    Matrix::CreateFromAxisAngle(Vec3(0.f, 1.f, 0.f), m_localRotation.y) *
                    Matrix::CreateFromAxisAngle(Vec3(0.f, 0.f, 1.f), m_localRotation.z);

    m_localQuaternion = Quat::CreateFromRotationMatrix(matRot);

    Matrix matTranslation = XMMatrixTranslation(m_localPos.x, m_localPos.y, m_localPos.z);

    m_matWorld = matScale * matRot * matTranslation;

    // Recompute basis directions from the world matrix
    static const Vec3 BasisVector[3] = {Vec3(1.f, 0.f, 0.f), Vec3(0.f, 1.f, 0.f), Vec3(0.f, 0.f, 1.f)};

    // Use TransformNormal (w=0) so translation does not affect direction
    // XMVector3TransformCoord  - extends w to 1
    // XMVector3TransformNormal - extends w to 0
    // mul(float4(_in.vPos, 1 or 0), g_matWorld);
    for (int i = 0; i < 3; ++i)
    {
        // m_matWorld may carry scale, so renormalize to unit length
        m_arrLocalDir[i] = XMVector3TransformNormal(BasisVector[i], m_matWorld);
        m_arrWorldDir[i] = m_arrLocalDir[i].Normalize();
    }

    // Has a parent
    GameObject* pParent = GetOwner()->GetParent();
    if (nullptr != pParent)
    {
        // Bone Socket Matrix
        Matrix SocketMat = XMMatrixIdentity();
        Matrix BoneTransformMat = XMMatrixIdentity();

        const tBoneSocket* pBoneSocket = GetOwner()->GetBoneSocket();
        if (nullptr != pBoneSocket && nullptr != pParent->GetAnimator() && pParent->GetAnimator()->IsValid())
        {
            SocketMat = pBoneSocket->matSocket;
            BoneTransformMat = pParent->GetAnimator()->GetBoneTransformMat(pBoneSocket->BoneIndex);
        }

        // Parent Matrix = Socket Matrix * Bone Transform Matrix * Parent World
        m_matTransformation = SocketMat * BoneTransformMat * pParent->GetTransform()->GetWorldMat();

        if (m_bAbsolute)
        {
            Vec3 Translation, Rotation, Scale;
            ImGuizmo::DecomposeMatrixToComponents(*m_matTransformation.m, Translation, Rotation, Scale);
            Matrix matParentScaleInv = XMMatrixScaling(1.f / Scale.x, 1.f / Scale.y, 1.f / Scale.z);

            // Cancel out parent scale
            m_matTransformation = matParentScaleInv * m_matTransformation;
        }

        // Apply transformation to world matrix
        m_matWorld *= m_matTransformation;

        // Recompute directions after parent transform
        for (int i = 0; i < 3; ++i)
        {
            m_arrWorldDir[i] = XMVector3TransformNormal(BasisVector[i], m_matWorld);
            m_arrWorldDir[i].Normalize();
        }
    }

    m_matWorldInv = m_matWorld.Invert();

    // World SRT
    ImGuizmo::DecomposeMatrixToComponents(*m_matWorld.m, m_worldPos, m_worldRotation, m_worldScale);
    m_worldRotation.ToRadian();

    m_worldQuaternion = Quat::CreateFromRotationMatrix(Matrix::CreateFromAxisAngle(Vec3(1.f, 0.f, 0.f), m_worldRotation.x) *
                                                       Matrix::CreateFromAxisAngle(Vec3(0.f, 1.f, 0.f), m_worldRotation.y) *
                                                       Matrix::CreateFromAxisAngle(Vec3(0.f, 0.f, 1.f), m_worldRotation.z));
}

void Transform::UpdateData()
{
    g_Transform.matPrevWorld = m_matPrevWorld;
    g_Transform.matWorld = m_matWorld;
    g_Transform.matWorldInv = m_matWorldInv;

    g_Transform.matWorldInvTranspose = g_Transform.matWorld;
    g_Transform.matWorldInvTranspose.Translation(Vec3(0.0f));
    g_Transform.matWorldInvTranspose = g_Transform.matWorldInvTranspose.Transpose().Invert();

    g_Transform.matPrevWV = g_Transform.matPrevWorld * g_Transform.matPrevView;
    g_Transform.matWV = g_Transform.matWorld * g_Transform.matView;
    g_Transform.matWVP = g_Transform.matWV * g_Transform.matProj;

    // Push transform data to the b0 constant buffer
    ConstBuffer* pCB = Device::GetInst()->GetConstBuffer(CB_TYPE::TRANSFORM);
    pCB->SetData(&g_Transform);
    pCB->UpdateData();
}

void Transform::SetDirection(Vec3 _Forward, Vec3 _Up)
{
    if (_Forward == Vec3::Zero)
        return;

    // Handle the case where Forward and Up are nearly collinear
    if (fabs(_Forward.Dot(_Up)) > 0.999f)
    {
        // Pick an alternate Up that is perpendicular
        _Up = Vec3(0, 1.f, 0);
        if (fabs(_Forward.y) > 0.999f)
        {
            _Up = Vec3(1.f, 0, 0);
        }
    }

    _Forward.Normalize();
    _Up.Normalize();

    Vec3 Right = _Up.Cross(_Forward);
    Right.Normalize();

    _Up = _Forward.Cross(Right);
    _Up.Normalize();

    Matrix rotationMatrix = Matrix();
    rotationMatrix.Forward(-_Forward);
    rotationMatrix.Up(_Up);
    rotationMatrix.Right(Right);

    Quat Rot = Quat::CreateFromRotationMatrix(rotationMatrix);
    GetTransform()->SetWorldRotation(Rot);
}

void Transform::Slerp(Vec3 _TowardDir, float _t)
{
    _TowardDir.Normalize();
    // Skip interpolation when target is nearly aligned with current Front
    if (_TowardDir == Vec3::Zero || _TowardDir.Dot(GetWorldDir(DIR_TYPE::FRONT)) >= 1.f - 1e-5f)
        return;

    // Build orthonormal axes from Up and target direction
    Vec3 Up = Vec3(0.f, 1.f, 0.f);

    Vec3 Right = Up.Cross(_TowardDir);
    Right.Normalize();

    Up = _TowardDir.Cross(Right);
    Up.Normalize();

    // Build target rotation matrix
    Matrix RotationMatrix = Matrix();
    RotationMatrix.Forward(-_TowardDir);
    RotationMatrix.Up(Up);
    RotationMatrix.Right(Right);

    // Slerp
    Quat SlerpQuat = Quat::Slerp(GetWorldQuaternion(), Quat::CreateFromRotationMatrix(RotationMatrix), _t);

    // Convert slerped quaternion back to a rotation matrix
    RotationMatrix = Matrix::CreateFromQuaternion(SlerpQuat);

    // Extract Forward vector from rotation matrix
    Vec3 LookDir = -RotationMatrix.Forward();

    SetDirection(LookDir);
}

void Transform::SetWorldScale(Vec3 _Scale)
{
    if (!m_bAbsolute)
    {
        GameObject* pParent = GetOwner()->GetParent();
        if (nullptr != pParent)
        {
            Vec3 ParentWorldScale = pParent->GetTransform()->GetWorldScale();
            _Scale = _Scale / ParentWorldScale;
        }
    }

    SetLocalScale(_Scale);
}

Vec3 Transform::GetTransformWorldScale() const
{
    GameObject* pParent = GetOwner()->GetParent();
    Vec3 vWorldScale = m_localScale;

    bool bAbsolute = m_bAbsolute;

    while (pParent)
    {
        if (!bAbsolute)
        {
            vWorldScale *= pParent->GetTransform()->GetLocalScale();
        }

        bAbsolute = pParent->GetTransform()->IsAbsolute();
        pParent = pParent->GetParent();
    }

    return vWorldScale;
}

void Transform::SetWorldPos(Vec3 _Pos)
{
    SetLocalPos(_Pos - GetWorldPos() + m_localPos);
}

void Transform::SetLocalRotation(Vec3 _Radian)
{
    m_localRotation = _Radian;
    finaltick(); // Recompute directions
}

void Transform::SetWorldRotation(Vec3 _Radian)
{
    GameObject* pParent = GetOwner()->GetParent();
    if (nullptr != pParent)
    {
        Matrix NewMatRot = Matrix::CreateFromAxisAngle(Vec3(1.f, 0.f, 0.f), _Radian.x) * Matrix::CreateFromAxisAngle(Vec3(0.f, 1.f, 0.f), _Radian.y) *
                           Matrix::CreateFromAxisAngle(Vec3(0.f, 0.f, 1.f), _Radian.z);

        Quat NewQuaternion = Quat::CreateFromRotationMatrix(NewMatRot);

        Quat ParentQuat = pParent->GetTransform()->GetWorldQuaternion();
        ParentQuat.Inverse(ParentQuat);
        NewQuaternion = NewQuaternion * ParentQuat;
        SetLocalRotation(NewQuaternion);
        return;
    }

    SetLocalRotation(_Radian);
}

UINT Transform::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fwrite(&m_localPos, sizeof(Vec3), 1, _File);
    fwrite(&m_localRotation, sizeof(Vec3), 1, _File);
    fwrite(&m_localScale, sizeof(Vec3), 1, _File);
    fwrite(&m_mobility, sizeof(MOBILITY_TYPE), 1, _File);
    fwrite(&m_bAbsolute, sizeof(bool), 1, _File);

    MemoryByte += sizeof(Vec3);
    MemoryByte += sizeof(Vec3);
    MemoryByte += sizeof(Vec3);
    MemoryByte += sizeof(MOBILITY_TYPE);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

UINT Transform::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fread(&m_localPos, sizeof(Vec3), 1, _File);
    fread(&m_localRotation, sizeof(Vec3), 1, _File);
    fread(&m_localScale, sizeof(Vec3), 1, _File);
    fread(&m_mobility, sizeof(MOBILITY_TYPE), 1, _File);
    fread(&m_bAbsolute, sizeof(bool), 1, _File);

    MemoryByte += sizeof(Vec3);
    MemoryByte += sizeof(Vec3);
    MemoryByte += sizeof(Vec3);
    MemoryByte += sizeof(MOBILITY_TYPE);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

} // namespace forest
