#pragma once
#include "Asset.h"


namespace forest
{
class Physics2DMaterial : public Asset
{
private:
    float m_friction;
    float m_bounciness;

public:
    float GetFriction() const { return m_friction; }
    void SetFriction(float _Friction) { m_friction = _Friction; };

    float GetBounciness() const { return m_bounciness; }
    void SetBounciness(float _Bounciness) { m_bounciness = _Bounciness; };

public:
    CLONE(Physics2DMaterial);

    virtual int Save(const wstring& _strRelativePath) override;
    virtual int Load(const wstring& _strFilePath) override;

    Physics2DMaterial(bool _bEngineAsset = false);
    virtual ~Physics2DMaterial();

    friend class Physics2DMgr;
};

} // namespace forest
