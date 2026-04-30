#pragma once
#pragma once
#include "Editor.h"
#include "Outliner.h"
#include "ContentBrowser.h"
#include "Ptr.h"
#include "Texture.h"


namespace forest
{
class LevelEditor : public Editor
{
private:
    bool m_viewportFocused;
    bool m_viewportHovered;

    Outliner m_outliner;
    ContentBrowser m_contentBrowser;

    ImGuizmo::OPERATION m_gizmoType;
    ImGuizmo::MODE m_gizmoMode;
    bool m_bEnableGizmo;

    bool m_bShowEditor[(UINT)EDITOR_TYPE::END];

    Ptr<Texture> m_playButtonTex;
    Ptr<Texture> m_simulateButtonTex;
    Ptr<Texture> m_stepButtonTex;
    Ptr<Texture> m_pauseButtonTex;
    Ptr<Texture> m_stopButtonTex;
    Ptr<Texture> m_translateButtonTex;
    Ptr<Texture> m_rotateButtonTex;
    Ptr<Texture> m_scaleButtonTex;
    Ptr<Texture> m_localButtonTex;
    Ptr<Texture> m_worldButtonTex;

    ASSET_TYPE m_modalAssetType;

private:
    // Windows Menu 
    bool m_bShowWorldSettings;
    bool m_bShowViewport;
    bool m_bShowIDMap;
    bool m_bShowOutliner;
    bool m_bShowContentBrowser;
    bool m_bShowToolbar;
    bool m_bShowAssets;
    bool m_bShowOutputLog;
    bool m_bShowPhysics2DMgr;
    bool m_bShowPhysicsMgr;
    bool m_bShowTagsAndLayers;
    bool m_bShowMRT;
    bool m_bShowSSAO;

public:
    virtual void init() override;
    virtual void tick() override;
    virtual void finaltick() override;
    virtual void render(bool* open) override{}; // Not Used
    void render();

private:
    void render_MenuBar();
    void render_WorldSettings();
    void render_Viewport();
    void render_ImGuizmo();
    void render_Toolbar();
    void render_Assets();
    void render_Physics2DMgr();
    void render_PhysicsMgr();
    void render_TagsAndLayers();
    void render_MRT();
    void render_SSAO();
    void render_CamPreview();

private:
    void CreateAssetModal();

public:
    bool IsViewportFocused() const { return m_viewportFocused; }
    bool IsViewportHovered() const { return m_viewportHovered; }

public:
    void ShowEditor(EDITOR_TYPE _Type, bool _show) { m_bShowEditor[(UINT)_Type] = _show; }

public:
    LevelEditor();
    virtual ~LevelEditor();
};

} // namespace forest
