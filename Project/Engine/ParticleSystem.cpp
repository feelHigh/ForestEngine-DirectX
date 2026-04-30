#include "pch.h"
#include "ParticleSystem.h"

#include "Device.h"
#include "StructuredBuffer.h"

#include "TimeMgr.h"

#include "AssetMgr.h"
#include "Mesh.h"
#include "Material.h"

#include "components.h"


namespace forest
{
ParticleSystem::ParticleSystem()
    : RenderComponent(COMPONENT_TYPE::PARTICLESYSTEM)
    , m_particleBuffer(nullptr)
    , m_moduleBuffer(nullptr)
    , m_rWBuffer(nullptr)
    , m_maxParticleCount(1000)
    , m_module{}
    , m_cSParticleUpdate()
    , m_particleTex()
    , m_accTime(0)
{
    // Use dedicated point mesh and particle material
    SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"PointMesh"));
    SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"ParticleRenderMtrl"), 0);

    // Structured buffer storing particles
    m_particleBuffer = new StructuredBuffer;
    m_particleBuffer->Create(sizeof(tParticle), m_maxParticleCount, SB_TYPE::READ_WRITE, true);

    // Structured buffer storing the particle module
    m_moduleBuffer = new StructuredBuffer;
    m_moduleBuffer->Create(sizeof(tParticleModule), 1, SB_TYPE::READ_ONLY, true);

    // Read-write structured buffer for spawn-count exchange
    m_rWBuffer = new StructuredBuffer;
    m_rWBuffer->Create(sizeof(tSpawnCount), 1, SB_TYPE::READ_WRITE, true);

    // Reference the particle update compute shader
    m_cSParticleUpdate = (ParticleUpdate*)AssetMgr::GetInst()->FindAsset<ComputeShader>(L"ParticleUpdateShader").Get();

    // Module defaults
    // Spawn module
    m_module.vSpawnColor = Vec4(0.f, 0.f, 0.f, 1.f);
    m_module.vSpawnMinScale = Vec4(50.f, 50.f, 1.f, 1.f);
    m_module.vSpawnMaxScale = Vec4(50.f, 50.f, 1.f, 1.f);

    m_module.MinLife = 5.f;
    m_module.MaxLife = 5.f;

    m_module.MinMass = 1.f;
    m_module.MaxMass = 1.f;

    m_module.SpawnRate = 10;
    m_module.SpaceType = 0; // Local Space

    m_module.SpawnShape = 0; // Sphere
    m_module.Radius = 1.f;
    m_module.vSpawnBoxScale = Vec4(1.f, 1.f, 1.f, 1.f);

    // Scale module
    m_module.vScaleRatio = Vec4(1.f, 1.f, 1.f, 1.f);

    // Add Velocity module
    m_module.AddVelocityType = 0; // From Center
    m_module.MinSpeed = 100.f;
    m_module.MaxSpeed = 100.f;
    m_module.FixedAngle = 180.f;
    m_module.vFixedDirection = Vec4(0.f, 0.f, 0.f, 1.f);

    // Spiral Velocity module
    m_module.SpiralVelocityAxis = 1; // Y
    m_module.SpiralVelocityAxisSpeed = 100.f;
    m_module.SpiralVelocityStartRadius = 1.f;
    m_module.SpiralVelocityEndRadius = 5.f;
    m_module.SpiralVelocityRotateSpeed = 0.1f;

    // Noise Force module
    m_module.NoiseForceScale = 100.f;
    m_module.NoiseForceTerm = 1.f;

    // Render module
    m_module.VelocityAlignment = 0; // Off
    m_module.AlphaBasedLife = 0;    // Off
    m_module.AlphaMaxAge = 1.f;

    SetFrustumCheck(false);
    SetCastShadow(false);
}

ParticleSystem::ParticleSystem(const ParticleSystem& origin)
    : RenderComponent(origin)
    , m_particleBuffer(nullptr)
    , m_moduleBuffer(nullptr)
    , m_rWBuffer(nullptr)
    , m_maxParticleCount(origin.m_maxParticleCount)
    , m_module(origin.m_module)
    , m_cSParticleUpdate(origin.m_cSParticleUpdate)
    , m_particleTex(origin.m_particleTex)
    , m_accTime(origin.m_accTime)
{
    if (nullptr != origin.m_particleBuffer)
        m_particleBuffer = origin.m_particleBuffer->Clone();

    if (nullptr != origin.m_moduleBuffer)
        m_moduleBuffer = origin.m_moduleBuffer->Clone();

    if (nullptr != origin.m_rWBuffer)
        m_rWBuffer = origin.m_rWBuffer->Clone();
}

ParticleSystem::~ParticleSystem()
{
    if (nullptr != m_particleBuffer)
    {
        delete m_particleBuffer;
        m_particleBuffer = nullptr;
    }

    if (nullptr != m_moduleBuffer)
    {
        delete m_moduleBuffer;
        m_moduleBuffer = nullptr;
    }

    if (nullptr != m_rWBuffer)
    {
        delete m_rWBuffer;
        m_rWBuffer = nullptr;
    }
}

void ParticleSystem::finaltick()
{
    RenderComponent::finaltick();

    m_accTime += DT_ENGINE;

    if ((1.f / m_module.SpawnRate) < m_accTime)
    {
        // Number of particles to spawn: accumulated time divided by spawn interval
        float fSpawnCount = m_accTime / (1.f / m_module.SpawnRate);

        // Carry the remaining sub-interval into the next tick
        m_accTime -= (1.f / m_module.SpawnRate) * floorf(fSpawnCount);

        tSpawnCount count = {};
        count.SpawnCount = (int)fSpawnCount;
        m_rWBuffer->SetData(&count);
    }
    else
    {
        tSpawnCount count = tSpawnCount{
            0,
        };
        m_rWBuffer->SetData(&count);
    }

    // Update particle module buffer
    m_moduleBuffer->SetData(&m_module);
    m_moduleBuffer->UpdateData_CS_SRV(20);

    // Dispatch the particle update compute shader
    m_cSParticleUpdate->SetParticleBuffer(m_particleBuffer);
    m_cSParticleUpdate->SetModuleBuffer(m_moduleBuffer);
    m_cSParticleUpdate->SetRWBuffer(m_rWBuffer);
    m_cSParticleUpdate->SetParticleWorldPos(GetTransform()->GetWorldPos());

    m_cSParticleUpdate->Execute();
}

void ParticleSystem::UpdateData()
{
    // Push view/proj
    GetTransform()->UpdateData();

    // Bind particle buffers
    m_particleBuffer->UpdateData(20);
    m_moduleBuffer->UpdateData(21);

    // Render all particles via instancing
    GetMaterial(0)->SetTexParam(TEX_0, m_particleTex);
    GetMaterial(0)->UpdateData();

    if (GetAnimator2D())
        GetAnimator2D()->UpdateData();
}

void ParticleSystem::render()
{
    UpdateData();

    GetMesh()->render_IndexedInstanced(m_maxParticleCount);

    // Unbind buffers used during render
    m_particleBuffer->Clear(20);
    m_moduleBuffer->Clear(21);

    if (GetAnimator2D())
        GetAnimator2D()->Clear();
}

void ParticleSystem::render(Ptr<Material> _mtrl)
{
    // Push view/proj
    GetTransform()->UpdateData();

    // Bind particle buffers
    m_particleBuffer->UpdateData(20);
    m_moduleBuffer->UpdateData(21);

    // Render all particles via instancing
    _mtrl->SetTexParam(TEX_0, m_particleTex);
    _mtrl->UpdateData();

    GetMesh()->render_IndexedInstanced(m_maxParticleCount);

    // Unbind buffers used during render
    m_particleBuffer->Clear(20);
    m_moduleBuffer->Clear(21);

    if (GetAnimator2D())
        GetAnimator2D()->Clear();
}

void ParticleSystem::render(UINT _Subset)
{
    render();
}

UINT ParticleSystem::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += RenderComponent::SaveToLevelFile(_File);

    fwrite(&m_maxParticleCount, sizeof(UINT), 1, _File);
    fwrite(&m_module, sizeof(tParticleModule), 1, _File);

    MemoryByte += SaveAssetRef<ComputeShader>(m_cSParticleUpdate.Get(), _File);
    MemoryByte += SaveAssetRef<Texture>(m_particleTex.Get(), _File);

    MemoryByte += sizeof(UINT);
    MemoryByte += sizeof(tParticleModule);

    return MemoryByte;
}

UINT ParticleSystem::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += RenderComponent::LoadFromLevelFile(_File);

    fread(&m_maxParticleCount, sizeof(UINT), 1, _File);
    m_particleBuffer->Create(sizeof(tParticle), m_maxParticleCount, SB_TYPE::READ_WRITE, true);
    fread(&m_module, sizeof(tParticleModule), 1, _File);

    bool bAssetExist = 0;
    fread(&bAssetExist, sizeof(bool), 1, _File);
    MemoryByte += sizeof(bool);

    if (bAssetExist)
    {
        wstring strKey, strRelativePath;
        MemoryByte += LoadWStringFromFile(strKey, _File);
        MemoryByte += LoadWStringFromFile(strRelativePath, _File);

        m_cSParticleUpdate = (ParticleUpdate*)AssetMgr::GetInst()->FindAsset<ComputeShader>(strKey).Get();
    }

    MemoryByte += LoadAssetRef<Texture>(m_particleTex, _File);

    MemoryByte += sizeof(UINT);
    MemoryByte += sizeof(tParticleModule);

    return MemoryByte;
}

} // namespace forest
