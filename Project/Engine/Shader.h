#pragma once
#include "Asset.h"


namespace forest
{
class Shader : public Asset
{
protected:
    ComPtr<ID3DBlob> m_errBlob;
    UINT m_compileFlags;

public:
    virtual int UpdateData() = 0;

    CLONE_DISABLE(Shader);

public:
    Shader(ASSET_TYPE _Type);
    virtual ~Shader();
};

} // namespace forest
