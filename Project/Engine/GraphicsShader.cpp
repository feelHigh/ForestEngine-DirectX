#include "pch.h"
#include "GraphicsShader.h"

#include "Device.h"
#include "PathMgr.h"


namespace forest
{
GraphicsShader::GraphicsShader()
    : Shader(ASSET_TYPE::GRAPHICS_SHADER)
    , m_vSBlob(nullptr)
    , m_vSInstBlob(nullptr)
    , m_hSBlob(nullptr)
    , m_dSBlob(nullptr)
    , m_gSBlob(nullptr)
    , m_pSBlob(nullptr)
    , m_vS(nullptr)
    , m_vSInst(nullptr)
    , m_hS(nullptr)
    , m_dS(nullptr)
    , m_gS(nullptr)
    , m_pS(nullptr)
    , m_layout(nullptr)
    , m_layoutInst(nullptr)
    , m_topology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST)
    , m_rSType(RS_TYPE::CULL_BACK)
    , m_dSType(DS_TYPE::LESS)
    , m_bSType(BS_TYPE::DEFAULT)
    , m_domain(SHADER_DOMAIN::DOMAIN_MASKED)
    , m_scalarParam{}
    , m_texParam{}
{
}

GraphicsShader::~GraphicsShader()
{
}

int GraphicsShader::CreateVertexShader(const wstring& _strRelativePath, const string& _strFuncName)
{
    // compile HLSL vertex shader entry function
    wstring strContentPath = PathMgr::GetContentPath();
    wstring strFilePath = strContentPath + _strRelativePath;

    if (FAILED(D3DCompileFromFile(strFilePath.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, _strFuncName.c_str(), "vs_5_0", m_compileFlags, 0,
                                  m_vSBlob.GetAddressOf(), m_errBlob.GetAddressOf())))
    {
        if (nullptr != m_errBlob)
        {
            char* pErrMsg = (char*)m_errBlob->GetBufferPointer();
            MessageBoxA(nullptr, pErrMsg, "Shader Compile Failed!!", MB_OK);
        }
        else
        {
            MessageBoxA(nullptr, "Shader File No Exist", "Shader Compile Failed!!", MB_OK);
        }

        return E_FAIL;
    }

    DEVICE->CreateVertexShader(m_vSBlob->GetBufferPointer(), m_vSBlob->GetBufferSize(), nullptr, m_vS.GetAddressOf());

    const vector<D3D11_INPUT_ELEMENT_DESC>& vecLayout = AssetMgr::GetInst()->GetInputLayoutInfo();

    DEVICE->CreateInputLayout(vecLayout.data(), (UINT)vecLayout.size(), m_vSBlob->GetBufferPointer(), m_vSBlob->GetBufferSize(),
                              m_layout.GetAddressOf());

    // compile instancing variant of the same vertex shader (entry "<name>_Inst")
    HRESULT hr = D3DCompileFromFile(strFilePath.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, (_strFuncName + "_Inst").c_str(), "vs_5_0",
                                    m_compileFlags, 0, m_vSInstBlob.GetAddressOf(), m_errBlob.GetAddressOf());

    if (SUCCEEDED(hr))
    {
        DEVICE->CreateVertexShader(m_vSInstBlob->GetBufferPointer(), m_vSInstBlob->GetBufferSize(), nullptr, m_vSInst.GetAddressOf());

        DEVICE->CreateInputLayout(vecLayout.data(), (UINT)vecLayout.size(), m_vSInstBlob->GetBufferPointer(), m_vSInstBlob->GetBufferSize(),
                                  m_layoutInst.GetAddressOf());
    }
    else
    {
        return E_FAIL;
    }

    return S_OK;
}

int GraphicsShader::CreateHullShader(const wstring& _strRelativePath, const string& _strFuncName)
{
    wstring strContentPath = PathMgr::GetContentPath();
    wstring strFilePath = strContentPath + _strRelativePath;

    if (FAILED(D3DCompileFromFile(strFilePath.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, _strFuncName.c_str(), "hs_5_0", m_compileFlags, 0,
                                  m_hSBlob.GetAddressOf(), m_errBlob.GetAddressOf())))
    {
        if (nullptr != m_errBlob)
        {
            char* pErrMsg = (char*)m_errBlob->GetBufferPointer();
            MessageBoxA(nullptr, pErrMsg, "Shader Compile Failed!!", MB_OK);
        }
        else
        {
            MessageBoxA(nullptr, "Shader File No Exist", "Shader Compile Failed!!", MB_OK);
        }

        return E_FAIL;
    }

    DEVICE->CreateHullShader(m_hSBlob->GetBufferPointer(), m_hSBlob->GetBufferSize(), nullptr, m_hS.GetAddressOf());

    return S_OK;
}

int GraphicsShader::CreateDomainShader(const wstring& _strRelativePath, const string& _strFuncName)
{
    wstring strContentPath = PathMgr::GetContentPath();
    wstring strFilePath = strContentPath + _strRelativePath;

    if (FAILED(D3DCompileFromFile(strFilePath.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, _strFuncName.c_str(), "ds_5_0", m_compileFlags, 0,
                                  m_dSBlob.GetAddressOf(), m_errBlob.GetAddressOf())))
    {
        if (nullptr != m_errBlob)
        {
            char* pErrMsg = (char*)m_errBlob->GetBufferPointer();
            MessageBoxA(nullptr, pErrMsg, "Shader Compile Failed!!", MB_OK);
        }
        else
        {
            MessageBoxA(nullptr, "Shader File No Exist", "Shader Compile Failed!!", MB_OK);
        }

        return E_FAIL;
    }

    DEVICE->CreateDomainShader(m_dSBlob->GetBufferPointer(), m_dSBlob->GetBufferSize(), nullptr, m_dS.GetAddressOf());

    return S_OK;
}

int GraphicsShader::CreateGeometryShader(const wstring& _strRelativePath, const string& _strFuncName)
{
    wstring strContentPath = PathMgr::GetContentPath();
    wstring strFilePath = strContentPath + _strRelativePath;

    if (FAILED(D3DCompileFromFile(strFilePath.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, _strFuncName.c_str(), "gs_5_0", m_compileFlags, 0,
                                  m_gSBlob.GetAddressOf(), m_errBlob.GetAddressOf())))
    {
        if (nullptr != m_errBlob)
        {
            char* pErrMsg = (char*)m_errBlob->GetBufferPointer();
            MessageBoxA(nullptr, pErrMsg, "Shader Compile Failed!!", MB_OK);
        }
        else
        {
            MessageBoxA(nullptr, "Shader File No Exist", "Shader Compile Failed!!", MB_OK);
        }

        return E_FAIL;
    }

    DEVICE->CreateGeometryShader(m_gSBlob->GetBufferPointer(), m_gSBlob->GetBufferSize(), nullptr, m_gS.GetAddressOf());

    return S_OK;
}

int GraphicsShader::CreatePixelShader(const wstring& _strRelativePath, const string& _strFuncName)
{
    wstring strContentPath = PathMgr::GetContentPath();
    wstring strFilePath = strContentPath + _strRelativePath;

    if (FAILED(D3DCompileFromFile(strFilePath.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, _strFuncName.c_str(), "ps_5_0", m_compileFlags, 0,
                                  m_pSBlob.GetAddressOf(), m_errBlob.GetAddressOf())))
    {
        if (nullptr != m_errBlob)
        {
            char* pErrMsg = (char*)m_errBlob->GetBufferPointer();
            MessageBoxA(nullptr, pErrMsg, "Shader Compile Failed!!", MB_OK);
        }
        else
        {
            MessageBoxA(nullptr, "Shader File No Exist", "Shader Compile Failed!!", MB_OK);
        }

        return E_FAIL;
    }

    DEVICE->CreatePixelShader(m_pSBlob->GetBufferPointer(), m_pSBlob->GetBufferSize(), nullptr, m_pS.GetAddressOf());

    return S_OK;
}

int GraphicsShader::UpdateData()
{
    CONTEXT->IASetInputLayout(m_layout.Get());
    CONTEXT->IASetPrimitiveTopology(m_topology);

    CONTEXT->RSSetState(Device::GetInst()->GetRSState(m_rSType).Get());
    CONTEXT->OMSetDepthStencilState(Device::GetInst()->GetDSState(m_dSType).Get(), 1);
    CONTEXT->OMSetBlendState(Device::GetInst()->GetBSState(m_bSType).Get(), nullptr, 0xffffffff);

    CONTEXT->VSSetShader(m_vS.Get(), nullptr, 0);
    CONTEXT->HSSetShader(m_hS.Get(), nullptr, 0);
    CONTEXT->DSSetShader(m_dS.Get(), nullptr, 0);
    CONTEXT->GSSetShader(m_gS.Get(), nullptr, 0);
    CONTEXT->PSSetShader(m_pS.Get(), nullptr, 0);

    return S_OK;
}

int GraphicsShader::UpdateData_Inst()
{
    CONTEXT->IASetInputLayout(m_layoutInst.Get());
    CONTEXT->IASetPrimitiveTopology(m_topology);

    CONTEXT->RSSetState(Device::GetInst()->GetRSState(m_rSType).Get());
    CONTEXT->OMSetDepthStencilState(Device::GetInst()->GetDSState(m_dSType).Get(), 0);
    CONTEXT->OMSetBlendState(Device::GetInst()->GetBSState(m_bSType).Get(), nullptr, 0xffffffff);

    CONTEXT->VSSetShader(m_vSInst.Get(), nullptr, 0);
    CONTEXT->HSSetShader(m_hS.Get(), nullptr, 0);
    CONTEXT->DSSetShader(m_dS.Get(), nullptr, 0);
    CONTEXT->GSSetShader(m_gS.Get(), nullptr, 0);
    CONTEXT->PSSetShader(m_pS.Get(), nullptr, 0);

    return S_OK;
}

} // namespace forest
