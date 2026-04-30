#pragma once
#include "RenderComponent.h"


namespace forest
{
enum class SKYBOX_SHAPE
{
    SPHERE,
    BOX,
};

class SkyBox : public RenderComponent
{
private:
    SKYBOX_SHAPE m_shape;

    Ptr<Texture> m_envTex;
    Ptr<Texture> m_brdfTex;
    Ptr<Texture> m_diffuseTex;
    Ptr<Texture> m_specularTex;

public:
    SKYBOX_SHAPE GetSkyBoxShape() const { return m_shape; };
    void SetShape(SKYBOX_SHAPE _shape);

    Ptr<Texture> GetEnvTex() const { return m_envTex; }
    void SetEnvTex(Ptr<Texture> _EnvTex) { m_envTex = _EnvTex; }

    Ptr<Texture> GetBrdfTex() const { return m_brdfTex; }
    void SetBrdfTex(Ptr<Texture> _BrdfTex) { m_brdfTex = _BrdfTex; }

    Ptr<Texture> GetDiffuseTex() const { return m_diffuseTex; }
    void SetDiffuseTex(Ptr<Texture> _DiffuseTex) { m_diffuseTex = _DiffuseTex; }

    Ptr<Texture> GetSpecularTex() const { return m_specularTex; }
    void SetSpecularTex(Ptr<Texture> _SpecularTex) { m_specularTex = _SpecularTex; }

public:
    virtual void finaltick() override;
    virtual void UpdateData();
    virtual void render() override;
    virtual void render(Ptr<Material> _mtrl) override;
    virtual void render(UINT _Subset) override;

    void ClearData();

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(SkyBox);

public:
    SkyBox();
    virtual ~SkyBox();
};

} // namespace forest
