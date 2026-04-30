#include "pch.h"
#include "Material.h"

#include "GraphicsShader.h"

#include "Device.h"
#include "ConstBuffer.h"
#include "Texture.h"


namespace forest
{
Material::Material(bool _bEngineAsset)
    : Asset(ASSET_TYPE::MATERIAL, _bEngineAsset)
    , m_const{}
    , m_arrTex{}
    , m_pShader(nullptr)
{
}

Material::~Material()
{
}

void Material::UpdateData()
{
    if (nullptr == m_pShader)
        return;

    // Bind shader
    m_pShader->UpdateData();

    // Texture Update(Register Binding)
    for (UINT i = TEX_PARAM::TEX_0; i < TEX_PARAM::TEX_END; ++i)
    {
        if (nullptr != m_arrTex[i].Get())
        {
            m_arrTex[i]->UpdateData(i);
            m_const.bTex[i] = 1;
        }
        else
        {
            Texture::Clear(i);
            m_const.bTex[i] = 0;
        }
    }

    static ConstBuffer* pCB = Device::GetInst()->GetConstBuffer(CB_TYPE::MATERIAL_CONST);
    pCB->SetData(&m_const);
    pCB->UpdateData();
}

void Material::UpdateData_Inst()
{
    if (nullptr == m_pShader)
        return;

    // Bind shader
    m_pShader->UpdateData_Inst();

    // Texture Update(Register Binding)
    for (UINT i = TEX_PARAM::TEX_0; i < TEX_PARAM::TEX_END; ++i)
    {
        if (nullptr != m_arrTex[i].Get())
        {
            m_arrTex[i]->UpdateData(i);
            m_const.bTex[i] = 1;
        }
        else
        {
            Texture::Clear(i);
            m_const.bTex[i] = 0;
        }
    }

    static ConstBuffer* pCB = Device::GetInst()->GetConstBuffer(CB_TYPE::MATERIAL_CONST);
    pCB->SetData(&m_const);
    pCB->UpdateData();
}

void* Material::GetScalarParam(SCALAR_PARAM _ParamType)
{
    switch (_ParamType)
    {
    case INT_0:
    case INT_1:
    case INT_2:
    case INT_3: {
        int idx = _ParamType - INT_0;
        return m_const.arrInt + idx;
    }
    break;
    case FLOAT_0:
    case FLOAT_1:
    case FLOAT_2:
    case FLOAT_3: {
        int idx = _ParamType - FLOAT_0;
        return m_const.arrFloat + idx;
    }
    break;
    case VEC2_0:
    case VEC2_1:
    case VEC2_2:
    case VEC2_3: {
        int idx = _ParamType - VEC2_0;
        return m_const.arrVec2 + idx;
    }
    break;
    case VEC4_0:
    case VEC4_1:
    case VEC4_2:
    case VEC4_3: {
        int idx = _ParamType - VEC4_0;
        return m_const.arrVec4 + idx;
    }
    break;
    case MAT_0:
    case MAT_1:
    case MAT_2:
    case MAT_3: {
        int idx = _ParamType - MAT_0;
        return m_const.arrMat + idx;
    }
    break;
    }

    return nullptr;
}

int Material::Save(const wstring& _strRelativePath)
{
    if (IsEngineAsset())
        return E_FAIL;

    wstring strFilePath = PathMgr::GetContentPath();
    strFilePath += _strRelativePath;

    FILE* pFile = nullptr;
    _wfopen_s(&pFile, strFilePath.c_str(), L"wb");

    if (nullptr == pFile)
        return E_FAIL;

    fwrite(&m_const, sizeof(tMtrlConst), 1, pFile);

    // Save referenced textures
    for (UINT i = 0; i < (UINT)TEX_PARAM::TEX_END; ++i)
    {
        SaveAssetRef<Texture>(m_arrTex[i], pFile);
    }

    // Save referenced shader
    SaveAssetRef<GraphicsShader>(m_pShader, pFile);

    fclose(pFile);

    return S_OK;
}

int Material::Load(const wstring& _strFilePath)
{
    FILE* pFile = nullptr;
    _wfopen_s(&pFile, _strFilePath.c_str(), L"rb");

    if (nullptr == pFile)
        return E_FAIL;

    fread(&m_const, sizeof(tMtrlConst), 1, pFile);

    // Load referenced textures
    for (UINT i = 0; i < (UINT)TEX_PARAM::TEX_END; ++i)
    {
        LoadAssetRef<Texture>(m_arrTex[i], pFile);
    }

    // Load referenced shader
    LoadAssetRef<GraphicsShader>(m_pShader, pFile);

    fclose(pFile);

    return S_OK;
}

} // namespace forest
