#include "pch.h"
#include "MRT.h"
#include "Device.h"


namespace forest
{
MRT::MRT()
    : m_arrRTTex{}
    , m_arrRTView{}
    , m_arrClearColor{}
    , m_rTCount(0)
    , m_dSTex(nullptr)
    , m_tViewPort()
{
}

MRT::~MRT()
{
}

void MRT::Create(Ptr<Texture>* _pArrTex, Vec4* _ClearColor, UINT _RTCount, Ptr<Texture> _DSTex)
{
    if (_RTCount <= 0 || _RTCount > 8)
    {
        assert(nullptr);
        return;
    }

    m_rTCount = _RTCount;

    for (size_t i = 0; i < m_rTCount; i++)
    {
        m_arrRTTex[i] = _pArrTex[i];
        m_arrRTView[i] = m_arrRTTex[i]->GetRTV().Get();
        m_arrClearColor[i] = _ClearColor[i];
    }

    m_dSTex = _DSTex;

    m_tViewPort.TopLeftX = 0;
    m_tViewPort.TopLeftY = 0;

    m_tViewPort.Width = (float)m_arrRTTex[0]->GetWidth();
    m_tViewPort.Height = (float)m_arrRTTex[0]->GetHeight();

    m_tViewPort.MinDepth = 0;
    m_tViewPort.MaxDepth = 1;
}

void MRT::OMSet()
{
    if (nullptr != m_dSTex)
    {
        CONTEXT->OMSetRenderTargets(m_rTCount, m_arrRTView, m_dSTex->GetDSV().Get());
    }
    else
    {
        CONTEXT->OMSetRenderTargets(m_rTCount, m_arrRTView, nullptr);
    }

    CONTEXT->RSSetViewports(1, &m_tViewPort);
}

void MRT::Clear()
{
    for (UINT i = 0; i < m_rTCount; ++i)
    {
        CONTEXT->ClearRenderTargetView(m_arrRTTex[i]->GetRTV().Get(), m_arrClearColor[i]);
    }

    if (nullptr != m_dSTex)
    {
        CONTEXT->ClearDepthStencilView(m_dSTex->GetDSV().Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.f, 0);
    }
}

} // namespace forest
