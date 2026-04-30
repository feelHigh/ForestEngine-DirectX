#pragma once
#include "Asset.h"


namespace forest
{
enum class PHYSICMATERIAL_COMBINEMODE
{
    Average,
    Minimum,
    Maximum,
    Mutiply
};

class PhysicMaterial : public Asset
{
private:
    float m_dynamicFriction;                      // friction while moving, [0 ~ 1]
    float m_staticFriction;                       // friction while at rest, [0 ~ 1]
    float m_bounciness;                           // surface elasticity, [0 ~ 1]
    PHYSICMATERIAL_COMBINEMODE m_frictionCombine; // how two contacting frictions are combined
    PHYSICMATERIAL_COMBINEMODE m_bounceCombine;   // how two contacting bounciness values are combined

public:
    float GetDynamicFriction() const { return m_dynamicFriction; }
    void SetDynamicFriction(float _Friction) { m_dynamicFriction = _Friction; }

    float GetStaticFriction() const { return m_staticFriction; }
    void SetStaticFriction(float _Friction) { m_staticFriction = _Friction; }

    float GetBounciness() const { return m_bounciness; }
    void SetBounciness(float _Bounciness) { m_bounciness = _Bounciness; };

    PHYSICMATERIAL_COMBINEMODE GetFrictionCombine() const { return m_frictionCombine; }
    void SetFrictionCombine(PHYSICMATERIAL_COMBINEMODE _Mode) { m_frictionCombine = _Mode; }

    PHYSICMATERIAL_COMBINEMODE GetBounceCombine() const { return m_bounceCombine; }
    void SetBounceCombine(PHYSICMATERIAL_COMBINEMODE _Mode) { m_bounceCombine = _Mode; }

public:
    CLONE(PhysicMaterial);

    virtual int Save(const wstring& _strRelativePath) override;
    virtual int Load(const wstring& _strFilePath) override;

    PhysicMaterial(bool _bEngineAsset = false);
    virtual ~PhysicMaterial();

    friend class PhysicsMgr;
};

} // namespace forest
