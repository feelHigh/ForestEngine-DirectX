#pragma once

#include "Component.h"
#include "Frustum.h"


namespace forest
{
enum class PROJ_TYPE
{
    ORTHOGRAPHIC, // orthographic
    PERSPECTIVE,  // perspective
};

class Camera : public Component
{
private:
    Frustum m_frustum;

    PROJ_TYPE m_projType; // projection type

    // Perspective
    float m_fOV; // Field Of View

    // Orthographic
    float m_width; // ortho view width
    float m_scale; // ortho zoom factor

    // Both
    float m_aspectRatio; // width / height
    float m_near;        // near plane distance
    float m_far;         // far plane distance

    UINT m_layerMask;

    int m_iCamPriority;

    bool m_bHDRI;

    // matrices
    Matrix m_matPrevView;
    Matrix m_matView;
    Matrix m_matViewInv;
    Matrix m_matProj;
    Matrix m_matProjInv;

    // sorted draw lists
    map<ULONG64, vector<tInstObj>> m_mapInstGroup_D; // Deferred
    map<ULONG64, vector<tInstObj>> m_mapInstGroup_F; // Forward ( Opaque, Mask )
    map<INT_PTR, vector<tInstObj>> m_mapSingleObj;   // Single Object

    vector<GameObject*> m_vecSkybox;
    vector<GameObject*> m_vecDecal;
    vector<tInstObj> m_vecTransparent;
    vector<GameObject*> m_vecPostProcess;

    vector<GameObject*> m_vecShadow;

public:
    PROJ_TYPE GetProjType() const { return m_projType; }
    void SetProjType(PROJ_TYPE _Type) { m_projType = _Type; }

    float GetScale() const { return m_scale; }
    void SetScale(float _Scale) { m_scale = _Scale; }

    float GetFOV() const { return m_fOV; }
    void SetFOV(float _FOV) { m_fOV = _FOV; }

    float GetAspectRatio() const { return m_aspectRatio; }

    float GetNear() const { return m_near; }
    void SetNear(float _near) { m_near = _near; }

    float GetFar() const { return m_far; }
    void SetFar(float _far) { m_far = _far; }

    UINT GetLayerMask() const { return m_layerMask; }
    void LayerMask(UINT _LayerMask) { m_layerMask = _LayerMask; }
    void LayerMask(UINT _LayerIdx, bool _bMask);
    void LayerMask(Level* _CurLevel, const wstring& _strLayerName, bool _bMask);
    void LayerMaskAll() { m_layerMask = 0xffffffff; }

    int GetCameraPriority() const { return m_iCamPriority; }
    void SetCameraPriority(int _Priority) { m_iCamPriority = _Priority; }

    bool IsHDRI() const { return m_bHDRI; }
    void SetHDRI(bool _Enable) { m_bHDRI = _Enable; }

    const Matrix& GetViewMat() const { return m_matView; }
    const Matrix& GetViewInvMat() const { return m_matViewInv; }
    const Matrix& GetProjMat() const { return m_matProj; }
    const Matrix& GetProjInvMat() const { return m_matProjInv; }

    void Resize(Vec2 Resolution);

    tRay GetRay();

public:
    virtual void begin() override;
    virtual void finaltick() override;

    void SortObject();
    void SortShadowMapObject(UINT _MobilityType = 0);

public:
    void render_Deferred();
    void render_Forward();
    void render_Postprocess();
    void render_DepthOnly(Ptr<Texture> _DepthMapTex);

private:
    void render_Inst(const map<ULONG64, vector<tInstObj>>& _Group);

    void render_Decal();
    void render_SSAO();
    void render_Light();
    void render_Merge();
    void render_Transparent();

    void render_Clear();

private:
    void render(vector<GameObject*>& _vecObj);
    void render_OutLine();
    void render_IDMap();
    void render_DepthOnly(vector<GameObject*>& _vecObj);

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(Camera);

public:
    Camera();
    Camera(const Camera& origin);
    virtual ~Camera();
};

} // namespace forest
