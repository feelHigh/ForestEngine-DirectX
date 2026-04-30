#include "pch.h"
#include "Asset.h"


namespace forest
{
Asset::Asset(ASSET_TYPE _Type, bool _bEngineAsset)
    : m_type(_Type)
    , m_refCount(0)
    , m_bEngineAsset(_bEngineAsset)
{
}

Asset::Asset(const Asset& _Other)
    : Entity(_Other)
    , m_key(_Other.m_key)
    , m_relativePath(_Other.m_relativePath)
    , m_type(_Other.m_type)
    , m_refCount(0)
    , m_bEngineAsset(_Other.m_bEngineAsset)
{
}

Asset::~Asset()
{
}

} // namespace forest
