#include "pch.h"
#include "Prefab.h"

#include "LevelSaveLoad.h"
#include "GameObject.h"
#include "Transform.h"


namespace forest
{
SAVE_TYPE Prefab::GAMEOBJECT_SAVE = &LevelSaveLoad::SaveGameObject;
LOAD_TYPE Prefab::GAMEOBJECT_LOAD = &LevelSaveLoad::LoadGameObject;

Prefab::Prefab(bool _bEngineAsset)
    : Asset(ASSET_TYPE::PREFAB, _bEngineAsset)
    , m_protoObj(nullptr)
{
}

Prefab::Prefab(GameObject* _Proto, bool _bEngineAsset)
    : Asset(ASSET_TYPE::PREFAB, _bEngineAsset)
    , m_protoObj(_Proto)
{
}

Prefab::~Prefab()
{
    if (nullptr != m_protoObj)
    {
        delete m_protoObj;
        m_protoObj = nullptr;
    }
}

void Prefab::SetGameObject(GameObject* _Object)
{
    if (nullptr != m_protoObj)
    {
        delete m_protoObj;
    }

    m_protoObj = _Object;
}

GameObject* Prefab::Instantiate()
{
    GameObject* pInstObj = m_protoObj->Clone();
    pInstObj->GetTransform()->SetLocalPos(Vec3(0.f, 0.f, 0.f));
    pInstObj->GetTransform()->SetLocalRotation(Vec3(0.f, 0.f, 0.f));

    return pInstObj;
}

int Prefab::Save(const wstring& _strRelativePath)
{
    if (nullptr == GAMEOBJECT_SAVE)
    {
        assert(nullptr);
        return E_FAIL;
    }

    if (IsEngineAsset())
        return E_FAIL;

    wstring strContentPath = PathMgr::GetContentPath();
    strContentPath += _strRelativePath;

    FILE* pFile = nullptr;
    _wfopen_s(&pFile, strContentPath.c_str(), L"wb");

    if (nullptr == pFile)
    {
        MessageBox(nullptr, L"Prefab save failed", L"Prefab save failed", MB_OK);
        return E_FAIL;
    }

    GAMEOBJECT_SAVE(m_protoObj, pFile);

    fclose(pFile);

    return S_OK;
}

int Prefab::Load(const wstring& _strFilePath)
{
    if (nullptr == GAMEOBJECT_LOAD)
    {
        assert(nullptr);
        return E_FAIL;
    }

    FILE* pFile = nullptr;
    _wfopen_s(&pFile, _strFilePath.c_str(), L"rb");

    if (nullptr == pFile)
    {
        MessageBox(nullptr, L"Prefab load failed", L"Prefab load failed", MB_OK);
        return E_FAIL;
    }

    m_protoObj = GAMEOBJECT_LOAD(nullptr, pFile);

    fclose(pFile);

    return S_OK;
}

} // namespace forest
