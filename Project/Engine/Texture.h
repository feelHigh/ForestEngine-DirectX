#pragma once
#include "Asset.h"


namespace forest
{
class Texture : public Asset
{
private:
    ScratchImage m_image;            // System-memory image data (DirectXTex)
    ComPtr<ID3D11Texture2D> m_tex2D; // GPU-side texture resource
    D3D11_TEXTURE2D_DESC m_desc;     // Texture creation desc

    ComPtr<ID3D11RenderTargetView> m_rTV;   // Render target binding
    ComPtr<ID3D11DepthStencilView> m_dSV;   // Depth-stencil binding
    ComPtr<ID3D11ShaderResourceView> m_sRV; // Shader binding via texture register (t)
    ComPtr<ID3D11UnorderedAccessView> m_uAV; // Compute shader read/write binding via unordered register (u)

    UINT m_recentNum_SRV;
    UINT m_recentNum_UAV;

private:
    int Create(UINT _Width, UINT _Height, DXGI_FORMAT _pixelformat, UINT _BindFlag, D3D11_USAGE _Usage, const D3D11_DEPTH_STENCIL_VIEW_DESC* _dsvDesc,
               const D3D11_RENDER_TARGET_VIEW_DESC* _rtvDesc, const D3D11_SHADER_RESOURCE_VIEW_DESC* _srvDesc,
               const D3D11_UNORDERED_ACCESS_VIEW_DESC* _uavDesc);
    int Create(ComPtr<ID3D11Texture2D> _tex2D, const D3D11_DEPTH_STENCIL_VIEW_DESC* _dsvDesc, const D3D11_RENDER_TARGET_VIEW_DESC* _rtvDesc,
               const D3D11_SHADER_RESOURCE_VIEW_DESC* _srvDesc, const D3D11_UNORDERED_ACCESS_VIEW_DESC* _uavDesc);
    int CreateArrayTexture(const vector<Ptr<Texture>>& _vecTex, int _iMapLevel);

public:
    void GenerateMip(UINT _iMipLevel);

private:
    virtual int Save(const wstring& _strRelativePath) override;
    int Load(const wstring& _strFilePath, int _iMipLevel);
    virtual int Load(const wstring& _strFilePath) override;

public:
    void UpdateData(int _RegisterNum);

    int UpdateData_CS_SRV(int _RegisterNum);
    int UpdateData_CS_UAV(int _RegisterNum);

    static void Clear(int _iRegisterNum);
    void Clear_CS_SRV();
    void Clear_CS_UAV();

    UINT GetWidth() const { return m_desc.Width; }
    UINT GetHeight() const { return m_desc.Height; }

    UINT GetArraySize() const { return m_desc.ArraySize; }
    UINT GetRowPitch() const { return (UINT)m_image.GetImages()->rowPitch; }
    UINT GetSlicePitch() const { return (UINT)m_image.GetImages()->slicePitch; }

    ComPtr<ID3D11Texture2D> GetTex2D() const { return m_tex2D; }
    const D3D11_TEXTURE2D_DESC& GetDesc() const { return m_desc; }
    ComPtr<ID3D11RenderTargetView> GetRTV() const { return m_rTV; }
    ComPtr<ID3D11DepthStencilView> GetDSV() const { return m_dSV; }
    ComPtr<ID3D11ShaderResourceView> GetSRV() const { return m_sRV; }
    ComPtr<ID3D11UnorderedAccessView> GetUAV() const { return m_uAV; }

    tPixel* GetPixels();
    void CaptureTex();

    CLONE_DISABLE(Texture);

public:
    Texture(bool _bEngineAsset = false);
    virtual ~Texture();

    friend class AssetMgr;
};

} // namespace forest
