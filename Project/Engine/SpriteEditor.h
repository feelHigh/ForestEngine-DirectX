#pragma once
#include "Editor.h"
#include "Anim2D.h"


namespace forest
{
struct tSprite
{
    ImRect Rect;
    bool bViewport_Selected;
    bool bSpriteList_Selected;
};

class SpriteEditor : public Editor
{
private:
    Ptr<Texture> m_pTex;

    ImVector<tSprite> m_sprites;
    ImRect m_dragRect;
    ImVec2 m_viewportOffset;
    float m_viewportScale;

    int m_lineCheckFlag;

    Anim2D* m_pAnim;
    int m_animFPS;
    bool m_bAnimPlay;
    Vec2 m_vAnimBackGround;
    Vec2 m_vGlobalOffset;

    int m_cellWidth;
    int m_cellHeight;

    bool m_bEmptyAutoErase;

public:
    virtual void init() override;
    virtual void tick() override{};
    virtual void finaltick() override;
    virtual void render(bool* open) override;

private:
    void render();

private:
    void DrawViewport();
    void DrawDetails();
    void DrawSpriteList();

    void DrawAnimationViewport();
    void DrawAnimationList();

private:
    int ExtractSprite(tPixel* pPixel, int _x, int _y, int _width, int _height);
    int AlignSprite(tSprite& _sprite);

public:
    SpriteEditor();
    virtual ~SpriteEditor();
};

} // namespace forest
