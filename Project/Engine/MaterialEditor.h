#pragma once
#include "Editor.h"


namespace forest
{
class Camera;
class GameObjectEx;

class MaterialEditor : public Editor
{
private:
    Ptr<Material> m_mtrl;

    // Viewport
    Ptr<Texture> m_viewportRTTex;
    Camera* m_viewportCam;
    GameObjectEx* m_viewportObj;
    GameObjectEx* m_lightObj;
    StructuredBuffer* m_lightBuffer;

public:
    virtual void init() override;
    virtual void tick() override;
    virtual void finaltick() override;
    virtual void render(bool* open) override;

private:
    void render();

private:
    void DrawViewport();
    void DrawDetails();

public:
    void SetMaterial(Ptr<Material> _Mtrl) { m_mtrl = _Mtrl; }

public:
    MaterialEditor();
    virtual ~MaterialEditor();
};

} // namespace forest
