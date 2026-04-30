#include "pch.h"
#include "StructuredBuffer.h"

#include "Device.h"


namespace forest
{
StructuredBuffer::StructuredBuffer()
    : m_elementSize(0)
    , m_elementCount(0)
    , m_type(SB_TYPE::READ_ONLY)
    , m_bSysMemMove(false)
    , m_recentSRV(0)
    , m_recentUAV(0)
{
}

StructuredBuffer::StructuredBuffer(const StructuredBuffer& origin)
    : Entity(origin)
    , m_elementSize(origin.m_elementSize)
    , m_elementCount(origin.m_elementCount)
    , m_type(origin.m_type)
    , m_bSysMemMove(origin.m_bSysMemMove)
    , m_recentSRV(0)
    , m_recentUAV(0)
{
    Create(m_elementSize, m_elementCount, m_type, m_bSysMemMove);
}

StructuredBuffer::~StructuredBuffer()
{
}

int StructuredBuffer::Create(UINT _ElementSize, UINT _ElementCount, SB_TYPE _Type, bool _bSysMemMove, void* _pSysMem)
{
    // structured-buffer element size must be a multiple of 16
    if (0 != _ElementSize % 16)
    {
        assert(nullptr);
        return E_FAIL;
    }

    m_sB = nullptr;
    m_sRV = nullptr;
    m_uAV = nullptr;
    m_sB_Read = nullptr;
    m_sB_Write = nullptr;

    m_elementSize = _ElementSize;
    m_elementCount = _ElementCount;
    m_type = _Type;
    m_bSysMemMove = _bSysMemMove;

    D3D11_BUFFER_DESC tDesc = {};
    tDesc.ByteWidth = m_elementSize * m_elementCount;

    if (SB_TYPE::READ_ONLY == m_type)
        tDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    else if (SB_TYPE::READ_WRITE == m_type)
        tDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;

    tDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
    tDesc.StructureByteStride = m_elementSize;

    tDesc.CPUAccessFlags = 0;
    tDesc.Usage = D3D11_USAGE_DEFAULT;

    HRESULT hr = E_FAIL;
    if (nullptr == _pSysMem)
    {
        hr = DEVICE->CreateBuffer(&tDesc, nullptr, m_sB.GetAddressOf());
    }
    else
    {
        D3D11_SUBRESOURCE_DATA tSub = {};
        tSub.pSysMem = _pSysMem;
        hr = DEVICE->CreateBuffer(&tDesc, &tSub, m_sB.GetAddressOf());
    }

    if (FAILED(hr))
        return E_FAIL;

    // create Shader Resource View
    D3D11_SHADER_RESOURCE_VIEW_DESC SRVDesc = {};
    SRVDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
    SRVDesc.Buffer.NumElements = m_elementCount;

    hr = DEVICE->CreateShaderResourceView(m_sB.Get(), &SRVDesc, m_sRV.GetAddressOf());
    if (FAILED(hr))
        return E_FAIL;

    // create Unordered Access View for READ_WRITE buffers
    if (SB_TYPE::READ_WRITE == m_type)
    {
        D3D11_UNORDERED_ACCESS_VIEW_DESC UAVDesc = {};
        UAVDesc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
        UAVDesc.Buffer.NumElements = m_elementCount;

        hr = DEVICE->CreateUnorderedAccessView(m_sB.Get(), &UAVDesc, m_uAV.GetAddressOf());
        if (FAILED(hr))
            return E_FAIL;
    }

    if (m_bSysMemMove)
    {
        // CPU-write staging buffer (SysMem -> GPU)
        tDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        tDesc.Usage = D3D11_USAGE_DYNAMIC;
        tDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        hr = DEVICE->CreateBuffer(&tDesc, nullptr, m_sB_Write.GetAddressOf());

        // CPU-read staging buffer (GPU -> SysMem)
        tDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        tDesc.Usage = D3D11_USAGE_DEFAULT;
        hr = DEVICE->CreateBuffer(&tDesc, nullptr, m_sB_Read.GetAddressOf());
    }

    return S_OK;
}

void StructuredBuffer::UpdateData(UINT _RegisterNum)
{
    CONTEXT->VSSetShaderResources(_RegisterNum, 1, m_sRV.GetAddressOf());
    CONTEXT->HSSetShaderResources(_RegisterNum, 1, m_sRV.GetAddressOf());
    CONTEXT->DSSetShaderResources(_RegisterNum, 1, m_sRV.GetAddressOf());
    CONTEXT->GSSetShaderResources(_RegisterNum, 1, m_sRV.GetAddressOf());
    CONTEXT->PSSetShaderResources(_RegisterNum, 1, m_sRV.GetAddressOf());
}

int StructuredBuffer::UpdateData_CS_SRV(UINT _RegisterNum)
{
    if (nullptr == m_sRV)
        return E_FAIL;

    m_recentSRV = _RegisterNum;

    CONTEXT->CSSetShaderResources(_RegisterNum, 1, m_sRV.GetAddressOf());
    return S_OK;
}

int StructuredBuffer::UpdateData_CS_UAV(UINT _RegisterNum)
{
    if (nullptr == m_uAV)
        return E_FAIL;

    m_recentUAV = _RegisterNum;

    UINT i = -1;
    CONTEXT->CSSetUnorderedAccessViews(_RegisterNum, 1, m_uAV.GetAddressOf(), &i);
    return S_OK;
}

void StructuredBuffer::Clear(UINT _RegisterNum)
{
    ID3D11ShaderResourceView* pSRV = nullptr;

    CONTEXT->VSSetShaderResources(_RegisterNum, 1, &pSRV);
    CONTEXT->HSSetShaderResources(_RegisterNum, 1, &pSRV);
    CONTEXT->DSSetShaderResources(_RegisterNum, 1, &pSRV);
    CONTEXT->GSSetShaderResources(_RegisterNum, 1, &pSRV);
    CONTEXT->PSSetShaderResources(_RegisterNum, 1, &pSRV);
}

void StructuredBuffer::Clear_CS_SRV()
{
    ID3D11ShaderResourceView* pSRV = nullptr;

    CONTEXT->CSSetShaderResources(m_recentSRV, 1, &pSRV);
}

void StructuredBuffer::Clear_CS_UAV()
{
    ID3D11UnorderedAccessView* pUAV = nullptr;

    UINT i = -1;
    CONTEXT->CSSetUnorderedAccessViews(m_recentUAV, 1, &pUAV, &i);
}

void StructuredBuffer::SetData(void* _SysMem, UINT _ElementCount)
{
    if (nullptr == _SysMem || !m_bSysMemMove)
        return;

    if (0 == _ElementCount)
        _ElementCount = m_elementCount;

    // grow buffer if incoming data exceeds current capacity
    if (m_elementCount < _ElementCount)
    {
        Create(m_elementSize, _ElementCount, m_type, m_bSysMemMove, nullptr);
    }

    D3D11_MAPPED_SUBRESOURCE tSub = {};
    CONTEXT->Map(m_sB_Write.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &tSub);
    memcpy(tSub.pData, _SysMem, m_elementSize * _ElementCount);
    CONTEXT->Unmap(m_sB_Write.Get(), 0);

    // Write Buffer -> Main Buffer
    CONTEXT->CopyResource(m_sB.Get(), m_sB_Write.Get());
}

void StructuredBuffer::GetData(void* _Dest, UINT _ElementCount)
{
    if (!m_bSysMemMove)
    {
        assert(nullptr);
        return;
    }

    if (0 == _ElementCount)
        _ElementCount = m_elementCount;

    // Min Buffer -> Read Buffer
    CONTEXT->CopyResource(m_sB_Read.Get(), m_sB.Get());

    D3D11_MAPPED_SUBRESOURCE tSub = {};
    CONTEXT->Map(m_sB_Read.Get(), 0, D3D11_MAP_READ, 0, &tSub);
    memcpy(_Dest, tSub.pData, m_elementSize * _ElementCount);
    CONTEXT->Unmap(m_sB_Read.Get(), 0);
}

} // namespace forest
