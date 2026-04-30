#pragma once
#include "Collider.h"


namespace forest
{
class MeshCollider : public Collider
{
private:
    bool m_bConvex;
    Ptr<Mesh> m_mesh;

public:
    virtual void begin() override;
    virtual void finaltick() override;

public:
    bool IsConvex() const { return m_bConvex; }
    void SetConvex(bool _bEnable);

    Ptr<Mesh> GetMesh() const { return m_mesh; }
    void SetMesh(Ptr<Mesh> _pMesh);

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(MeshCollider);

public:
    MeshCollider();
    virtual ~MeshCollider();

    friend class PhysicsMgr;
};

} // namespace forest
