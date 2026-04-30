#include "pch.h"
#include "Texture.h"

#include "Device.h"
#include "AssetMgr.h"


namespace forest
{
Texture::Texture(bool _bEngineAsset)
    : Asset(ASSET_TYPE::TEXTURE, _bEngineAsset)
    , m_desc{}
    , m_recentNum_SRV(0)
    , m_recentNum_UAV(0)
{
}

Texture::~Texture()
{
}

int Texture::Save(const wstring& _strRelativePath)
{
    if (IsEngineAsset())
        return E_FAIL;

    wstring strFilePath = PathMgr::GetContentPath();
    strFilePath += _strRelativePath;

    // Capture from GPU memory to a system-memory ScratchImage
    CaptureTexture(DEVICE, CONTEXT, m_tex2D.Get(), m_image);

    HRESULT hr = S_OK;
    size_t arrsize = m_image.GetMetadata().arraySize;

    // Has mipmaps: copy only the top mip into a temp 1-mip texture before saving
    if (1 < m_desc.MipLevels)
    {
        D3D11_TEXTURE2D_DESC texdesc = {};
        texdesc = m_desc;
        texdesc.MipLevels = 1;

        ComPtr<ID3D11Texture2D> pCopyTex2D;
        HRESULT hr = DEVICE->CreateTexture2D(&texdesc, nullptr, pCopyTex2D.GetAddressOf());

        for (int i = 0; i < (int)m_desc.ArraySize; ++i)
        {
            // m_tex2D ==> pCopyTex2D
            UINT iDestSubresIdx = D3D11CalcSubresource(0, i, 1);
            UINT iSrcSubresIdx = D3D11CalcSubresource(0, i, MAX_MIP);

            CONTEXT->CopySubresourceRegion(pCopyTex2D.Get(), iDestSubresIdx, 0, 0, 0, m_tex2D.Get(), iSrcSubresIdx, nullptr);
        }

        ScratchImage tempimage;
        CaptureTexture(DEVICE, CONTEXT, pCopyTex2D.Get(), tempimage);

        if (1 < arrsize)
        {
            hr = SaveToDDSFile(tempimage.GetImages(), arrsize, tempimage.GetMetadata(), DDS_FLAGS::DDS_FLAGS_NONE, strFilePath.c_str());
        }
        else
        {
            hr = SaveToWICFile(*(tempimage.GetImages()), WIC_FLAGS_NONE, GetWICCodec(static_cast<WICCodecs>(WICCodecs::WIC_CODEC_PNG)),
                               strFilePath.c_str());
        }
    }

    // Single-level (top mip only): save the captured image directly
    else
    {
        if (1 < arrsize)
        {
            hr = SaveToDDSFile(m_image.GetImages(), arrsize, m_image.GetMetadata(), DDS_FLAGS::DDS_FLAGS_NONE, strFilePath.c_str());
        }
        else
        {
            hr = SaveToWICFile(*(m_image.GetImages()), WIC_FLAGS_NONE, GetWICCodec(static_cast<WICCodecs>(WICCodecs::WIC_CODEC_PNG)),
                               strFilePath.c_str());
        }
    }

    return hr;
}

int Texture::Load(const wstring& _strFilePath, int _iMipLevel)
{
    wchar_t strBuff[50] = {};
    _wsplitpath_s(_strFilePath.c_str(), 0, 0, 0, 0, 0, 0, strBuff, 50);
    wstring strExt = strBuff;

    HRESULT hRet = S_OK;

    if (strExt == L".dds" || strExt == L".DDS")
    {
        // .dds .DDS
        hRet = LoadFromDDSFile(_strFilePath.c_str(), DDS_FLAGS_FORCE_RGB, nullptr, m_image);
    }
    else if (strExt == L".tga" || strExt == L".TGA")
    {
        // .tga .TGA
        hRet = LoadFromTGAFile(_strFilePath.c_str(), nullptr, m_image);
    }
    else
    {
        // .png .jpg .jpeg .bmp
        hRet = LoadFromWICFile(_strFilePath.c_str(), WIC_FLAGS_NONE, nullptr, m_image);
    }

    if (FAILED(hRet))
    {
        wstring strErr = std::format(L"Error code : {}", hRet);
        MessageBox(nullptr, strErr.c_str(), L"Texture load failed", MB_OK);
        return hRet;
    }

    m_desc.Format = m_image.GetMetadata().format;

    if (m_image.GetMetadata().IsCubemap())
    {
        m_desc.MipLevels = 1; // 0 means allocate space for the full mip chain
        m_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        m_desc.MiscFlags = D3D11_RESOURCE_MISC_TEXTURECUBE;
    }
    else
    {
        m_desc.MipLevels = _iMipLevel; // 0 means allocate space for the full mip chain
        m_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        m_desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    }

    m_desc.ArraySize = (UINT)m_image.GetMetadata().arraySize;

    m_desc.SampleDesc.Count = 1;
    m_desc.SampleDesc.Quality = 0;

    m_desc.Usage = D3D11_USAGE_DEFAULT;
    m_desc.CPUAccessFlags = 0;

    m_desc.Width = (UINT)m_image.GetMetadata().width;
    m_desc.Height = (UINT)m_image.GetMetadata().height;

    HRESULT hr = DEVICE->CreateTexture2D(&m_desc, nullptr, m_tex2D.GetAddressOf());

    // Upload top-mip data into each array slice
    for (UINT i = 0; i < m_desc.ArraySize; ++i)
    {
        // Push pixel data to GPU (includes mip chain)
        UINT iSubresIdx = D3D11CalcSubresource(0, i, m_desc.MipLevels);

        CONTEXT->UpdateSubresource(m_tex2D.Get(), iSubresIdx, nullptr, m_image.GetImage(0, i, 0)->pixels, (UINT)m_image.GetImage(0, i, 0)->rowPitch,
                                   (UINT)m_image.GetImage(0, i, 0)->slicePitch);
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC viewdesc = {};
    viewdesc.Format = m_desc.Format;

    if (m_image.GetMetadata().IsCubemap())
    {
        viewdesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
    }
    else if (1 < m_desc.ArraySize)
    {
        viewdesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
    }
    else
    {
        viewdesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    }

    if (1 < m_desc.ArraySize)
    {
        viewdesc.Texture2DArray.ArraySize = m_desc.ArraySize;
        viewdesc.Texture2DArray.MipLevels = m_desc.MipLevels;
        viewdesc.Texture2DArray.MostDetailedMip = 0;
    }
    else
    {
        viewdesc.Texture2DArray.ArraySize = 1;
        viewdesc.Texture2D.MipLevels = m_desc.MipLevels;
        viewdesc.Texture2D.MostDetailedMip = 0;
    }

    DEVICE->CreateShaderResourceView(m_tex2D.Get(), &viewdesc, m_sRV.GetAddressOf());

    // Generate mip chain on GPU (skip for cubemaps)
    if (false == m_image.GetMetadata().IsCubemap())
    {
        CONTEXT->GenerateMips(m_sRV.Get());
    }

    m_tex2D->GetDesc(&m_desc);

    return S_OK;
}

int Texture::Load(const wstring& _strFilePath)
{
    // Extract file extension
    wchar_t szExt[20] = {};
    _wsplitpath_s(_strFilePath.c_str(), nullptr, 0, nullptr, 0, nullptr, 0, szExt, 20);

    HRESULT hr = S_OK;

    if (!wcscmp(szExt, L".dds") || !wcscmp(szExt, L".DDS"))
    {
        hr = LoadFromDDSFile(_strFilePath.c_str(), DDS_FLAGS_NONE, nullptr, m_image);
    }
    else if (!wcscmp(szExt, L".tga") || !wcscmp(szExt, L".TGA"))
    {
        hr = LoadFromTGAFile(_strFilePath.c_str(), nullptr, m_image);
    }
    else
    {
        // png, bmp, jpg, jpeg
        hr = LoadFromWICFile(_strFilePath.c_str(), WIC_FLAGS_NONE, nullptr, m_image);
    }

    if (FAILED(hr))
    {
        return E_FAIL;
    }

    // 1) Create ID3D11Texture2D 2) upload ScratchImage data 3) create SRV
    hr = CreateShaderResourceView(DEVICE, m_image.GetImages(), m_image.GetImageCount(), m_image.GetMetadata(), m_sRV.GetAddressOf());

    // Recover the underlying ID3D11Texture2D from the SRV
    m_sRV->GetResource((ID3D11Resource**)m_tex2D.GetAddressOf());

    // Read back the desc that was used to create the texture
    m_tex2D->GetDesc(&m_desc);

    return S_OK;
}

void Texture::UpdateData(int _RegisterNum)
{
    CONTEXT->VSSetShaderResources(_RegisterNum, 1, m_sRV.GetAddressOf());
    CONTEXT->HSSetShaderResources(_RegisterNum, 1, m_sRV.GetAddressOf());
    CONTEXT->DSSetShaderResources(_RegisterNum, 1, m_sRV.GetAddressOf());
    CONTEXT->GSSetShaderResources(_RegisterNum, 1, m_sRV.GetAddressOf());
    CONTEXT->PSSetShaderResources(_RegisterNum, 1, m_sRV.GetAddressOf());
}

int Texture::UpdateData_CS_SRV(int _RegisterNum)
{
    if (nullptr == m_sRV)
        return E_FAIL;

    m_recentNum_SRV = _RegisterNum;

    CONTEXT->CSSetShaderResources(_RegisterNum, 1, m_sRV.GetAddressOf());
    return S_OK;
}

int Texture::UpdateData_CS_UAV(int _RegisterNum)
{
    if (nullptr == m_uAV)
        return E_FAIL;

    m_recentNum_UAV = _RegisterNum;

    UINT i = -1;
    CONTEXT->CSSetUnorderedAccessViews(_RegisterNum, 1, m_uAV.GetAddressOf(), &i);
    return S_OK;
}

void Texture::Clear(int _iRegisterNum)
{
    static Ptr<Texture> pMissingTex = AssetMgr::GetInst()->Load<Texture>(L"Texture/missing_texture.png", L"Texture/missing_texture.png");
    ID3D11ShaderResourceView* pSRV = nullptr;

    if (TEX_0 <= _iRegisterNum && TEX_5 >= _iRegisterNum)
        pSRV = pMissingTex->GetSRV().Get();

    CONTEXT->VSSetShaderResources(_iRegisterNum, 1, &pSRV);
    CONTEXT->HSSetShaderResources(_iRegisterNum, 1, &pSRV);
    CONTEXT->DSSetShaderResources(_iRegisterNum, 1, &pSRV);
    CONTEXT->GSSetShaderResources(_iRegisterNum, 1, &pSRV);
    CONTEXT->PSSetShaderResources(_iRegisterNum, 1, &pSRV);
}

void Texture::Clear_CS_SRV()
{
    ID3D11ShaderResourceView* pSRV = nullptr;
    CONTEXT->CSSetShaderResources(m_recentNum_SRV, 1, &pSRV);
}

void Texture::Clear_CS_UAV()
{
    ID3D11UnorderedAccessView* pUAV = nullptr;
    UINT i = -1;
    CONTEXT->CSSetUnorderedAccessViews(m_recentNum_UAV, 1, &pUAV, &i);
}

int Texture::Create(UINT _Width, UINT _Height, DXGI_FORMAT _pixelformat, UINT _BindFlag, D3D11_USAGE _Usage,
                     const D3D11_DEPTH_STENCIL_VIEW_DESC* _dsvDesc, const D3D11_RENDER_TARGET_VIEW_DESC* _rtvDesc,
                     const D3D11_SHADER_RESOURCE_VIEW_DESC* _srvDesc, const D3D11_UNORDERED_ACCESS_VIEW_DESC* _uavDesc)
{
    m_desc.Format = _pixelformat;

    // Must match the render target resolution
    m_desc.Width = _Width;
    m_desc.Height = _Height;
    m_desc.ArraySize = 1;

    m_desc.BindFlags = _BindFlag;
    m_desc.Usage = _Usage;

    if (D3D11_USAGE::D3D11_USAGE_DYNAMIC == _Usage)
        m_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    else if (D3D11_USAGE::D3D11_USAGE_STAGING == _Usage)
        m_desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

    m_desc.MipLevels = 1; // Top mip only
    m_desc.SampleDesc.Count = 1;
    m_desc.SampleDesc.Quality = 0;

    if (FAILED(DEVICE->CreateTexture2D(&m_desc, nullptr, m_tex2D.GetAddressOf())))
    {
        return E_FAIL;
    }

    // Create views matching the bind flags
    if (m_desc.BindFlags & D3D11_BIND_DEPTH_STENCIL)
    {
        if (FAILED(DEVICE->CreateDepthStencilView(m_tex2D.Get(), _dsvDesc, m_dSV.GetAddressOf())))
        {
            return E_FAIL;
        }
    }

    if (m_desc.BindFlags & D3D11_BIND_RENDER_TARGET)
    {
        if (FAILED(DEVICE->CreateRenderTargetView(m_tex2D.Get(), _rtvDesc, m_rTV.GetAddressOf())))
        {
            return E_FAIL;
        }
    }

    if (m_desc.BindFlags & D3D11_BIND_SHADER_RESOURCE)
    {
        if (FAILED(DEVICE->CreateShaderResourceView(m_tex2D.Get(), _srvDesc, m_sRV.GetAddressOf())))
        {
            return E_FAIL;
        }
    }

    if (m_desc.BindFlags & D3D11_BIND_UNORDERED_ACCESS)
    {
        if (FAILED(DEVICE->CreateUnorderedAccessView(m_tex2D.Get(), _uavDesc, m_uAV.GetAddressOf())))
        {
            return E_FAIL;
        }
    }

    return S_OK;
}

int Texture::Create(ComPtr<ID3D11Texture2D> _tex2D, const D3D11_DEPTH_STENCIL_VIEW_DESC* _dsvDesc, const D3D11_RENDER_TARGET_VIEW_DESC* _rtvDesc,
                     const D3D11_SHADER_RESOURCE_VIEW_DESC* _srvDesc, const D3D11_UNORDERED_ACCESS_VIEW_DESC* _uavDesc)
{
    assert(_tex2D.Get());

    m_tex2D = _tex2D;
    m_tex2D->GetDesc(&m_desc);

    // Create views matching the bind flags
    if (m_desc.BindFlags & D3D11_BIND_DEPTH_STENCIL)
    {
        if (FAILED(DEVICE->CreateDepthStencilView(m_tex2D.Get(), _dsvDesc, m_dSV.GetAddressOf())))
        {
            return E_FAIL;
        }
    }

    if (m_desc.BindFlags & D3D11_BIND_RENDER_TARGET)
    {
        if (FAILED(DEVICE->CreateRenderTargetView(m_tex2D.Get(), _rtvDesc, m_rTV.GetAddressOf())))
        {
            return E_FAIL;
        }
    }

    if (m_desc.BindFlags & D3D11_BIND_SHADER_RESOURCE)
    {
        if (FAILED(DEVICE->CreateShaderResourceView(m_tex2D.Get(), _srvDesc, m_sRV.GetAddressOf())))
        {
            return E_FAIL;
        }
    }

    if (m_desc.BindFlags & D3D11_BIND_UNORDERED_ACCESS)
    {
        if (FAILED(DEVICE->CreateUnorderedAccessView(m_tex2D.Get(), _uavDesc, m_uAV.GetAddressOf())))
        {
            return E_FAIL;
        }
    }

    return S_OK;
}

int Texture::CreateArrayTexture(const vector<Ptr<Texture>>& _vecTex, int _iMapLevel)
{
    m_desc = _vecTex[0]->GetDesc();
    m_desc.ArraySize = (UINT)_vecTex.size();
    m_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    m_desc.MipLevels = _iMapLevel;

    HRESULT hr = DEVICE->CreateTexture2D(&m_desc, nullptr, m_tex2D.GetAddressOf());
    if (FAILED(hr))
        return hr;

    // Upload top-mip data into each array slice
    for (int i = 0; i < _vecTex.size(); ++i)
    {
        UINT iOffset = D3D11CalcSubresource(0, i, _iMapLevel);
        CONTEXT->UpdateSubresource(m_tex2D.Get(), iOffset, nullptr, _vecTex[i]->GetPixels(), _vecTex[i]->GetRowPitch(), _vecTex[i]->GetSlicePitch());
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC viewdesc = {};
    viewdesc.Format = m_desc.Format;
    viewdesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
    viewdesc.Texture2DArray.MipLevels = _iMapLevel;
    viewdesc.Texture2DArray.MostDetailedMip = 0;
    viewdesc.Texture2DArray.ArraySize = (UINT)_vecTex.size();

    DEVICE->CreateShaderResourceView(m_tex2D.Get(), &viewdesc, m_sRV.GetAddressOf());

    // Generate mip chain on GPU
    CONTEXT->GenerateMips(m_sRV.Get());
    m_tex2D->GetDesc(&m_desc);

    return hr;
}

void Texture::GenerateMip(UINT _iMipLevel)
{
    m_tex2D = nullptr;
    m_sRV = nullptr;
    m_rTV = nullptr;
    m_dSV = nullptr;
    m_uAV = nullptr;

    D3D11_TEXTURE2D_DESC tDesc = {};
    tDesc.Format = m_image.GetMetadata().format;

    if (m_image.GetMetadata().IsCubemap())
    {
        tDesc.MipLevels = 1; // 0 means allocate space for the full mip chain
        tDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        tDesc.MiscFlags = D3D11_RESOURCE_MISC_TEXTURECUBE;
    }
    else
    {
        tDesc.MipLevels = _iMipLevel; // 0 means allocate space for the full mip chain
        tDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        tDesc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    }

    tDesc.ArraySize = (UINT)m_image.GetMetadata().arraySize;

    tDesc.SampleDesc.Count = 1;
    tDesc.SampleDesc.Quality = 0;

    tDesc.Usage = D3D11_USAGE_DEFAULT;
    tDesc.CPUAccessFlags = 0;

    tDesc.Width = (UINT)m_image.GetMetadata().width;
    tDesc.Height = (UINT)m_image.GetMetadata().height;

    HRESULT hr = DEVICE->CreateTexture2D(&tDesc, nullptr, m_tex2D.GetAddressOf());

    // Upload top-mip data into each array slice
    for (UINT i = 0; i < tDesc.ArraySize; ++i)
    {
        // Push pixel data to GPU (includes mip chain)
        UINT iSubresIdx = D3D11CalcSubresource(0, i, tDesc.MipLevels);

        CONTEXT->UpdateSubresource(m_tex2D.Get(), iSubresIdx, nullptr, m_image.GetImage(0, i, 0)->pixels, (UINT)m_image.GetImage(0, i, 0)->rowPitch,
                                   (UINT)m_image.GetImage(0, i, 0)->slicePitch);
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC viewdesc = {};
    viewdesc.Format = tDesc.Format;

    if (m_image.GetMetadata().IsCubemap())
    {
        viewdesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
    }
    else if (1 < tDesc.ArraySize)
    {
        viewdesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
    }
    else
    {
        viewdesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    }

    if (1 < tDesc.ArraySize)
    {
        viewdesc.Texture2DArray.ArraySize = tDesc.ArraySize;
        viewdesc.Texture2DArray.MipLevels = tDesc.MipLevels;
        viewdesc.Texture2DArray.MostDetailedMip = 0;
    }
    else
    {
        viewdesc.Texture2DArray.ArraySize = 1;
        viewdesc.Texture2D.MipLevels = tDesc.MipLevels;
        viewdesc.Texture2D.MostDetailedMip = 0;
    }

    DEVICE->CreateShaderResourceView(m_tex2D.Get(), &viewdesc, m_sRV.GetAddressOf());

    // Generate mip chain on GPU (skip for cubemaps)
    if (false == m_image.GetMetadata().IsCubemap())
    {
        CONTEXT->GenerateMips(m_sRV.Get());
    }

    m_tex2D->GetDesc(&m_desc);
}

tPixel* Texture::GetPixels()
{
    if (nullptr == m_image.GetPixels())
    {
        CaptureTex();
    }

    return (tPixel*)m_image.GetPixels();
}

void Texture::CaptureTex()
{
    CaptureTexture(DEVICE, CONTEXT, m_tex2D.Get(), m_image);
}

} // namespace forest
