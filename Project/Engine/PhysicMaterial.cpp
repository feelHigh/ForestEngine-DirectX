#include "pch.h"
#include "PhysicMaterial.h"


namespace forest
{
PhysicMaterial::PhysicMaterial(bool _bEngineAsset)
    : Asset(ASSET_TYPE::PHYSIC_MATERIAL, _bEngineAsset)
    , m_dynamicFriction(0.6f)
    , m_staticFriction(0.6f)
    , m_bounciness(0.f)
    , m_frictionCombine(PHYSICMATERIAL_COMBINEMODE::Average)
    , m_bounceCombine(PHYSICMATERIAL_COMBINEMODE::Average)
{
}

PhysicMaterial::~PhysicMaterial()
{
}

int PhysicMaterial::Save(const wstring& _strRelativePath)
{
    if (IsEngineAsset())
        return E_FAIL;

    wstring strFilePath = PathMgr::GetContentPath();
    strFilePath += _strRelativePath;

    FILE* pFile = nullptr;
    _wfopen_s(&pFile, strFilePath.c_str(), L"wb");

    if (nullptr == pFile)
        return E_FAIL;

    fwrite(&m_dynamicFriction, sizeof(float), 1, pFile);
    fwrite(&m_staticFriction, sizeof(float), 1, pFile);
    fwrite(&m_bounciness, sizeof(float), 1, pFile);
    fwrite(&m_frictionCombine, sizeof(PHYSICMATERIAL_COMBINEMODE), 1, pFile);
    fwrite(&m_bounceCombine, sizeof(PHYSICMATERIAL_COMBINEMODE), 1, pFile);

    fclose(pFile);

    return S_OK;
}

int PhysicMaterial::Load(const wstring& _strFilePath)
{
    FILE* pFile = nullptr;
    _wfopen_s(&pFile, _strFilePath.c_str(), L"rb");

    if (nullptr == pFile)
        return E_FAIL;

    fread(&m_dynamicFriction, sizeof(float), 1, pFile);
    fread(&m_staticFriction, sizeof(float), 1, pFile);
    fread(&m_bounciness, sizeof(float), 1, pFile);
    fread(&m_frictionCombine, sizeof(PHYSICMATERIAL_COMBINEMODE), 1, pFile);
    fread(&m_bounceCombine, sizeof(PHYSICMATERIAL_COMBINEMODE), 1, pFile);

    fclose(pFile);

    return S_OK;
}

} // namespace forest
