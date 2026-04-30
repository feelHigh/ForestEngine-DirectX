#include "pch.h"
#include "Decal.h"

#include "Transform.h"

#include "RenderMgr.h"


namespace forest
{
Decal::Decal()
    : RenderComponent(COMPONENT_TYPE::DECAL)
    , m_decalAlbedoTex(nullptr)
    , m_decalMRATex(nullptr)
    , m_decalNormalTex(nullptr)
    , m_decalEmissiveTex(nullptr)
    , m_emissive(Vec4())
    , m_bInvertNormalY(false)
{
    SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"BoxMesh"));
    SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"DecalMtrl"), 0);

    SetFrustumCheck(false);
    SetCastShadow(false);
}

Decal::~Decal()
{
}

void Decal::finaltick()
{
    RenderComponent::finaltick();

    GamePlayStatic::DrawDebugBox(GetTransform()->GetWorldMat(), Vec3(0.f, 1.f, 0.f), true);
}

void Decal::UpdateData()
{
    GetTransform()->UpdateData();

    Matrix matInv = GetTransform()->GetWorldInvMat();
    GetMaterial(0)->SetScalarParam(MAT_0, matInv);
    GetMaterial(0)->SetScalarParam(INT_0, m_bInvertNormalY);
    GetMaterial(0)->SetScalarParam(VEC4_0, m_emissive);
    GetMaterial(0)->SetTexParam(TEX_4, m_decalAlbedoTex);
    GetMaterial(0)->SetTexParam(TEX_5, m_decalMRATex);
    GetMaterial(0)->SetTexParam(TEX_6, m_decalNormalTex);
    GetMaterial(0)->SetTexParam(TEX_7, m_decalEmissiveTex);

    GetMaterial(0)->UpdateData();
}

void Decal::render()
{
    if (nullptr == GetMesh() || nullptr == GetMaterial(0))
        return;

    UpdateData();

    GetMesh()->render(0);
}

void Decal::render(Ptr<Material> _mtrl)
{
    if (nullptr == GetMesh() || nullptr == _mtrl)
        return;

    GetTransform()->UpdateData();
    _mtrl->UpdateData();

    GetMesh()->render(0);
}

void Decal::render(UINT _Subset)
{
    render();
}

UINT Decal::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += RenderComponent::SaveToLevelFile(_File);
    MemoryByte += SaveAssetRef(m_decalAlbedoTex, _File);
    MemoryByte += SaveAssetRef(m_decalMRATex, _File);
    MemoryByte += SaveAssetRef(m_decalNormalTex, _File);
    MemoryByte += SaveAssetRef(m_decalEmissiveTex, _File);
    fwrite(&m_emissive, sizeof(Vec4), 1, _File);
    fwrite(&m_bInvertNormalY, sizeof(int), 1, _File);

    MemoryByte += sizeof(Vec4);
    MemoryByte += sizeof(int);

    return MemoryByte;
}

UINT Decal::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += RenderComponent::LoadFromLevelFile(_File);
    MemoryByte += LoadAssetRef(m_decalAlbedoTex, _File);
    MemoryByte += LoadAssetRef(m_decalMRATex, _File);
    MemoryByte += LoadAssetRef(m_decalNormalTex, _File);
    MemoryByte += LoadAssetRef(m_decalEmissiveTex, _File);
    fread(&m_emissive, sizeof(Vec4), 1, _File);
    fread(&m_bInvertNormalY, sizeof(int), 1, _File);

    MemoryByte += sizeof(Vec4);
    MemoryByte += sizeof(int);

    return MemoryByte;
}

} // namespace forest
