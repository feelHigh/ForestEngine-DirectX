#pragma once
#include "Entity.h"


namespace forest
{
class ConstBuffer : public Entity
{
private:
    D3D11_BUFFER_DESC m_desc;
    ComPtr<ID3D11Buffer> m_cB;

    UINT m_elementSize;
    UINT m_elementCount;

    CB_TYPE m_type;

public:
    int Create(UINT _ElementSize, UINT _ElementCount);
    void SetData(void* _Src, UINT _ElementCount = 0);
    void UpdateData();
    void UpdateData_CS();

    CLONE_DISABLE(ConstBuffer);

public:
    ConstBuffer(CB_TYPE _Type);
    virtual ~ConstBuffer();
};

} // namespace forest
