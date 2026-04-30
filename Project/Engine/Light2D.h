#pragma once
#include "Component.h"


namespace forest
{
class Light2D : public Component
{
private:
    tLightInfo m_info;

public:
    virtual void finaltick() override;

public:
    const tLightInfo& GetLightInfo() const { return m_info; }

    void SetLightRadiance(Vec3 _vRadiance) { m_info.vRadiance = _vRadiance; }
    Vec4 GetLightRadiance() const { return m_info.vRadiance; }

    void SetLightType(LIGHT_TYPE _type) { m_info.LightType = (int)_type; }
    void SetRadius(float _Radius) { m_info.fRadius = _Radius; }
    void SetAngle(float _Angle) { m_info.fAngle = _Angle; }

    LIGHT_TYPE GetLightType() const { return (LIGHT_TYPE)m_info.LightType; }
    float GetRadius() const { return m_info.fRadius; }
    float GetAngle() const { return m_info.fAngle; }

    float GetFallOffStart() const { return m_info.fallOffStart; }
    void SetFallOffStart(float start) { m_info.fallOffStart = start; }

    float GetFallOffEnd() const { return m_info.fallOffEnd; }
    void SetFallOffEnd(float end) { m_info.fallOffEnd = end; }

    float GetSpotPower() const { return m_info.spotPower; }
    void SetSpotPower(float power) { m_info.spotPower = power; }

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(Light2D);

public:
    Light2D();
    virtual ~Light2D();
};

} // namespace forest
