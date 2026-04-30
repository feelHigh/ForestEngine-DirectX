#pragma once
#include "Asset.h"


namespace forest
{
typedef void (*SAVE_TYPE)(GameObject*, FILE*);
typedef GameObject* (*LOAD_TYPE)(GameObject*, FILE*);

class Prefab : public Asset
{
public:
    static SAVE_TYPE GAMEOBJECT_SAVE;
    static LOAD_TYPE GAMEOBJECT_LOAD;

private:
    GameObject* m_protoObj;

public:
    void SetGameObject(GameObject* _Object);
    GameObject* Instantiate();

public:
    virtual int Save(const wstring& _strRelativePath) override;
    virtual int Load(const wstring& _strFilePath) override;

    CLONE_DISABLE(Prefab);

public:
    Prefab(bool _bEngineAsset = false);
    Prefab(GameObject* _Proto, bool _bEngineAsset = false);
    virtual ~Prefab();
};

} // namespace forest
