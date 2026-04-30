#pragma once
#include "Editor.h"
#include "TileMap.h"


namespace forest
{
enum class DRAW_MODE
{
    PAINT,
    ERASER,
    FILL
};

class TileMapEditor : public Editor
{
private:
    TileMap* m_tileMap;

    ImVec2 m_viewportOffset;
    float m_viewportScale;

    int m_selectedImgIdx;
    DRAW_MODE m_drawMode;

public:
    virtual void init() override{};
    virtual void tick() override{};
    virtual void finaltick() override;
    virtual void render(bool* open) override;

private:
    void render();

public:
    void SetTileMap(TileMap* _obj) { m_tileMap = _obj; }

    void DrawViewport();
    void DrawDetails();
    void DrawTileSet();

private:
    void FillTileMap(int _startX, int _startY, int _TargetIdx);

public:
    TileMapEditor();
    virtual ~TileMapEditor();
};

} // namespace forest
