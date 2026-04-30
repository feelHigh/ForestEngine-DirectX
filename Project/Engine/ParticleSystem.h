#pragma once
#include "RenderComponent.h"

#include "ParticleUpdate.h"


namespace forest
{
class StructuredBuffer;

class ParticleSystem : public RenderComponent
{
private:
    StructuredBuffer* m_particleBuffer;
    StructuredBuffer* m_moduleBuffer;
    StructuredBuffer* m_rWBuffer;

    UINT m_maxParticleCount;
    tParticleModule m_module;

    Ptr<ParticleUpdate> m_cSParticleUpdate;
    Ptr<Texture> m_particleTex;

    float m_accTime;

public:
    virtual void finaltick() override;
    virtual void UpdateData() override;
    virtual void render() override;
    virtual void render(Ptr<Material> _mtrl) override;
    virtual void render(UINT _Subset) override;

public:
    tParticleModule GetParticleModule() const { return m_module; }
    void SetParticleModule(tParticleModule _Module) { m_module = _Module; }

    void EnableModule(PARTICLE_MODULE _ModuleType, bool _bEnable) { m_module.arrModuleCheck[(UINT)_ModuleType] = _bEnable; }

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(ParticleSystem);

public:
    ParticleSystem();
    ParticleSystem(const ParticleSystem& origin);
    virtual ~ParticleSystem();

    friend class Outliner;
};

} // namespace forest
