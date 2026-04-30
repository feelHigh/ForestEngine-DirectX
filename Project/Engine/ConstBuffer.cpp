#include "pch.h"
#include "ConstBuffer.h"

#include "Device.h"


namespace forest
{
ConstBuffer::ConstBuffer(CB_TYPE _Type)
    : m_desc{}
    , m_elementSize(0)
    , m_elementCount(0)
    , m_type(_Type)
{
}

ConstBuffer::~ConstBuffer()
{
}

int ConstBuffer::Create(UINT _ElementSize, UINT _ElementCount)
{
    m_elementSize = _ElementSize;
    m_elementCount = _ElementCount;

    m_desc.ByteWidth = m_elementSize * m_elementCount;
    m_desc.StructureByteStride = m_elementSize;
    m_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    // dynamic usage so CPU can map/write each frame
    m_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    m_desc.Usage = D3D11_USAGE_DYNAMIC;

    if (FAILED(DEVICE->CreateBuffer(&m_desc, nullptr, m_cB.GetAddressOf())))
    {
        MessageBox(nullptr, L"Failed to create constant buffer", L"ConstBuffer Create error", MB_OK);
        return E_FAIL;
    }

    return S_OK;
}

void ConstBuffer::SetData(void* _Src, UINT _ElementCount)
{
    if (0 == _ElementCount)
    {
        _ElementCount = m_elementCount;
    }

    // SystemMem -> GPUMem
    D3D11_MAPPED_SUBRESOURCE tSub = {};

    CONTEXT->Map(m_cB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &tSub);
    memcpy(tSub.pData, _Src, m_elementSize * _ElementCount);
    CONTEXT->Unmap(m_cB.Get(), 0);
}

void ConstBuffer::UpdateData()
{
    CONTEXT->VSSetConstantBuffers((UINT)m_type, 1, m_cB.GetAddressOf());
    CONTEXT->HSSetConstantBuffers((UINT)m_type, 1, m_cB.GetAddressOf());
    CONTEXT->DSSetConstantBuffers((UINT)m_type, 1, m_cB.GetAddressOf());
    CONTEXT->GSSetConstantBuffers((UINT)m_type, 1, m_cB.GetAddressOf());
    CONTEXT->PSSetConstantBuffers((UINT)m_type, 1, m_cB.GetAddressOf());
}

void ConstBuffer::UpdateData_CS()
{
    CONTEXT->CSSetConstantBuffers((UINT)m_type, 1, m_cB.GetAddressOf());
}
} // namespace forest
