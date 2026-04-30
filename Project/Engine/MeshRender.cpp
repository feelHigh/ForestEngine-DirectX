#include "pch.h"
#include "MeshRender.h"

#include "AssetMgr.h"
#include "TimeMgr.h"
#include "RenderMgr.h"
#include "EditorMgr.h"

#include "Mesh.h"
#include "GraphicsShader.h"
#include "Material.h"

#include "GameObject.h"
#include "Animator2D.h"
#include "Animator.h"
#include "Transform.h"

#include "ConstBuffer.h"
#include "Device.h"

#include "LevelMgr.h"


namespace forest
{
MeshRender::MeshRender()
    : RenderComponent(COMPONENT_TYPE::MESHRENDER)
    , m_bMotionBlur(false)
{
}

MeshRender::MeshRender(const MeshRender& origin)
    : RenderComponent(origin)
    , m_bMotionBlur(origin.m_bMotionBlur)
{
}

MeshRender::~MeshRender()
{
}

void MeshRender::finaltick()
{
    RenderComponent::finaltick();

    // GamePlayStatic::DrawDebugCross(GetTransform()->GetWorldPos(), 1.f, Vec3(0.f, 1.f, 0.f), false);
}

void MeshRender::render()
{
    if (nullptr == GetMesh())
        return;

    if (GetAnimator2D())
    {
        GetAnimator2D()->UpdateData();
    }

    if (GetAnimator() && GetAnimator()->IsValid())
    {
        GetAnimator()->UpdateData();

        for (UINT i = 0; i < GetMtrlCount(); ++i)
        {
            if (nullptr == GetMaterial(i))
                continue;

            GetMaterial(i)->SetAnim3D(true); // Flag this material as skinned
            GetMaterial(i)->SetBoneCount(GetAnimator()->GetBoneCount());
        }
    }

    GetTransform()->UpdateData();

    for (UINT i = 0; i < GetMesh()->GetSubsetCount(); ++i)
    {
        if (nullptr == GetMaterial(i))
            continue;

        GetMaterial(i)->SetMotionBlur(m_bMotionBlur);
        GetMaterial(i)->UpdateData();
        GetMesh()->render(i);
        GetMaterial(i)->SetMotionBlur(false);
    }

    // Clear per-frame animation state
    if (GetAnimator2D())
    {
        GetAnimator2D()->Clear();
    }

    if (GetAnimator() && GetAnimator()->IsValid())
    {
        GetAnimator()->ClearData();
    }
}

void MeshRender::render(Ptr<Material> _mtrl)
{
    if (nullptr == GetMesh() || nullptr == _mtrl)
        return;

    if (GetAnimator2D())
    {
        GetAnimator2D()->UpdateData();
    }

    if (GetAnimator() && GetAnimator()->IsValid())
    {
        GetAnimator()->UpdateData();

        _mtrl->SetAnim3D(true);
        _mtrl->SetBoneCount(GetAnimator()->GetBoneCount());
    }

    GetTransform()->UpdateData();
    _mtrl->SetMotionBlur(m_bMotionBlur);
    _mtrl->UpdateData();

    for (UINT i = 0; i < GetMesh()->GetSubsetCount(); ++i)
    {
        if (nullptr == GetMaterial(i))
            continue;

        GetMesh()->render(i);
    }

    // Clear per-frame animation state
    if (GetAnimator2D())
    {
        GetAnimator2D()->Clear();
    }

    if (GetAnimator() && GetAnimator()->IsValid())
    {
        GetAnimator()->ClearData();

        _mtrl->SetAnim3D(false);
        _mtrl->SetBoneCount(0);
    }

    _mtrl->SetMotionBlur(false);
}

void MeshRender::render(UINT _Subset)
{
    if (nullptr == GetMesh() || nullptr == GetMaterial(_Subset))
        return;

    if (GetAnimator2D())
    {
        GetAnimator2D()->UpdateData();
    }

    if (GetAnimator() && GetAnimator()->IsValid())
    {
        GetAnimator()->UpdateData();

        GetMaterial(_Subset)->SetAnim3D(true); // Flag this material as skinned
        GetMaterial(_Subset)->SetBoneCount(GetAnimator()->GetBoneCount());
    }

    GetTransform()->UpdateData();

    GetMaterial(_Subset)->SetMotionBlur(m_bMotionBlur);
    GetMaterial(_Subset)->UpdateData();

    GetMesh()->render(_Subset);

    // Clear per-frame animation state
    if (GetAnimator2D())
    {
        GetAnimator2D()->Clear();
    }

    if (GetAnimator() && GetAnimator()->IsValid())
    {
        GetAnimator()->ClearData();

        GetMaterial(_Subset)->SetAnim3D(false);
        GetMaterial(_Subset)->SetBoneCount(0);
    }

    GetMaterial(_Subset)->SetMotionBlur(false);
}

UINT MeshRender::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += RenderComponent::SaveToLevelFile(_File);

    fwrite(&m_bMotionBlur, sizeof(bool), 1, _File);

    MemoryByte += sizeof(bool);

    return MemoryByte;
}

UINT MeshRender::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += RenderComponent::LoadFromLevelFile(_File);

    fread(&m_bMotionBlur, sizeof(bool), 1, _File);

    MemoryByte += sizeof(bool);

    return MemoryByte;
}

} // namespace forest
