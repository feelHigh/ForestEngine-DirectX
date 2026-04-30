#include "pch.h"
#include "RenderComponent.h"

#include "LevelMgr.h"
#include "EditorMgr.h"

#include "Level.h"
#include "Transform.h"
#include "Animator.h"


namespace forest
{
RenderComponent::RenderComponent(COMPONENT_TYPE _Type)
    : Component(_Type)
    , m_mesh(nullptr)
    , m_vecMtrls{}
    , m_bEnabled(true)
    , m_bFrustumCheck(true)
    , m_boundingRadius(1.f)
    , m_bCastShadow(true)
{
}

RenderComponent::RenderComponent(const RenderComponent& origin)
    : Component(origin)
    , m_mesh(origin.m_mesh)
    , m_vecMtrls{}
    , m_bEnabled(origin.m_bEnabled)
    , m_bFrustumCheck(origin.m_bFrustumCheck)
    , m_boundingRadius(origin.m_boundingRadius)
    , m_bCastShadow(origin.m_bCastShadow)
{
    m_vecMtrls.resize(origin.m_vecMtrls.size());

    for (UINT i = 0; i < (UINT)origin.m_vecMtrls.size(); ++i)
    {
        m_vecMtrls[i].pCurMtrl = origin.m_vecMtrls[i].pCurMtrl;
        m_vecMtrls[i].pSharedMtrl = origin.m_vecMtrls[i].pSharedMtrl;

        // Origin uses a dynamic copy rather than the shared material
        if (origin.m_vecMtrls[i].pSharedMtrl != origin.m_vecMtrls[i].pCurMtrl)
        {
            if (nullptr != origin.m_vecMtrls[i].pDynamicMtrl.Get())
            {
                // Allocate our own dynamic material
                GetDynamicMaterial(i);

                // Copy origin's dynamic material values into ours
                m_vecMtrls[i].pDynamicMtrl = origin.m_vecMtrls[i].pDynamicMtrl->Clone();
            }
        }
        else
        {
            m_vecMtrls[i].pCurMtrl = m_vecMtrls[i].pSharedMtrl;
        }
    }
}

RenderComponent::~RenderComponent()
{
}

void RenderComponent::SetMesh(Ptr<Mesh> _Mesh)
{
    m_mesh = _Mesh;

    if (!m_vecMtrls.empty())
    {
        m_vecMtrls.clear();
        vector<tMtrlSet> vecMtrls;
        m_vecMtrls.swap(vecMtrls);
    }

    if (nullptr != m_mesh)
    {
        m_vecMtrls.resize(m_mesh->GetSubsetCount());
    }

    if (nullptr != GetOwner())
    {
        GetOwner()->DetachBoneSockets();

        if (nullptr != GetAnimator())
        {
            GetAnimator()->SetSkeletalMesh(m_mesh);
        }
    }
}

Ptr<Material> RenderComponent::GetMaterial(UINT _idx)
{
    return m_vecMtrls[_idx].pCurMtrl;
}

Ptr<Material> RenderComponent::GetSharedMaterial(UINT _idx)
{
    // Requesting the shared material reverts current material from dynamic to shared
    m_vecMtrls[_idx].pCurMtrl = m_vecMtrls[_idx].pSharedMtrl;

    if (m_vecMtrls[_idx].pDynamicMtrl.Get())
    {
        m_vecMtrls[_idx].pDynamicMtrl = nullptr;
    }

    return m_vecMtrls[_idx].pSharedMtrl;
}

Ptr<Material> RenderComponent::GetDynamicMaterial(UINT _idx)
{
    // No shared material -> nothing to clone, return nullptr
    if (nullptr == m_vecMtrls[_idx].pSharedMtrl)
    {
        m_vecMtrls[_idx].pCurMtrl = nullptr;
        m_vecMtrls[_idx].pDynamicMtrl = nullptr;
        return m_vecMtrls[_idx].pCurMtrl;
    }

    if (nullptr == m_vecMtrls[_idx].pDynamicMtrl)
    {
        m_vecMtrls[_idx].pDynamicMtrl = m_vecMtrls[_idx].pSharedMtrl->Clone();
        m_vecMtrls[_idx].pDynamicMtrl->SetName(m_vecMtrls[_idx].pSharedMtrl->GetName() + L"_Clone");
        m_vecMtrls[_idx].pCurMtrl = m_vecMtrls[_idx].pDynamicMtrl;
    }

    return m_vecMtrls[_idx].pCurMtrl;
}

void RenderComponent::SetMaterial(Ptr<Material> _Mtrl, UINT _idx)
{
    // Replacing the material invalidates the previously cached dynamic copy
    m_vecMtrls[_idx].pSharedMtrl = _Mtrl;
    m_vecMtrls[_idx].pCurMtrl = _Mtrl;
    m_vecMtrls[_idx].pDynamicMtrl = nullptr;
}

Ptr<Material> RenderComponent::GetMaterial(wstring _Name)
{
    for (UINT i = 0; i < m_mesh->GetSubsetCount(); ++i)
    {
        if (_Name == m_mesh->GetIBName(i))
        {
            return GetMaterial(i);
        }
    }

    return nullptr;
}

Ptr<Material> RenderComponent::GetSharedMaterial(wstring _Name)
{
    for (UINT i = 0; i < m_mesh->GetSubsetCount(); ++i)
    {
        if (_Name == m_mesh->GetIBName(i))
        {
            return GetSharedMaterial(i);
        }
    }

    return nullptr;
}

Ptr<Material> RenderComponent::GetDynamicMaterial(wstring _Name)
{
    for (UINT i = 0; i < m_mesh->GetSubsetCount(); ++i)
    {
        if (_Name == m_mesh->GetIBName(i))
        {
            return GetDynamicMaterial(i);
        }
    }

    return nullptr;
}

void RenderComponent::SetMaterial(Ptr<Material> _Mtrl, wstring _Name)
{
    for (UINT i = 0; i < m_mesh->GetSubsetCount(); ++i)
    {
        if (_Name == m_mesh->GetIBName(i))
        {
            SetMaterial(_Mtrl, i);
            return;
        }
    }
}

void RenderComponent::SetMeshData(Ptr<MeshData> _MeshData)
{
    SetMesh(_MeshData->GetMesh());

    const vector<Ptr<Material>>& vecMtrl = _MeshData->GetVecMaterial();
    for (UINT i = 0; i < vecMtrl.size(); ++i)
    {
        SetMaterial(vecMtrl[i], i);
    }
}

ULONG64 RenderComponent::GetInstID(UINT _iMtrlIdx)
{
    if (m_mesh == nullptr || m_vecMtrls[_iMtrlIdx].pCurMtrl == nullptr)
        return 0;

    uInstID id{(UINT)m_mesh->GetID(), (WORD)m_vecMtrls[_iMtrlIdx].pCurMtrl->GetID(), (WORD)_iMtrlIdx};
    return id.llID;
}

void RenderComponent::finaltick()
{
    if (m_bFrustumCheck && GetOwner() == EditorMgr::GetInst()->GetSelectedObject())
    {
        GamePlayStatic::DrawDebugSphere(GetTransform()->GetWorldPos(), GetTransform()->GetWorldRatio() * m_boundingRadius, Vec3(1.f, 1.f, 0.f), true);
    }
}

UINT RenderComponent::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += SaveAssetRef<Mesh>(m_mesh.Get(), _File);

    // Save material asset references
    UINT iMtrlCount = GetMtrlCount();
    fwrite(&iMtrlCount, sizeof(UINT), 1, _File);

    for (UINT i = 0; i < iMtrlCount; ++i)
    {
        MemoryByte += SaveAssetRef(m_vecMtrls[i].pSharedMtrl, _File);
    }

    fwrite(&m_bEnabled, 1, sizeof(bool), _File);
    fwrite(&m_bFrustumCheck, 1, sizeof(bool), _File);
    fwrite(&m_boundingRadius, 1, sizeof(float), _File);
    fwrite(&m_bCastShadow, 1, sizeof(bool), _File);

    MemoryByte += sizeof(UINT);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

UINT RenderComponent::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += LoadAssetRef<Mesh>(m_mesh, _File);

    // Load material asset references
    UINT iMtrlCount = GetMtrlCount();
    fread(&iMtrlCount, sizeof(UINT), 1, _File);
    m_vecMtrls.resize(iMtrlCount);
    for (UINT i = 0; i < iMtrlCount; ++i)
    {
        Ptr<Material> pMtrl;
        MemoryByte += LoadAssetRef(pMtrl, _File);
        SetMaterial(pMtrl, i);
    }

    fread(&m_bEnabled, 1, sizeof(bool), _File);
    fread(&m_bFrustumCheck, 1, sizeof(bool), _File);
    fread(&m_boundingRadius, 1, sizeof(float), _File);
    fread(&m_bCastShadow, 1, sizeof(bool), _File);

    MemoryByte += sizeof(UINT);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(bool);

    return MemoryByte;
}

} // namespace forest
