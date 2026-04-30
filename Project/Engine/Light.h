#pragma once
#include "Component.h"


namespace forest
{
class GameObjectEx;

class Light : public Component
{
private:
    tLightInfo m_info;
    Ptr<Texture> m_depthMapTex;

    GameObjectEx* m_pLightCam; // Camera viewed from the light

    Ptr<Mesh> m_volumeMesh;
    Ptr<Material> m_lightMtrl;

public:
    virtual void finaltick() override;

public:
    const tLightInfo& GetLightInfo() const { return m_info; }

    Vec4 GetLightRadiance() const { return m_info.vRadiance; }
    void SetLightRadiance(Vec3 _vRadiance) { m_info.vRadiance = _vRadiance; }

    float GetRadius() const { return m_info.fRadius; }
    void SetRadius(float _Radius) { m_info.fRadius = _Radius; }

    void SetAngle(float _Angle) { m_info.fAngle = _Angle; }
    float GetAngle() const { return m_info.fAngle; }

    LIGHT_TYPE GetLightType() const { return (LIGHT_TYPE)m_info.LightType; }
    void SetLightType(LIGHT_TYPE _type);

    float GetFallOffStart() const { return m_info.fallOffStart; }
    void SetFallOffStart(float start) { m_info.fallOffStart = start; }

    float GetFallOffEnd() const { return m_info.fallOffEnd; }
    void SetFallOffEnd(float end) { m_info.fallOffEnd = end; }

    float GetSpotPower() const { return m_info.spotPower; }
    void SetSpotPower(float power) { m_info.spotPower = power; }

    int GetShadowIdx() const { return m_info.ShadowIndex; }
    void SetShadowIdx(int _Idx) { m_info.ShadowIndex = _Idx; }

    float GetHaloRadius() const { return m_info.HaloRadius; }
    void SetHaloRadius(float _Radius) { m_info.HaloRadius = _Radius; }

    float GetHaloStrength() const { return m_info.HaloStrength; }
    void SetHaloStrength(float _Strength) { m_info.HaloStrength = _Strength; }

    GameObjectEx* GetLightCam() const { return m_pLightCam; }

    Ptr<Texture> GetDepthMapTex() const { return m_depthMapTex; }

public:
    void render_Deferred(int _LightIdx);
    void render_ShadowDepth(UINT _MobilityType);

private:
    void CreateDepthMapTex();

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(Light);

public:
    Light();
    Light(const Light& origin);
    virtual ~Light();
};

} // namespace forest
