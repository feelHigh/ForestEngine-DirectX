#pragma once
#include "singleton.h"

#include "PathMgr.h"

#include "Mesh.h"
#include "Prefab.h"
#include "Texture.h"
#include "GraphicsShader.h"
#include "ComputeShader.h"
#include "Material.h"
#include "Sound.h"
#include "Physics2DMaterial.h"
#include "PhysicMaterial.h"
#include "MeshData.h"

// AssetMgr.h is pulled in transitively by func.h before global.h reaches
// OutputLog.h, so the Load<T> template body's LOG(Warning, ...) call
// would fail phase-1 lookup for the LOG_LEVEL enum value. Pull the
// header in directly here so the template parses cleanly.
#include "OutputLog.h"


namespace forest
{
class AssetMgr : public Singleton<AssetMgr>
{
    SINGLE(AssetMgr);

private:
    map<wstring, Ptr<Asset>> m_mapAsset[(UINT)ASSET_TYPE::END];

    vector<D3D11_INPUT_ELEMENT_DESC> m_vecLayoutInfo;
    UINT m_iLayoutOffset_0;
    UINT m_iLayoutOffset_1;

public:
    const map<wstring, Ptr<Asset>>& GetMapAsset(ASSET_TYPE _type) const { return m_mapAsset[(UINT)_type]; }
    const vector<D3D11_INPUT_ELEMENT_DESC>& GetInputLayoutInfo() const { return m_vecLayoutInfo; }

public:
    void init();
    void initSound();

private:
    void SaveAssetsToFile();
    void LoadAssetsFromFile(std::filesystem::path _EntryPath);

public:
    void ReloadContent();

private:
    // default asset creation
    void CreateDefaultMesh();
    void CreateDefaultGraphicsShader();
    void CreateDefaultComputeShader();
    void CreateDefaultMaterial();
    void CreateDefaultPhysics2DMaterial();
    void CreateDefaultPhysicMaterial();

    void AddInputLayout(DXGI_FORMAT _eFormat, const char* _strSemanticName, UINT _iSlotNum, UINT _iSemanticIdx);

public:
    Ptr<MeshData> LoadFBX(const wstring& _strPath);
    void LoadAnimationFBX(Ptr<Mesh> _pOriginMesh, const wstring& _strPath);
   
public:
    // Geometry Function
    tMeshData MakePoint();
    tMeshData MakeCrosshair();
    tMeshData MakeCircle(const float radius, const int numSlices);
    tMeshData MakeRect(const float scale = 1.f, const Vec2 texScale = Vec2(1.f));
    tMeshData MakeDebugCircle(const float radius, const int numSlices);
    tMeshData MakeDebugRect(const float scale = 1.f, const Vec2 texScale = Vec2(1.f));
    tMeshData MakeSquareGrid(const int numSlices, const int numStacks, const float scale = 1.f, const Vec2 texScale = Vec2(1.f));
    tMeshData MakeBox(const float scale = 1.f);
    tMeshData MakeCylinder(const float bottomRadius, const float topRadius, float height, int numSlices);
    tMeshData MakeSphere(const float radius, const int numSlices, const int numStacks, const Vec2 texScale = Vec2(1.f));
    tMeshData MakeCapsule(const float radius, const float halfHeight, const int numSlices);
    tMeshData MakeTetrahedron(); // 4-faced
    tMeshData MakeIcosahedron(); // 20-faced
    tMeshData SubdivideToSphere(const float radius, tMeshData meshData);
    tMeshData MakeCone(const float radius = 0.5f, const float height = 1.f);

    tMeshData MakeWireCircle(const float radius, const int numPoints);
    tMeshData MakeWireBox(const float scale = 1.0f);
    tMeshData MakeWireSphere(const float radius, const int numPoints);
    tMeshData MakeWireCapsule2D(const float radius, const float halfHeight, const int numPoints);
    tMeshData MakeWireCapsule(const float radius, const float halfHeight, const int numPoints);

public:
    Ptr<Texture> CreateTexture(const wstring& _strKey, UINT _Width, UINT _Height, DXGI_FORMAT _pixelformat, UINT _BindFlag, D3D11_USAGE _Usage,
                                const D3D11_DEPTH_STENCIL_VIEW_DESC* _dsvDesc = nullptr, const D3D11_RENDER_TARGET_VIEW_DESC* _rtvDesc = nullptr,
                                const D3D11_SHADER_RESOURCE_VIEW_DESC* _srvDesc = nullptr,
                                const D3D11_UNORDERED_ACCESS_VIEW_DESC* _uavDesc = nullptr);
    Ptr<Texture> CreateTexture(const wstring& _strKey, ComPtr<ID3D11Texture2D> _Tex2D, const D3D11_DEPTH_STENCIL_VIEW_DESC* _dsvDesc = nullptr,
                                const D3D11_RENDER_TARGET_VIEW_DESC* _rtvDesc = nullptr, const D3D11_SHADER_RESOURCE_VIEW_DESC* _srvDesc = nullptr,
                                const D3D11_UNORDERED_ACCESS_VIEW_DESC* _uavDesc = nullptr);

public:
    template <std::derived_from<Asset> T>
    void AddAsset(const wstring& _strKey, Ptr<T> _Asset);

    template <std::derived_from<Asset> T>
    Ptr<T> FindAsset(const wstring& _strKey);

    template <std::derived_from<Asset> T>
    Ptr<T> Load(const wstring& _strKey, const wstring& _strRelativePath);

    template <std::derived_from<Asset> T>
    Ptr<T> Load(const wstring& _strRelativePath);

    void ReplacePrefab(Ptr<Prefab> _Prefab, const wstring& _strKey);

private:
    void DeleteAsset(ASSET_TYPE _type, const wstring& _strKey);

    friend class TaskMgr;
    friend class Device;
    friend class RenderMgr;
    friend class Outliner;
    friend class ModelEditor;
};

template <std::derived_from<Asset> T>
consteval ASSET_TYPE GetAssetType()
{
    ASSET_TYPE Type = ASSET_TYPE::END;

    if constexpr (std::is_same_v<Mesh, T>)
        Type = ASSET_TYPE::MESH;
    if constexpr (std::is_same_v<MeshData, T>)
        Type = ASSET_TYPE::MESHDATA;
    if constexpr (std::is_same_v<Prefab, T>)
        Type = ASSET_TYPE::PREFAB;
    if constexpr (std::is_same_v<Texture, T>)
        Type = ASSET_TYPE::TEXTURE;
    if constexpr (std::is_same_v<GraphicsShader, T>)
        Type = ASSET_TYPE::GRAPHICS_SHADER;
    if constexpr (std::is_same_v<ComputeShader, T>)
        Type = ASSET_TYPE::COMPUTE_SHADER;
    if constexpr (std::is_same_v<Material, T>)
        Type = ASSET_TYPE::MATERIAL;
    if constexpr (std::is_same_v<Sound, T>)
        Type = ASSET_TYPE::SOUND;
    if constexpr (std::is_same_v<Physics2DMaterial, T>)
        Type = ASSET_TYPE::PHYSICS2D_MATERIAL;
    if constexpr (std::is_same_v<PhysicMaterial, T>)
        Type = ASSET_TYPE::PHYSIC_MATERIAL;

    return Type;
}

template <std::derived_from<Asset> T>
inline void AssetMgr::AddAsset(const wstring& _strKey, Ptr<T> _Asset)
{
    ASSET_TYPE Type = GetAssetType<T>();

    if (nullptr != FindAsset<T>(_strKey))
    {
        MessageBox(nullptr, L"An asset with the same key already exists!", L"Asset Add Failed", MB_OK);
        return;
    }

    m_mapAsset[(UINT)Type].insert(make_pair(_strKey, _Asset.Get()));

    _Asset->SetName(_strKey);
    _Asset->SetKey(_strKey);
    _Asset->SetRelativePath(_strKey);
}

template <std::derived_from<Asset> T>
Ptr<T> AssetMgr::FindAsset(const wstring& _strKey)
{
    ASSET_TYPE Type = GetAssetType<T>();

    map<wstring, Ptr<Asset>>::iterator iter = m_mapAsset[(UINT)Type].find(_strKey);

    if (iter == m_mapAsset[(UINT)Type].end())
    {
        return nullptr;
    }

    // cast Asset to the requested type
    return (T*)iter->second.Get();
}

template <std::derived_from<Asset> T>
Ptr<T> AssetMgr::Load(const wstring& _strKey, const wstring& _strRelativePath)
{
    Ptr<Asset> pAsset = FindAsset<T>(_strKey).Get();

    // another asset already uses this key
    if (nullptr != pAsset)
    {
        return (T*)pAsset.Get();
    }

    wstring strFilePath = PathMgr::GetContentPath();
    strFilePath += _strRelativePath;

    pAsset = new T;
    if (FAILED(pAsset->Load(strFilePath)))
    {
        // Saved levels (.tLevel) and saved materials (.mtrl) carry asset
        // keys/paths that may not exist in the current build - e.g.
        // project-specific shaders like "BarricadeShader" that were never
        // ported into AssetMgr_init, or assets removed since the file was
        // saved. Match the LevelSaveLoad unknown-component pattern from the
        // Phase 9 hotfix: log and continue with a null slot instead of
        // interrupting the user with a modal. Render paths already
        // null-check before drawing.
        LOG(Warning, "Asset Load Failed: key='%s' path='%s'", ToString(_strKey).c_str(), ToString(_strRelativePath).c_str());
        pAsset = nullptr;
        return nullptr;
    }

    AddAsset<T>(_strKey, (T*)pAsset.Get());

    // cast Asset to the requested type
    return (T*)pAsset.Get();
}

template <std::derived_from<Asset> T>
Ptr<T> AssetMgr::Load(const wstring& _strRelativePath)
{
    return Load<T>(_strRelativePath, _strRelativePath);
}

} // namespace forest
