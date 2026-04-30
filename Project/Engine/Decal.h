#pragma once
#include "RenderComponent.h"


namespace forest
{
class Decal : public RenderComponent
{
private:
    Ptr<Texture> m_decalAlbedoTex;
    Ptr<Texture> m_decalMRATex;
    Ptr<Texture> m_decalNormalTex;
    Ptr<Texture> m_decalEmissiveTex;
    Vec4 m_emissive;
    int m_bInvertNormalY;

public:
    Ptr<Texture> GetDecalAlbedoTex() const { return m_decalAlbedoTex; }
    void SetDecalAlbedoTex(Ptr<Texture> _Tex) { m_decalAlbedoTex = _Tex; }

    Ptr<Texture> GetDecalMRATex() const { return m_decalMRATex; }
    void SetDecalMRATex(Ptr<Texture> _Tex) { m_decalMRATex = _Tex; }

    Ptr<Texture> GetDecalNormalTex() const { return m_decalNormalTex; }
    void SetDecalNormalTex(Ptr<Texture> _Tex) { m_decalNormalTex = _Tex; }

    Ptr<Texture> GetDecalEmissiveTex() const { return m_decalEmissiveTex; }
    void SetDecalEmissiveTex(Ptr<Texture> _Tex) { m_decalEmissiveTex = _Tex; }

    Vec4 GetEmissive() const { return m_emissive; }
    void SetEmissive(Vec4 _Emissive) { m_emissive = _Emissive; }

    bool IsInvertNormalY() const { return m_bInvertNormalY; }
    void SetInvertNormalY(bool _bInvertY) { m_bInvertNormalY = _bInvertY; }

public:
    virtual void finaltick() override;
    virtual void UpdateData() override;
    virtual void render() override;
    virtual void render(Ptr<Material> _mtrl) override;
    virtual void render(UINT _Subset) override;

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(Decal);

public:
    Decal();
    virtual ~Decal();
};

} // namespace forest
