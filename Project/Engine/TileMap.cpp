#include "pch.h"
#include "TileMap.h"

#include "StructuredBuffer.h"

#include "AssetMgr.h"
#include "Mesh.h"

#include "Transform.h"


namespace forest
{
TileMap::TileMap()
    : RenderComponent(COMPONENT_TYPE::TILEMAP)
    , m_iTileCountX(1)
    , m_iTileCountY(1)
    , m_vTileRenderSize()
    , m_tileAtlas()
    , m_vTilePixelSize()
    , m_vSliceSizeUV()
    , m_vecTileInfo{}
    , m_tileInfoBuffer(nullptr)
{
    SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"TileMapMtrl"), 0);

    m_tileInfoBuffer = new StructuredBuffer;

    SetTileCount(m_iTileCountX, m_iTileCountY);

    SetFrustumCheck(false);
    SetCastShadow(false);
}

TileMap::TileMap(const TileMap& origin)
    : RenderComponent(origin)
    , m_iTileCountX(origin.m_iTileCountX)
    , m_iTileCountY(origin.m_iTileCountY)
    , m_vTileRenderSize(origin.m_vTileRenderSize)
    , m_tileAtlas(origin.m_tileAtlas)
    , m_vTilePixelSize(origin.m_vTilePixelSize)
    , m_vSliceSizeUV(origin.m_vSliceSizeUV)
    , m_vecTileInfo(origin.m_vecTileInfo)
    , m_tileInfoBuffer(nullptr)
{
    if (nullptr != origin.m_tileInfoBuffer)
    {
        m_tileInfoBuffer = origin.m_tileInfoBuffer->Clone();
    }
}

TileMap::~TileMap()
{
    if (nullptr != m_tileInfoBuffer)
        delete m_tileInfoBuffer;
}

void TileMap::finaltick()
{
    RenderComponent::finaltick();

    // Resize to (tile count * tile render size)
    Vec3 vTileMapSize = Vec3(m_iTileCountX * m_vTileRenderSize.x, m_iTileCountY * m_vTileRenderSize.y, 1.f);
    GetTransform()->SetLocalScale(vTileMapSize);
}

void TileMap::UpdateData()
{
    // Bind atlas texture to material
    GetMaterial(0)->SetTexParam(TEX_0, m_tileAtlas);

    // Tile column/row counts
    GetMaterial(0)->SetScalarParam(INT_0, m_iTileCountX);
    GetMaterial(0)->SetScalarParam(INT_1, m_iTileCountY);

    // Single-tile slice size in atlas UV space
    GetMaterial(0)->SetScalarParam(VEC2_0, m_vSliceSizeUV);

    // Upload per-tile info to the structured buffer
    m_tileInfoBuffer->SetData(m_vecTileInfo.data(), (UINT)m_vecTileInfo.size());

    // Bind tile structured buffer at t22
    m_tileInfoBuffer->UpdateData(22);

    GetMaterial(0)->UpdateData();

    GetTransform()->UpdateData();
}

void TileMap::render()
{
    UpdateData();

    GetMesh()->render(0);
}

void TileMap::render(Ptr<Material> _mtrl)
{
    // Bind atlas texture to material
    _mtrl->SetTexParam(TEX_0, m_tileAtlas);

    // Tile column/row counts
    _mtrl->SetScalarParam(INT_0, m_iTileCountX);
    _mtrl->SetScalarParam(INT_1, m_iTileCountY);

    // Single-tile slice size in atlas UV space
    _mtrl->SetScalarParam(VEC2_0, m_vSliceSizeUV);

    // Upload per-tile info to the structured buffer
    m_tileInfoBuffer->SetData(m_vecTileInfo.data(), (UINT)m_vecTileInfo.size());

    // Bind tile structured buffer at t22
    m_tileInfoBuffer->UpdateData(22);

    _mtrl->UpdateData();

    GetTransform()->UpdateData();

    GetMesh()->render(0);
}

void TileMap::render(UINT _Subset)
{
    render();
}

void TileMap::SetTileAtlas(Ptr<Texture> _Atlas, Vec2 _TilePixelSize)
{
    m_tileAtlas = _Atlas;
    m_vTilePixelSize = _TilePixelSize;

    m_vSliceSizeUV = Vec2(m_vTilePixelSize.x / m_tileAtlas->GetWidth(), m_vTilePixelSize.y / m_tileAtlas->GetHeight());
}

void TileMap::SetTileCount(UINT _TileCountX, UINT _TileCountY)
{
    int originX = m_iTileCountX;
    int originY = m_iTileCountY;

    m_iTileCountX = _TileCountX;
    m_iTileCountY = _TileCountY;

    vector<tTileInfo> vecTemp;
    m_vecTileInfo.swap(vecTemp);
    m_vecTileInfo.resize(m_iTileCountX * m_iTileCountY);

    if (!vecTemp.empty())
    {
        // Tilemap was expanded
        if ((int)m_iTileCountX > originX || (int)m_iTileCountY > originY)
        {
            for (int y = 0; y < originY; y++)
            {
                for (int x = 0; x < originX; x++)
                {
                    m_vecTileInfo[y * m_iTileCountX + x] = vecTemp[y * originX + x];
                }
            }
        }
        else
        {
            // Tilemap was shrunk
            for (UINT y = 0; y < m_iTileCountY; y++)
            {
                for (UINT x = 0; x < m_iTileCountX; x++)
                {
                    m_vecTileInfo[y * m_iTileCountX + x] = vecTemp[y * originX + x];
                }
            }
        }
    }

    m_tileInfoBuffer->Create(sizeof(tTileInfo), m_iTileCountX * m_iTileCountY, SB_TYPE::READ_ONLY, true);
}

void TileMap::SetTileIndex(UINT _Row, UINT _Col, UINT _ImgIdx)
{
    if (nullptr == m_tileAtlas)
        return;

    UINT idx = _Row * m_iTileCountX + _Col;

    // Compute the atlas cell to render for this tile
    UINT MaxCol = UINT(m_tileAtlas->GetWidth() / m_vTilePixelSize.x);
    UINT iRow = _ImgIdx / MaxCol;
    UINT iCol = _ImgIdx % MaxCol;

    m_vecTileInfo[idx].vLeftTopUV =
        Vec2((iCol * m_vTilePixelSize.x) / m_tileAtlas->GetWidth(), (iRow * m_vTilePixelSize.y) / m_tileAtlas->GetHeight());

    m_vecTileInfo[idx].bRender = 1;
    m_vecTileInfo[idx].ImageIndex = _ImgIdx;
}

UINT TileMap::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += RenderComponent::SaveToLevelFile(_File);

    fwrite(&m_iTileCountX, sizeof(UINT), 1, _File);
    fwrite(&m_iTileCountY, sizeof(UINT), 1, _File);
    fwrite(&m_vTileRenderSize, sizeof(Vec2), 1, _File);

    MemoryByte += SaveAssetRef(m_tileAtlas, _File);

    fwrite(&m_vTilePixelSize, sizeof(Vec2), 1, _File);
    fwrite(&m_vSliceSizeUV, sizeof(Vec2), 1, _File);

    size_t InfoCount = m_vecTileInfo.size();
    fwrite(&InfoCount, sizeof(size_t), 1, _File);
    fwrite(m_vecTileInfo.data(), sizeof(tTileInfo), InfoCount, _File);

    MemoryByte += sizeof(UINT);
    MemoryByte += sizeof(UINT);
    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(size_t);
    MemoryByte += UINT(sizeof(tTileInfo) * InfoCount);

    return MemoryByte;
}

UINT TileMap::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    MemoryByte += RenderComponent::LoadFromLevelFile(_File);

    fread(&m_iTileCountX, sizeof(UINT), 1, _File);
    fread(&m_iTileCountY, sizeof(UINT), 1, _File);
    fread(&m_vTileRenderSize, sizeof(Vec2), 1, _File);

    MemoryByte += LoadAssetRef(m_tileAtlas, _File);

    fread(&m_vTilePixelSize, sizeof(Vec2), 1, _File);
    fread(&m_vSliceSizeUV, sizeof(Vec2), 1, _File);

    size_t InfoCount = 0;
    fread(&InfoCount, sizeof(size_t), 1, _File);
    m_vecTileInfo.resize(InfoCount);
    fread(m_vecTileInfo.data(), sizeof(tTileInfo), InfoCount, _File);

    MemoryByte += sizeof(UINT);
    MemoryByte += sizeof(UINT);
    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(Vec2);
    MemoryByte += sizeof(size_t);
    MemoryByte += UINT(sizeof(tTileInfo) * InfoCount);

    return MemoryByte;
}

} // namespace forest
