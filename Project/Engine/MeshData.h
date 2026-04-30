#pragma once
#include "Asset.h"


namespace forest
{
class GameObject;
class GameObjectEx;

class MeshData : public Asset
{
private:
    Ptr<Mesh> m_pMesh;
    vector<Ptr<Material>> m_vecMtrl;

public:
    static MeshData* LoadFromFBX(const wstring& _RelativePath);

    GameObject* Instantiate();
    GameObjectEx* InstantiateEx();

    Ptr<Mesh> GetMesh() const { return m_pMesh; }
    const vector<Ptr<Material>>& GetVecMaterial() const { return m_vecMtrl; }

public:
    virtual int Save(const wstring& _strRelativePath);
    virtual int Load(const wstring& _strFilePath);

    CLONE_DISABLE(MeshData);

public:
    MeshData(bool _Engine = false);
    virtual ~MeshData();

    friend class ModelEditor;
};

} // namespace forest
