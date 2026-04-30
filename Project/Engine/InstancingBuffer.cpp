#include "pch.h"
#include "InstancingBuffer.h"

#include "Device.h"
#include "Material.h"
#include "AssetMgr.h"


namespace forest
{
InstancingBuffer::InstancingBuffer()
    : m_instancingBuffer(nullptr)
    , m_maxCount(10)
    , m_vecData{}
    , m_vecBoneMat{}
    , m_vecPrevBoneMat{}
    , m_boneBuffer(nullptr)
    , m_prevBoneBuffer(nullptr)
    , m_copyShader(nullptr)
{
    m_boneBuffer = new StructuredBuffer;
    m_prevBoneBuffer = new StructuredBuffer;
}

InstancingBuffer::~InstancingBuffer()
{
    if (nullptr != m_boneBuffer)
    {
        delete m_boneBuffer;
        m_boneBuffer = nullptr;
    }

    if (nullptr != m_prevBoneBuffer)
    {
        delete m_prevBoneBuffer;
        m_prevBoneBuffer = nullptr;
    }
}

void InstancingBuffer::init()
{
    D3D11_BUFFER_DESC tDesc = {
        .ByteWidth = sizeof(tInstancingData) * m_maxCount,
        .Usage = D3D11_USAGE_DYNAMIC,
        .BindFlags = D3D11_BIND_VERTEX_BUFFER,
        .CPUAccessFlags = D3D11_CPU_ACCESS_WRITE,
    };

    if (FAILED(DEVICE->CreateBuffer(&tDesc, NULL, &m_instancingBuffer)))
        assert(NULL);

    m_copyShader = (CopyBoneShader*)AssetMgr::GetInst()->FindAsset<ComputeShader>(L"CopyBoneCS").Get();
}

void InstancingBuffer::SetData()
{
    if (m_vecData.size() > m_maxCount)
    {
        Resize((UINT)m_vecData.size());
    }

    D3D11_MAPPED_SUBRESOURCE tMap = {};

    CONTEXT->Map(m_instancingBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &tMap);
    memcpy(tMap.pData, &m_vecData[0], sizeof(tInstancingData) * m_vecData.size());
    CONTEXT->Unmap(m_instancingBuffer.Get(), 0);

    // pack per-instance bone matrices into shared GPU buffers
    if (m_vecBoneMat.empty())
        return;

    UINT iBufferSize = (UINT)m_vecBoneMat.size() * m_vecBoneMat[0]->GetBufferSize();
    if (m_boneBuffer->GetBufferSize() < iBufferSize)
    {
        m_boneBuffer->Create(m_vecBoneMat[0]->GetElementSize(), m_vecBoneMat[0]->GetElementCount() * (UINT)m_vecBoneMat.size(), SB_TYPE::READ_WRITE,
                             false, nullptr);
        m_prevBoneBuffer->Create(m_vecPrevBoneMat[0]->GetElementSize(), m_vecPrevBoneMat[0]->GetElementCount() * (UINT)m_vecPrevBoneMat.size(),
                                 SB_TYPE::READ_WRITE, false, nullptr);
    }

    // dispatch CopyBone CS once per instance to fill the merged buffers
    UINT iBoneCount = m_vecBoneMat[0]->GetElementCount();
    m_copyShader->SetBoneCount(iBoneCount);

    for (UINT i = 0; i < (UINT)m_vecBoneMat.size(); ++i)
    {
        m_copyShader->SetRowIndex(i);
        m_copyShader->SetSourceBuffer(m_vecBoneMat[i]);
        m_copyShader->SetDestBuffer(m_boneBuffer);
        m_copyShader->Execute();

        // Prev Bone
        m_copyShader->SetSourceBuffer(m_vecPrevBoneMat[i]);
        m_copyShader->SetDestBuffer(m_prevBoneBuffer);
        m_copyShader->Execute();
    }

    // bind merged bone buffers to t31 (current) and t35 (previous)
    m_boneBuffer->UpdateData(31);
    m_prevBoneBuffer->UpdateData(35);
}

void InstancingBuffer::AddInstancingBoneMat(StructuredBuffer* _pBuffer, StructuredBuffer* _pPrevBuffer)
{
    m_vecBoneMat.push_back(_pBuffer);
    m_vecPrevBoneMat.push_back(_pPrevBuffer);
}

void InstancingBuffer::Resize(UINT _iCount)
{
    m_instancingBuffer = nullptr;

    m_maxCount = _iCount;

    D3D11_BUFFER_DESC tDesc = {
        .ByteWidth = sizeof(tInstancingData) * m_maxCount,
        .Usage = D3D11_USAGE_DYNAMIC,
        .BindFlags = D3D11_BIND_VERTEX_BUFFER,
        .CPUAccessFlags = D3D11_CPU_ACCESS_WRITE,
    };

    if (FAILED(DEVICE->CreateBuffer(&tDesc, NULL, &m_instancingBuffer)))
        assert(NULL);
}
} // namespace forest
