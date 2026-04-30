#include "pch.h"
#include "ComputeShader.h"

#include "Device.h"
#include "ConstBuffer.h"

#include "PathMgr.h"


namespace forest
{
ComputeShader::ComputeShader(UINT _ThreadX, UINT _ThreadY, UINT _ThreadZ)
    : Shader(ASSET_TYPE::COMPUTE_SHADER)
    , m_groupX(1)
    , m_groupY(1)
    , m_groupZ(1)
    , m_threadX(_ThreadX)
    , m_threadY(_ThreadY)
    , m_threadZ(_ThreadZ)
{
}

ComputeShader::~ComputeShader()
{
}

int ComputeShader::Create(const wstring& _strRelativePath, const string& _strFuncName)
{
    wstring strContentPath = PathMgr::GetContentPath();
    wstring strFilePath = strContentPath + _strRelativePath;

    if (FAILED(D3DCompileFromFile(strFilePath.c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, _strFuncName.c_str(),
                                  "cs_5_0", m_compileFlags, 0, m_cSBlob.GetAddressOf(), m_errBlob.GetAddressOf())))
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

    DEVICE->CreateComputeShader(m_cSBlob->GetBufferPointer(), m_cSBlob->GetBufferSize(), nullptr, m_cS.GetAddressOf());

    return S_OK;
}

void ComputeShader::Execute()
{
    if (FAILED(UpdateData()))
        return;

    UpdateGroupCount();

    // bind material constants to CS
    static ConstBuffer* pCB = Device::GetInst()->GetConstBuffer(CB_TYPE::MATERIAL_CONST);
    pCB->SetData(&m_const);
    pCB->UpdateData_CS();

    CONTEXT->CSSetShader(m_cS.Get(), 0, 0);
    CONTEXT->Dispatch(m_groupX, m_groupY, m_groupZ);

    Clear();
}

} // namespace forest
