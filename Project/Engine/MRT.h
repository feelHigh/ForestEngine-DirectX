#pragma once
#include "Entity.h"


namespace forest
{
class MRT : public Entity
{
private:
    Ptr<Texture> m_arrRTTex[8];
    ID3D11RenderTargetView* m_arrRTView[8];
    Vec4 m_arrClearColor[8];

    UINT m_rTCount;

    Ptr<Texture> m_dSTex;

    D3D11_VIEWPORT m_tViewPort;

public:
    void Create(Ptr<Texture>* _pArrTex, Vec4* _ClearColor, UINT _RTCount, Ptr<Texture> _DSTex);

    void OMSet();
    void Clear();

    Ptr<Texture> GetRenderTargetTex(UINT _Idx) const { return m_arrRTTex[_Idx]; }
    ID3D11RenderTargetView* const* GetRenderTargetView() const { return m_arrRTView; }
    Ptr<Texture> GetDepthStencilTex() const { return m_dSTex; }
    const D3D11_VIEWPORT& GetViewPort() const { return m_tViewPort; }

    UINT GetRTCount() const { return m_rTCount; }

    CLONE_DISABLE(MRT);

public:
    MRT();
    virtual ~MRT();
};

} // namespace forest
