#pragma once
#include "Ptr.h"
#include "Texture.h"


namespace forest
{
class GameObject;
class Camera;
class Light2D;
class Light;
class MRT;

class StructuredBuffer;

class RenderMgr : public Singleton<RenderMgr>
{
    SINGLE(RenderMgr);

private:
    // MRT
    MRT* m_arrMRT[(UINT)MRT_TYPE::END];

    // Camera
    Camera* m_mainCam;
    vector<Camera*> m_vecCam;
    Camera* m_editorCam;

    // Render Texture
    Ptr<Texture> m_rTCopyTex;
    Ptr<Texture> m_iDMapTex;
    Ptr<Texture> m_iDMapDSTex;
    Ptr<Texture> m_postProcessTex_LDRI;
    Ptr<Texture> m_postProcessTex_HDRI;
    Ptr<Texture> m_floatRTTex;

    // Light
    StructuredBuffer* m_light2DBuffer;
    vector<Light2D*> m_vecLight2D;

    StructuredBuffer* m_lightBuffer;
    vector<Light*> m_vecLight;

    // Debug
    list<tDebugShapeInfo> m_dbgShapeInfo;
    GameObject* m_pDebugObj;
    bool m_bShowDebugRender;

    // NoiseTexture
    vector<Ptr<Texture>> m_vecNoiseTex;

    // Post Effect
    Ptr<Texture> m_depthOnlyTex;
    GameObject* m_postEffectObj;

    // Post Process
    bool m_bEnableBloom;
    const UINT m_bloomLevels;

    // LDRI Bloom
    Ptr<Texture> m_bloomRTTex_LDRI;
    vector<Ptr<Texture>> m_bloomTextures_LDRI;
    vector<Ptr<Texture>> m_blurTextures;
    GameObject* m_samplingObj;
    GameObject* m_blurXObj;
    GameObject* m_blurYObj;
    GameObject* m_combineObj;

    // HDRI Bloom
    vector<Ptr<Texture>> m_bloomTextures_HDRI;
    GameObject* m_bloomDownObj;
    GameObject* m_bloomUpObj;
    GameObject* m_toneMappingObj;

    // Depth Masking
    bool m_bEnableDepthMasking;
    Ptr<Texture> m_depthMaskingTex;
    GameObject* m_depthMaskingObj;
    UINT m_depthMaskingLayerMask;

    // Depth of Field
    bool m_bEnableDOF;
    GameObject* m_dOFObj;

    // Motion Blur
    bool m_bEnableMotionBlur;
    Ptr<Texture> m_motionVectorTex;
    GameObject* m_motionBlurObj;

    // Camera Preview
    Ptr<Texture> m_cameraPreviewTex;

    // Render function pointer
    void (RenderMgr::*RENDER_FUNC)(void);

public:
    MRT* GetMRT(MRT_TYPE _type) const { return m_arrMRT[(UINT)_type]; }

    void RegisterCamera(Camera* _Cam, int _Idx);
    void RegisterEditorCamera(Camera* _Cam) { m_editorCam = _Cam; }

    void AddDebugShapeInfo(const tDebugShapeInfo& _info) { m_dbgShapeInfo.push_back(_info); }

    bool IsShowDebugRender() const { return m_bShowDebugRender; }
    void SetShowDebugRender(bool _OnOff) { m_bShowDebugRender = _OnOff; }

    bool IsEnableBloom() const { return m_bEnableBloom; }
    void SetEnableBloom(bool _bEnable) { m_bEnableBloom = _bEnable; }

    void RegisterLight2D(Light2D* _Light2D) { m_vecLight2D.push_back(_Light2D); }
    void RegisterLight(Light* _Light) { m_vecLight.push_back(_Light); }

    void ActiveEditorMode(bool _bActive);

    bool IsEnableDepthMasking() const { return m_bEnableDepthMasking; }
    void SetEnableDepthMasking(bool _bEnable) { m_bEnableDepthMasking = _bEnable; }

    UINT GetDepthMaskingLayerMask() const { return m_depthMaskingLayerMask; }
    void DepthMaskingLayerMask(UINT _LayerIdx, bool _bMask);

    bool IsEnableDOF() const { return m_bEnableDOF; }
    void SetEnableDOF(bool _bEnable) { m_bEnableDOF = _bEnable; }

    bool IsEnableMotionBlur() const { return m_bEnableMotionBlur; }
    void SetEnableMotionBlur(bool _bEnable) { m_bEnableMotionBlur = _bEnable; }

public:
    Camera* GetMainCamera() const { return m_mainCam; };
    Camera* GetCamera(int _Idx) const;
    Camera* GetEditorCamera() const { return m_editorCam; };
    void ClearCamera()
    {
        m_mainCam = nullptr;
        m_vecCam.clear();
    }

public:
    void init();
    void render();

public:
    void CopyRTTexToRTCopyTex();
    void CopyToPostProcessTex_LDRI();
    void CopyToPostProcessTex_HDRI();

    void BlurTexture(Ptr<Texture> _BlurTargetTex, UINT _BlurLevel, bool ApplyThreshold = false);

    void Resize_Release();
    void Resize(Vec2 Resolution);

    Ptr<Texture> GetRTCopyTex() const { return m_rTCopyTex; }
    Ptr<Texture> GetIDMapTex() const { return m_iDMapTex; }
    Ptr<Texture> GetIDMapDSTex() const { return m_iDMapDSTex; }
    Ptr<Texture> GetPostProcessTex_LDRI() const { return m_postProcessTex_LDRI; }
    Ptr<Texture> GetPostProcessTex_HDRI() const { return m_postProcessTex_HDRI; }
    Ptr<Texture> GetDepthOnlyTex() const { return m_depthOnlyTex; }
    Ptr<Texture> GetBloomRTTex_LDRI() const { return m_bloomRTTex_LDRI; }
    Ptr<Texture> GetDepthMaskingTex() const { return m_depthMaskingTex; }
    Ptr<Texture> GetMotionVectorTex() const { return m_motionVectorTex; }
    Ptr<Texture> GetCameraPreviewTex() const { return m_cameraPreviewTex; }

    const vector<Light2D*>& GetvecLight2D() const { return m_vecLight2D; }
    const vector<Light*>& GetvecLight() const { return m_vecLight; }

private:
    void CreateRTCopyTex(Vec2 Resolution);
    void CreateIDMapTex(Vec2 Resolution);
    void CreateDepthOnlyTex(Vec2 Resolution);
    void CreateMotionVectorTex(Vec2 Resolution);
    void CreatePostProcessTex(Vec2 Resolution);
    void CreateBloomTextures(Vec2 Resolution);
    void CreateCameraPreviewTex(Vec2 Resolution);
    void CreateMRT(Vec2 Resolution);

public:
    void render_postprocess_LDRI();
    void render_postprocess_HDRI();

private:
    // post-process steps shared by LDR and HDR
    void render_postprocess();

public:
    void render_StaticShadowDepth();

private:
    void render_Clear(const Vec4& Color);

    void render_play();
    void render_editor();
    void render_CameraPreview();

    void render_debug();
    void render_DynamicShadowDepth();

    // bind per-frame resources
    void UpdateData();

public:
    // clear per-frame resources
    void Clear();
};

} // namespace forest
