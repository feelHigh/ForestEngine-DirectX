#include "pch.h"
#include "Physics2DMaterial.h"


namespace forest
{
Physics2DMaterial::Physics2DMaterial(bool _bEngineAsset)
    : Asset(ASSET_TYPE::PHYSICS2D_MATERIAL, _bEngineAsset)
    , m_friction(0.4f)
    , m_bounciness(0.f)
{
}

Physics2DMaterial::~Physics2DMaterial()
{
}

int Physics2DMaterial::Save(const wstring& _strRelativePath)
{
    if (IsEngineAsset())
        return E_FAIL;

    wstring strFilePath = PathMgr::GetContentPath();
    strFilePath += _strRelativePath;

    FILE* pFile = nullptr;
    _wfopen_s(&pFile, strFilePath.c_str(), L"wb");

    if (nullptr == pFile)
        return E_FAIL;

    fwrite(&m_friction, sizeof(float), 1, pFile);
    fwrite(&m_bounciness, sizeof(float), 1, pFile);

    fclose(pFile);

    return S_OK;
}

int Physics2DMaterial::Load(const wstring& _strFilePath)
{
    FILE* pFile = nullptr;
    _wfopen_s(&pFile, _strFilePath.c_str(), L"rb");

    if (nullptr == pFile)
        return E_FAIL;

    fread(&m_friction, sizeof(float), 1, pFile);
    fread(&m_bounciness, sizeof(float), 1, pFile);

    fclose(pFile);

    return S_OK;
}

} // namespace forest
