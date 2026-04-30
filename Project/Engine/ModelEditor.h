#pragma once
#include "Editor.h"


namespace forest
{
class GameObjectEx;
class Camera;

class StructuredBuffer;

class Texture;
class MeshData;

struct tBoneSocket;

class ModelEditor : public Editor
{
private:
    GameObjectEx* m_modelObj;
    tMTBone* m_selectedBone;
    tBoneSocket* m_selectedBoneSocket;
    GameObject* m_selectedPreviewObj;

    bool m_bDrawWireFrame;
    bool m_bRenderFloor;
    bool m_bMeshSaved;
    wstring m_meshDataPath;
    bool m_bMeshDataSaved;

    wstring m_recentPath;

    // Viewport
    vector<tInstObj> m_vecDeferred;
    vector<tInstObj> m_vecForward;
    vector<tInstObj> m_vecTransparent;

    Ptr<Texture> m_viewportRTTex;
    Ptr<Texture> m_viewportFloatRTTex;
    Ptr<Texture> m_viewportDSTex;

    Camera* m_viewportCam;
    GameObjectEx* m_lightObj;
    GameObjectEx* m_skyBoxObj;
    GameObjectEx* m_floorObj;
    GameObjectEx* m_toneMappingObj;
    StructuredBuffer* m_lightBuffer;

    bool m_viewportFocused;
    bool m_viewportHovered;
    ImGuizmo::OPERATION m_gizmoType;
    ImGuizmo::MODE m_gizmoMode;

public:
    virtual void init() override;
    virtual void tick() override;
    virtual void finaltick() override;
    virtual void render(bool* open) override;

private:
    void render();
    void render(const vector<tInstObj>& _vecObj);

private:
    void DrawViewport();
    void SortObject();
    void render_ShadowMap();
    void render_ImGizmo();

    void DrawDetails();
    void DrawSkeletonTree();
    void DrawBoneSocket(tMTBone& _Bone);
    void SkeletonRe(vector<tMTBone>& _vecBone, int _BoneIdx, int _NodeOpenFlag);
    void DrawAnimation(GameObject* _Obj, const string& _TreeNodeName);
    void finaltick_ModelEditor(GameObject* _Obj);

public:
    void Resize(Vec2 resolution);
    void SetModel(Ptr<MeshData> _MeshData);
    void NotifiedAnimationLoaded();

    bool IsViewportFocused() const { return m_viewportFocused; }
    bool IsViewportHovered() const { return m_viewportHovered; }

public:
    ModelEditor();
    virtual ~ModelEditor();
};

} // namespace forest
