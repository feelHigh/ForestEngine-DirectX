#pragma once
#include "Entity.h"


namespace forest
{
enum class SB_TYPE
{
    READ_ONLY,  // SRV
    READ_WRITE, // SRV + UAV
};

class StructuredBuffer : public Entity
{
private:
    ComPtr<ID3D11Buffer> m_sB;
    ComPtr<ID3D11ShaderResourceView> m_sRV;
    ComPtr<ID3D11UnorderedAccessView> m_uAV;

    ComPtr<ID3D11Buffer> m_sB_Read;
    ComPtr<ID3D11Buffer> m_sB_Write;

    UINT m_elementSize;
    UINT m_elementCount;

    SB_TYPE m_type;
    bool m_bSysMemMove;

    UINT m_recentSRV; // last bound t-register slot (for Clear_CS_SRV)
    UINT m_recentUAV; // last bound u-register slot (for Clear_CS_UAV)

public:
    int Create(UINT _ElementSize, UINT _ElementCount, SB_TYPE _Type, bool _bSysMemMove = false, void* _pSysMem = nullptr);
    void UpdateData(UINT _RegisterNum);
    int UpdateData_CS_SRV(UINT _RegisterNum);
    int UpdateData_CS_UAV(UINT _RegisterNum);

    void Clear(UINT _RegisterNum);
    void Clear_CS_SRV();
    void Clear_CS_UAV();

    void SetData(void* _SysMem, UINT _ElementCount = 0);
    void GetData(void* _Dest, UINT _ElementCount = 0);

    UINT GetElementSize() const { return m_elementSize; }
    UINT GetElementCount() const { return m_elementCount; }
    UINT GetBufferSize() const { return m_elementSize * m_elementCount; }

    CLONE(StructuredBuffer);

public:
    StructuredBuffer();
    StructuredBuffer(const StructuredBuffer& origin);
    virtual ~StructuredBuffer();
};

} // namespace forest
