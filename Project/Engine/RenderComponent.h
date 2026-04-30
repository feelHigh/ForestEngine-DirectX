#pragma once

#include "Component.h"
#include "Mesh.h"
#include "Material.h"
#include "MeshData.h"


namespace forest
{
struct tMtrlSet
{
    Ptr<Material> pSharedMtrl;  // Shared material
    Ptr<Material> pDynamicMtrl; // Per-instance clone of the shared material
    Ptr<Material> pCurMtrl;     // Material in active use (shared or dynamic)
};

class RenderComponent : public Component
{
private:
    Ptr<Mesh> m_mesh;
    vector<tMtrlSet> m_vecMtrls;

    bool m_bEnabled;
    bool m_bFrustumCheck;
    float m_boundingRadius;
    bool m_bCastShadow;

public:
    Ptr<Mesh> GetMesh() const { return m_mesh; }
    void SetMesh(Ptr<Mesh> _Mesh);

    Ptr<Material> GetMaterial(UINT _idx);
    Ptr<Material> GetSharedMaterial(UINT _idx);
    Ptr<Material> GetDynamicMaterial(UINT _idx);
    void SetMaterial(Ptr<Material> _Mtrl, UINT _idx);

    Ptr<Material> GetMaterial(wstring _Name);
    Ptr<Material> GetSharedMaterial(wstring _Name);
    Ptr<Material> GetDynamicMaterial(wstring _Name);
    void SetMaterial(Ptr<Material> _Mtrl, wstring _Name);

    void SetMeshData(Ptr<MeshData> _MeshData);

    UINT GetMtrlCount() const { return (UINT)m_vecMtrls.size(); }

    bool IsEnabled() const { return m_bEnabled; }
    void SetEnabled(bool _bEnabled) { m_bEnabled = _bEnabled; }

    bool IsFrustumCheck() const { return m_bFrustumCheck; }
    void SetFrustumCheck(bool _bCheck) { m_bFrustumCheck = _bCheck; }

    float GetBoundingRadius() const { return m_boundingRadius; }
    void SetBoundingRadius(float _fRadius) { m_boundingRadius = _fRadius; }

    bool IsCastShadow() const { return m_bCastShadow; }
    void SetCastShadow(bool _bCastShadow) { m_bCastShadow = _bCastShadow; }

    ULONG64 GetInstID(UINT _iMtrlIdx);

public:
    virtual void finaltick();
    virtual void UpdateData() = 0;
    virtual void render() = 0;
    virtual void render(Ptr<Material> _mtrl) = 0;
    virtual void render(UINT _iSubset) = 0;

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    virtual RenderComponent* Clone() = 0;

public:
    RenderComponent(COMPONENT_TYPE _Type);
    RenderComponent(const RenderComponent& origin);
    virtual ~RenderComponent();
};

} // namespace forest
