#pragma once

#include "RenderComponent.h"


namespace forest
{
class StructuredBuffer;

struct tTileInfo
{
    Vec2 vLeftTopUV = Vec2();
    int bRender = false;
    int ImageIndex = -1;
};

class TileMap : public RenderComponent
{
private:
    UINT m_iTileCountX;     // Tile columns
    UINT m_iTileCountY;     // Tile rows
    Vec2 m_vTileRenderSize; // Per-tile render size in level units

    Ptr<Texture> m_tileAtlas;
    Vec2 m_vTilePixelSize; // Per-tile size in atlas pixels
    Vec2 m_vSliceSizeUV;

    vector<tTileInfo> m_vecTileInfo;
    StructuredBuffer* m_tileInfoBuffer;

public:
    UINT GetTileCountX() const { return m_iTileCountX; }
    UINT GetTileCountY() const { return m_iTileCountY; }
    void SetTileCount(UINT _TileCountX, UINT _TileCountY);

    Vec2 GetTileRenderSize() const { return m_vTileRenderSize; }
    void SetTileRenderSize(Vec2 _size) { m_vTileRenderSize = _size; }

    void SetTileAtlas(Ptr<Texture> _Atlas, Vec2 _TilePixelSize);
    Ptr<Texture> GetTileAtlas() const { return m_tileAtlas; }

    Vec2 GetTilePixelSize() const { return m_vTilePixelSize; }

    void SetTileIndex(UINT _Row, UINT _Col, UINT _ImgIdx); // Map atlas cell ImgIdx to tile at (row, col)

public:
    virtual void finaltick() override;
    virtual void UpdateData() override;
    virtual void render() override;
    virtual void render(Ptr<Material> _mtrl) override;
    virtual void render(UINT _Subset) override;

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(TileMap);

public:
    TileMap();
    TileMap(const TileMap& origin);
    virtual ~TileMap();

    friend class TileMapEditor;
};

} // namespace forest
