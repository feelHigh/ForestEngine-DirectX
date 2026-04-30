#include "pch.h"
#include "MeshCollider.h"

#include "Transform.h"
#include "MeshRender.h"


namespace forest
{
MeshCollider::MeshCollider()
    : Collider(COMPONENT_TYPE::MESHCOLLIDER)
    , m_bConvex(false)
    , m_mesh(nullptr)
{
}

MeshCollider::~MeshCollider()
{
}

void MeshCollider::begin()
{
    Collider::begin();
}

void MeshCollider::finaltick()
{
    Collider::finaltick();

    // skip debug draw when disabled
    if (!m_bEnabled)
        return;

    if (nullptr != m_mesh)
    {
        GamePlayStatic::DrawDebugMesh(GetTransform()->GetWorldMat(), m_mesh, Vec3(0.f, 1.f, 0.f), true);
    }
}

void MeshCollider::SetConvex(bool _bEnable)
{
    if (m_bConvex == _bEnable)
        return;

    m_bConvex = _bEnable;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

void MeshCollider::SetMesh(Ptr<Mesh> _pMesh)
{
    if (m_mesh == _pMesh)
        return;

    m_mesh = _pMesh;
    GamePlayStatic::Physics_Event(GetOwner(), Physics_EVENT_TYPE::RESPAWN);
}

UINT MeshCollider::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider::SaveToLevelFile(_File);
    fwrite(&m_bConvex, 1, sizeof(bool), _File);
    MemoryByte += SaveAssetRef(m_mesh, _File);

    MemoryByte += sizeof(bool);

    return MemoryByte;
}

UINT MeshCollider::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += Collider::LoadFromLevelFile(_File);
    fread(&m_bConvex, 1, sizeof(bool), _File);
    MemoryByte += LoadAssetRef(m_mesh, _File);

    MemoryByte += sizeof(bool);

    return MemoryByte;
}

} // namespace forest
