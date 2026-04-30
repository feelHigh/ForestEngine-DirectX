#pragma once
#include "ComputeShader.h"


namespace forest
{
class ParticleUpdate : public ComputeShader
{
private:
    StructuredBuffer* m_particleBuffer;
    StructuredBuffer* m_moduleBuffer;
    StructuredBuffer* m_rWBuffer;
    Vec3 m_vParticleWorldPos;

public:
    void SetParticleBuffer(StructuredBuffer* _ParticleBuffer) { m_particleBuffer = _ParticleBuffer; }
    void SetModuleBuffer(StructuredBuffer* _Buffer) { m_moduleBuffer = _Buffer; }
    void SetRWBuffer(StructuredBuffer* _Buffer) { m_rWBuffer = _Buffer; }
    void SetParticleWorldPos(Vec3 _vWorldPos) { m_vParticleWorldPos = _vWorldPos; };

public:
    virtual int UpdateData() override;
    virtual void UpdateGroupCount() override;
    virtual void Clear() override;

public:
    ParticleUpdate();
    virtual ~ParticleUpdate();
};

} // namespace forest
