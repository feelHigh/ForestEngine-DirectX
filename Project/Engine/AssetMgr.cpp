#include "pch.h"
#include "AssetMgr.h"
#include "PathMgr.h"
#include "TaskMgr.h"

#include "Mesh.h"
#include "GraphicsShader.h"

#include "GameObject.h"
#include "Transform.h"
#include "MeshRender.h"

#include "Device.h"
#include "Sound.h"


namespace forest
{
AssetMgr::AssetMgr()
    : m_mapAsset{}
    , m_vecLayoutInfo{}
    , m_iLayoutOffset_0(0)
    , m_iLayoutOffset_1(0)
{
}

AssetMgr::~AssetMgr()
{
    // Asset Release
    for (UINT i = 0; i < (UINT)ASSET_TYPE::END; ++i)
    {
        m_mapAsset[i].clear();
    }

    // Sound Release
    if (nullptr != Sound::g_pFMOD)
    {
        Sound::g_pFMOD->release();
        Sound::g_pFMOD = nullptr;
    }
}

void AssetMgr::init()
{
    CreateDefaultMesh();
    CreateDefaultGraphicsShader();
    CreateDefaultComputeShader();
    CreateDefaultMaterial();
    CreateDefaultPhysics2DMaterial();
    CreateDefaultPhysicMaterial();

    initSound();
}

void AssetMgr::initSound()
{
    FMOD::System_Create(&Sound::g_pFMOD);

    if (nullptr == Sound::g_pFMOD)
    {
        assert(nullptr);
        return;
    }

    // 32 channels
    Sound::g_pFMOD->init(32, FMOD_DEFAULT, nullptr);
    Sound::g_pFMOD->set3DSettings(1.f, 1.f, 1.f); // Default
}

void AssetMgr::SaveAssetsToFile()
{
    for (UINT i = 0; i < (UINT)ASSET_TYPE::END; i++)
    {
        // skip mesh/texture (not serialized)
        if (i == (UINT)ASSET_TYPE::MESH || i == (UINT)ASSET_TYPE::TEXTURE)
            continue;

        for (const auto& pair : m_mapAsset[i])
        {
            pair.second->Save(pair.first);
        }
    }
}

void AssetMgr::LoadAssetsFromFile(std::filesystem::path _EntryPath)
{
    using namespace std::filesystem;

    for (auto& directoryEntry : directory_iterator(_EntryPath))
    {
        // recurse into subdirectories
        if (directoryEntry.is_directory())
        {
            LoadAssetsFromFile(directoryEntry);
        }
        else
        {
            path FilePath = directoryEntry.path();
            path FileRelativePath = FilePath.lexically_relative(PathMgr::GetContentPath());
            path FileExtension = FilePath.extension();

            if (FileExtension == L".mesh")
                Load<Mesh>(FileRelativePath, FileRelativePath);
            if (FileExtension == L".mdat")
                Load<MeshData>(FileRelativePath, FileRelativePath);
            if (FileExtension == L".pref")
                Load<Prefab>(FileRelativePath, FileRelativePath);
            if (FileExtension == L".dds" || FileExtension == L".DDS" || FileExtension == L".tga" || FileExtension == L".TGA" ||
                FileExtension == L".png" || FileExtension == L".PNG" || FileExtension == L".bmp" || FileExtension == L".BMP" ||
                FileExtension == L".jpg" || FileExtension == L".JPG" || FileExtension == L".jpeg" || FileExtension == L".JPEG")
                Load<Texture>(FileRelativePath, FileRelativePath);
            if (FileExtension == L".mtrl")
                Load<Material>(FileRelativePath, FileRelativePath);
            if (FileExtension == L".wav" || FileExtension == L".mp3" || FileExtension == L".ogg")
                Load<Sound>(FileRelativePath, FileRelativePath);
            if (FileExtension == L".physic2Dmtrl")
                Load<Physics2DMaterial>(FileRelativePath, FileRelativePath);
            if (FileExtension == L".physicMaterial")
                Load<PhysicMaterial>(FileRelativePath, FileRelativePath);
        }
    }
}

void AssetMgr::ReloadContent()
{
    LoadAssetsFromFile(PathMgr::GetContentPath());

    // drop assets whose source file was deleted
    for (UINT i = 0; i < (UINT)ASSET_TYPE::END; i++)
    {
        for (const auto& pair : m_mapAsset[i])
        {
            if (pair.second->IsEngineAsset())
                continue;

            wstring strFilePath = PathMgr::GetContentPath() + pair.first;
            if (!std::filesystem::exists(strFilePath))
            {
                LOG(Warning, "%s Source File Deleted!", ToString(strFilePath).c_str());

                GamePlayStatic::DeleteAsset((ASSET_TYPE)i, pair.second);
            }
        }
    }
}

Ptr<Texture> AssetMgr::CreateTexture(const wstring& _strKey, UINT _Width, UINT _Height, DXGI_FORMAT _pixelformat, UINT _BindFlag,
                                       D3D11_USAGE _Usage, const D3D11_DEPTH_STENCIL_VIEW_DESC* _dsvDesc,
                                       const D3D11_RENDER_TARGET_VIEW_DESC* _rtvDesc, const D3D11_SHADER_RESOURCE_VIEW_DESC* _srvDesc,
                                       const D3D11_UNORDERED_ACCESS_VIEW_DESC* _uavDesc)
{
    Ptr<Texture> pTex = FindAsset<Texture>(_strKey);

    if (nullptr != pTex)
    {
        assert(nullptr);
        return nullptr;
    }

    pTex = new Texture(true);
    if (FAILED(pTex->Create(_Width, _Height, _pixelformat, _BindFlag, _Usage, _dsvDesc, _rtvDesc, _srvDesc, _uavDesc)))
    {
        assert(nullptr);
        return nullptr;
    }

    AddAsset<Texture>(_strKey, pTex);

    return pTex;
}

Ptr<Texture> AssetMgr::CreateTexture(const wstring& _strKey, ComPtr<ID3D11Texture2D> _Tex2D, const D3D11_DEPTH_STENCIL_VIEW_DESC* _dsvDesc,
                                       const D3D11_RENDER_TARGET_VIEW_DESC* _rtvDesc, const D3D11_SHADER_RESOURCE_VIEW_DESC* _srvDesc,
                                       const D3D11_UNORDERED_ACCESS_VIEW_DESC* _uavDesc)
{
    Ptr<Texture> pTex = FindAsset<Texture>(_strKey);

    if (nullptr != pTex)
    {
        assert(nullptr);
        return nullptr;
    }

    pTex = new Texture(true);
    if (FAILED(pTex->Create(_Tex2D, _dsvDesc, _rtvDesc, _srvDesc, _uavDesc)))
    {
        assert(nullptr);
        return nullptr;
    }

    pTex->SetKey(_strKey);
    AddAsset<Texture>(_strKey, pTex);

    return pTex;
}

void AssetMgr::ReplacePrefab(Ptr<Prefab> _Prefab, const wstring& _strKey)
{
    AssetMgr::GetInst()->DeleteAsset(ASSET_TYPE::PREFAB, _strKey);
    AssetMgr::GetInst()->AddAsset<Prefab>(_strKey, _Prefab);
    LOG(Log, "Prefab is Replaced!");
}

void AssetMgr::DeleteAsset(ASSET_TYPE _type, const wstring& _strKey)
{
    map<wstring, Ptr<Asset>>::iterator iter = m_mapAsset[(UINT)_type].find(_strKey);

    // asset not found
    if (iter == m_mapAsset[(UINT)_type].end())
        return;

    m_mapAsset[(UINT)_type].erase(iter);
}

} // namespace forest
