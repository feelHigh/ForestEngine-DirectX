#pragma once


namespace forest
{
class ConstBuffer;

// GPU control via DirectX 11
class Device : public Singleton<Device>
{
    SINGLE(Device);

private:
    HWND m_hRenderWnd;
    Vec2 m_vRenderResolution;

    ComPtr<ID3D11Device> m_device;         // GPU memory and object creation
    ComPtr<ID3D11DeviceContext> m_context; // GPU rendering commands

    ComPtr<IDXGISwapChain> m_swapChain; // swap chain (output buffer)

    ComPtr<ID3D11RasterizerState> m_arrRS[(UINT)RS_TYPE::END];
    ComPtr<ID3D11DepthStencilState> m_arrDS[(UINT)DS_TYPE::END];
    ComPtr<ID3D11BlendState> m_arrBS[(UINT)BS_TYPE::END];

    ComPtr<ID3D11SamplerState> m_arrSS[(UINT)SS_TYPE::END]; // Sampler

    ConstBuffer* m_arrCB[(UINT)CB_TYPE::END]; // Constant Buffer

public:
    int init(HWND _hWnd, Vec2 _vResolution);
    void Present();

    ID3D11Device* GetDevice() const { return m_device.Get(); }
    ID3D11DeviceContext* GetContext() const { return m_context.Get(); }

    ConstBuffer* GetConstBuffer(CB_TYPE _type) const { return m_arrCB[(UINT)_type]; }
    Vec2 GetRenderResolution() const { return m_vRenderResolution; }

    ComPtr<ID3D11RasterizerState> GetRSState(RS_TYPE _Type) const { return m_arrRS[(UINT)_Type]; }
    ComPtr<ID3D11DepthStencilState> GetDSState(DS_TYPE _Type) const { return m_arrDS[(UINT)_Type]; }
    ComPtr<ID3D11BlendState> GetBSState(BS_TYPE _Type) const { return m_arrBS[(UINT)_Type]; }

public:
    void Resize(Vec2 resolution);
    void SetViewport(float _Width, float _Height);

private:
    int CreateSwapChain();
    int CreateBuffer();
    int CreateRasterizerState();
    int CreateDepthStencilState();
    int CreateBlendState();
    int CreateConstBuffer();
    int CreateSamplerState();
};

} // namespace forest
