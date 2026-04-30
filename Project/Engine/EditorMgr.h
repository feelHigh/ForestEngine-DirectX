#pragma once
#include "LevelEditor.h"
#include "MaterialEditor.h"
#include "BlueprintEditor.h"
#include "SpriteEditor.h"
#include "ModelEditor.h"
#include "TileMapEditor.h"
#include "Physics2DMaterialEditor.h"
#include "PhysicMaterialEditor.h"
#include "SoundEditor.h"


namespace forest
{
class Editor;
class GameObject;
class GameObjectEx;

class EditorMgr : public Singleton<EditorMgr>
{
    SINGLE(EditorMgr);

private:
    bool m_bEnabled; // editor on/off
    Editor* m_arrEditor[(UINT)EDITOR_TYPE::END];

    GameObject* m_selectedObj;
    bool m_bLockSelectedObj;

    Vec2 m_viewportSize;
    Vec2 m_viewportMousePos;

    vector<GameObjectEx*> m_vecEditorObj;

    HANDLE m_hObserver;
    bool m_bContentAutoLoad;

public:
    void init();
    void tick();
    void render();

public:
    bool IsEnabled() const { return m_bEnabled; }

    GameObject* GetSelectedObject() const { return m_selectedObj; }
    void SetSelectedObject(GameObject* obj);

    bool IsLockSelectedObject() const { return m_bLockSelectedObj; }
    void LockSelectedObject(bool _bLock) { m_bLockSelectedObj = _bLock; }

    void SetViewportSize(Vec2 size) { m_viewportSize = size; }
    Vec2 GetViewportSize() const { return m_viewportSize; }

    void SetViewportMousePos(Vec2 pos) { m_viewportMousePos = pos; }
    Vec2 GetViewportMousePos() const { return m_viewportMousePos; }

    bool IsContentAutoLoad() const { return m_bContentAutoLoad; }
    void SetContentAutoLoad();

public:
    Editor* GetEditor(EDITOR_TYPE _Type) const { return m_arrEditor[(UINT)_Type]; }
    LevelEditor* GetLevelEditor() const { return (LevelEditor*)m_arrEditor[(UINT)EDITOR_TYPE::LEVEL]; }
    MaterialEditor* GetMaterialEditor() const { return (MaterialEditor*)m_arrEditor[(UINT)EDITOR_TYPE::MATERIAL]; }
    BlueprintEditor* GetBlueprintEditor() const { return (BlueprintEditor*)m_arrEditor[(UINT)EDITOR_TYPE::BLUEPRINT]; }
    SpriteEditor* GetSpriteEditor() const { return (SpriteEditor*)m_arrEditor[(UINT)EDITOR_TYPE::SPRITE]; }
    ModelEditor* GetModelEditor() const { return (ModelEditor*)m_arrEditor[(UINT)EDITOR_TYPE::MODEL]; }
    TileMapEditor* GetTileMapEditor() const { return (TileMapEditor*)m_arrEditor[(UINT)EDITOR_TYPE::TILEMAP]; }
    Physics2DMaterialEditor* GetPhysics2DMaterialEditor() const
    {
        return (Physics2DMaterialEditor*)m_arrEditor[(UINT)EDITOR_TYPE::PHYSICS2D_MATERIAL];
    }
    PhysicMaterialEditor* GetPhysicMaterialEditor() const { return (PhysicMaterialEditor*)m_arrEditor[(UINT)EDITOR_TYPE::PHYSIC_MATERIAL]; }
    SoundEditor* GetSoundEditor() const { return (SoundEditor*)m_arrEditor[(UINT)EDITOR_TYPE::SOUND]; }

private:
    void SetDarkThemeColors();
    void SetImGuizmoStyle();

private:
    void ObserveContent();
};

} // namespace forest
