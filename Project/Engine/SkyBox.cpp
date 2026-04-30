#include "pch.h"
#include "SkyBox.h"

#include "Transform.h"

#include "Device.h"
#include "AssetMgr.h"


namespace forest
{
SkyBox::SkyBox()
    : RenderComponent(COMPONENT_TYPE::SKYBOX)
    , m_shape(SKYBOX_SHAPE::BOX)
{
    SetShape(m_shape);

    SetFrustumCheck(false);
    SetCastShadow(false);
}

SkyBox::~SkyBox()
{
}

void SkyBox::finaltick()
{
    RenderComponent::finaltick();
}

void SkyBox::UpdateData()
{
    nullptr != m_brdfTex ? m_brdfTex->UpdateData(17) : Texture::Clear(17);
    nullptr != m_diffuseTex ? m_diffuseTex->UpdateData(18) : Texture::Clear(18);
    nullptr != m_specularTex ? m_specularTex->UpdateData(19) : Texture::Clear(19);
}

void SkyBox::render()
{
    if (nullptr == GetMesh() || nullptr == GetMaterial(0))
        return;

    UpdateData();

    GetTransform()->UpdateData();

    GetMaterial(0)->SetScalarParam(INT_0, (int)m_shape);

    if (SKYBOX_SHAPE::SPHERE == m_shape)
    {
        GetMaterial(0)->SetTexParam(TEX_0, m_envTex);
    }
    else
    {
        GetMaterial(0)->SetTexParam(TEXCUBE_0, m_envTex);
    }

    GetMaterial(0)->UpdateData();

    GetMesh()->render(0);
}

void SkyBox::render(Ptr<Material> _mtrl)
{
    if (nullptr == GetMesh() || nullptr == _mtrl)
        return;

    GetTransform()->UpdateData();

    _mtrl->SetScalarParam(INT_0, (int)m_shape);

    if (SKYBOX_SHAPE::SPHERE == m_shape)
    {
        _mtrl->SetTexParam(TEX_0, m_envTex);
    }
    else
    {
        _mtrl->SetTexParam(TEXCUBE_0, m_envTex);
    }

    _mtrl->UpdateData();

    GetMesh()->render(0);
}

void SkyBox::render(UINT _Subset)
{
    render();
}

void SkyBox::ClearData()
{
    Texture::Clear(17);
    Texture::Clear(18);
    Texture::Clear(19);
}

void SkyBox::SetShape(SKYBOX_SHAPE _Shape)
{
    m_shape = _Shape;

    if (SKYBOX_SHAPE::SPHERE == _Shape)
    {
        SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"SphereMesh"));
    }

    else if (SKYBOX_SHAPE::BOX == _Shape)
    {
        SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"BoxMesh"));
    }

    SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"SkyBoxMtrl"), 0);
    // SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"SkyBoxMtrl_V2"), 0);
}

UINT SkyBox::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += RenderComponent::SaveToLevelFile(_File);

    fwrite(&m_shape, sizeof(SKYBOX_SHAPE), 1, _File);
    MemoryByte += SaveAssetRef(m_envTex, _File);
    MemoryByte += SaveAssetRef(m_brdfTex, _File);
    MemoryByte += SaveAssetRef(m_diffuseTex, _File);
    MemoryByte += SaveAssetRef(m_specularTex, _File);

    MemoryByte += sizeof(SKYBOX_SHAPE);

    return MemoryByte;
}

UINT SkyBox::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += RenderComponent::LoadFromLevelFile(_File);

    fread(&m_shape, sizeof(SKYBOX_SHAPE), 1, _File);
    MemoryByte += LoadAssetRef(m_envTex, _File);
    MemoryByte += LoadAssetRef(m_brdfTex, _File);
    MemoryByte += LoadAssetRef(m_diffuseTex, _File);
    MemoryByte += LoadAssetRef(m_specularTex, _File);

    SetShape(m_shape);

    MemoryByte += sizeof(SKYBOX_SHAPE);

    return MemoryByte;
}

} // namespace forest
