#include "pch.h"
#include "MeshData.h"

#include "PathMgr.h"
#include "AssetMgr.h"

#include "GameObject.h"
#include "GameObjectEx.h"
#include "Transform.h"
#include "MeshRender.h"
#include "Animator.h"

#include "FBXLoader.h"

#include "Mesh.h"
#include "Material.h"


namespace forest
{
MeshData::MeshData(bool _Engine)
    : Asset(ASSET_TYPE::MESHDATA, _Engine)
{
}

MeshData::~MeshData()
{
}

GameObject* MeshData::Instantiate()
{
    GameObject* pInstObj = new GameObject;
    pInstObj->SetName(GetName());
    pInstObj->AddComponent(new Transform);
    pInstObj->AddComponent(new MeshRender);

    pInstObj->GetMeshRender()->SetMeshData(this);

    // Add animation component if mesh is animated
    if (false == m_pMesh->IsAnimMesh())
        return pInstObj;

    Animator* pAnimator = new Animator;
    pInstObj->AddComponent(pAnimator);

    pAnimator->SetSkeletalMesh(m_pMesh);

    return pInstObj;
}

GameObjectEx* MeshData::InstantiateEx()
{
    GameObjectEx* pInstObjEx = new GameObjectEx;
    pInstObjEx->SetName(GetName());
    pInstObjEx->AddComponent(new Transform);
    pInstObjEx->AddComponent(new MeshRender);

    pInstObjEx->GetMeshRender()->SetMeshData(this);

    // Add animation component if mesh is animated
    if (false == m_pMesh->IsAnimMesh())
        return pInstObjEx;

    Animator* pAnimator = new Animator;
    pInstObjEx->AddComponent(pAnimator);

    pAnimator->SetSkeletalMesh(m_pMesh);

    return pInstObjEx;
}

int MeshData::Save(const wstring& _strRelativePath)
{
    if (IsEngineAsset())
        return E_FAIL;

    SetRelativePath(_strRelativePath);

    wstring strFilePath = PathMgr::GetContentPath() + _strRelativePath;

    FILE* pFile = nullptr;
    _wfopen_s(&pFile, strFilePath.c_str(), L"wb");

    if (nullptr == pFile)
        return E_FAIL;

    // Save mesh asset reference
    SaveAssetRef(m_pMesh, pFile);

    // Save material list
    UINT iMtrlCount = (UINT)m_vecMtrl.size();
    fwrite(&iMtrlCount, sizeof(UINT), 1, pFile);

    UINT i = 0;
    wstring strMtrlPath = PathMgr::GetContentPath();
    strMtrlPath += L"material/";

    for (; i < iMtrlCount; ++i)
    {
        if (nullptr == m_vecMtrl[i])
            continue;

        // Save material index then asset reference
        fwrite(&i, sizeof(UINT), 1, pFile);
        SaveAssetRef(m_vecMtrl[i], pFile);
    }

    i = -1; // Sentinel marking end of list
    fwrite(&i, sizeof(UINT), 1, pFile);

    fclose(pFile);

    return S_OK;
}

int MeshData::Load(const wstring& _strFilePath)
{
    FILE* pFile = NULL;
    _wfopen_s(&pFile, _strFilePath.c_str(), L"rb");

    if (nullptr == pFile)
    {
        MessageBox(nullptr, L"MeshData load failed", L"MeshData load failed", MB_OK);
        return E_FAIL;
    }

    // Mesh Load
    LoadAssetRef<Mesh>(m_pMesh, pFile);

    if (nullptr == m_pMesh)
        return E_FAIL;

    // Load material list
    UINT iMtrlCount = 0;
    fread(&iMtrlCount, sizeof(UINT), 1, pFile);

    m_vecMtrl.resize(iMtrlCount);

    for (UINT i = 0; i < iMtrlCount; ++i)
    {
        UINT idx = -1;
        fread(&idx, sizeof(UINT), 1, pFile);
        if (idx == -1)
            break;

        wstring strKey, strPath;

        Ptr<Material> pMtrl;
        LoadAssetRef<Material>(pMtrl, pFile);

        m_vecMtrl[i] = pMtrl;
    }

    fclose(pFile);

    return S_OK;
}

MeshData* MeshData::LoadFromFBX(const wstring& _RelativePath)
{
    FBXLoader loader;
    loader.init();
    loader.LoadFbx(_RelativePath);

    Mesh* pMesh = nullptr;
    pMesh = Mesh::CreateFromContainer(loader);

    // Register mesh with AssetMgr and persist to disk
    if (nullptr != pMesh)
    {
        wstring strMeshKey = L"mesh/";
        strMeshKey += std::filesystem::path(_RelativePath).stem();
        strMeshKey += L".mesh";
        AssetMgr::GetInst()->AddAsset<Mesh>(strMeshKey, pMesh);

        pMesh->Save(strMeshKey);
    }

    vector<Ptr<Material>> vecMtrl;

    // Collect materials from each container
    for (UINT i = 0; i < (UINT)loader.GetContainerCount(); ++i)
    {
        for (UINT j = 0; j < (UINT)loader.GetContainer(i).vecMtrl.size(); ++j)
        {
            // Material name may be missing
            Ptr<Material> pMtrl = AssetMgr::GetInst()->FindAsset<Material>(loader.GetContainer(i).vecMtrl[j].strMtrlName);
            if (nullptr == pMtrl)
                continue;

            vecMtrl.push_back(pMtrl);
            pMtrl->Save(pMtrl->GetKey());
        }
    }

    MeshData* pMeshData = new MeshData();
    pMeshData->m_pMesh = pMesh;
    pMeshData->m_vecMtrl = vecMtrl;

    return pMeshData;
}

} // namespace forest
