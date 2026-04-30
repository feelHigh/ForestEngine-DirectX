#include "pch.h"
#include "ParticleUpdate.h"


namespace forest
{
ParticleUpdate::ParticleUpdate()
    : ComputeShader(32, 1, 1)
    , m_particleBuffer(nullptr)
    , m_moduleBuffer(nullptr)
    , m_rWBuffer(nullptr)

{
    Create(L"shader/particle_update.hlsl", "CS_ParticleUpdate");
}

ParticleUpdate::~ParticleUpdate()
{
}

int ParticleUpdate::UpdateData()
{
    if (nullptr == m_particleBuffer)
        return E_FAIL;

    m_const.arrInt[0] = m_particleBuffer->GetElementCount();
    m_const.arrVec4[0] = m_vParticleWorldPos;

    m_particleBuffer->UpdateData_CS_UAV(0);
    m_rWBuffer->UpdateData_CS_UAV(1);

    m_moduleBuffer->UpdateData_CS_SRV(20);

    return S_OK;
}

void ParticleUpdate::UpdateGroupCount()
{
    UINT GroupX = (m_particleBuffer->GetElementCount() / m_threadX);
    if (0 != m_particleBuffer->GetElementCount() % m_threadX)
        GroupX += 1;

    SetGroup(GroupX, 1, 1);
}

void ParticleUpdate::Clear()
{
    m_particleBuffer->Clear_CS_UAV();
    m_particleBuffer = nullptr;

    m_moduleBuffer->Clear_CS_SRV();
    m_moduleBuffer = nullptr;

    m_rWBuffer->Clear_CS_UAV();
    m_rWBuffer = nullptr;
}
} // namespace forest
