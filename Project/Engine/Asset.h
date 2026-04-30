#pragma once
#include "Entity.h"

#include "Ptr.h"


namespace forest
{
class Asset : public Entity
{
private:
    wstring m_key;
    wstring m_relativePath;
    const ASSET_TYPE m_type;
    int m_refCount;
    const bool m_bEngineAsset;

public:
    const wstring& GetKey() const { return m_key; }
    const wstring& GetRelativePath() const { return m_relativePath; }

public:
    ASSET_TYPE GetAssetType() const { return m_type; }
    int GetRefCount() const { return m_refCount; }
    bool IsEngineAsset() const { return m_bEngineAsset; }

protected:
    void SetKey(const wstring& _Key) { m_key = _Key; }
    void SetRelativePath(const wstring& _RelativePath) { m_relativePath = _RelativePath; }

private:
    void AddRef() { ++m_refCount; }
    void Release()
    {
        --m_refCount;
        if (0 >= m_refCount)
        {
            delete this;
        }
    }

public:
    virtual int Save(const wstring& _strRelativePath) { return E_FAIL; }
    virtual int Load(const wstring& _strFilePath) { return E_FAIL; }

    virtual Asset* Clone() = 0;

public:
    Asset(ASSET_TYPE _Type, bool _bEngineAsset);
    Asset(const Asset& _Other);
    virtual ~Asset();

    friend class AssetMgr;
    friend class FBXLoader;

    template <typename T>
    friend class Ptr;
};

} // namespace forest
