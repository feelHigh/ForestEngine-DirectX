#pragma once
#include "RenderComponent.h"

#include "HeightMapShader.h"
#include "RaycastShader.h"
#include "WeightMapShader.h"


namespace forest
{
enum class LANDSCAPE_MODE
{
    HEIGHT_MAP,
    SPLAT,
    NONE,
};

struct tWeight_4
{
    float arrWeight[4];
};

class LandScape : public RenderComponent
{
private:
    UINT m_faceX;
    UINT m_faceZ;

    Ptr<HeightMapShader> m_cSHeightMap;
    Ptr<Texture> m_heightMapTex;

    Ptr<RaycastShader> m_cSRaycast;
    StructuredBuffer* m_crossBuffer; // Receives mouse-picked hit info

    Ptr<WeightMapShader> m_cSWeightMap;
    StructuredBuffer* m_weightMapBuffer;
    UINT m_weightWidth;  // Weight map columns
    UINT m_weightHeight; // Weight map rows
    UINT m_weightIdx;    // Channel index to increment

    Ptr<Texture> m_tileArrTex; // Tile texture array

    LANDSCAPE_MODE m_mode;

    Ptr<Texture> m_brushTex;
    float m_brushStrength;
    Vec2 m_brushScale; // Brush size as ratio of overall terrain

public:
    void SetHeightMap(Ptr<Texture> _HeightMap) { m_heightMapTex = _HeightMap; }

    LANDSCAPE_MODE GetLandScapeMode() const { return m_mode; }
    void SetLandScapeMode(LANDSCAPE_MODE _Mode) { m_mode = _Mode; }

    Ptr<Texture> GetBrushTex() const { return m_brushTex; }
    void SetBrushTex(Ptr<Texture> _Tex) { m_brushTex = _Tex; }

    float GetBrushStrength() const { return m_brushStrength; }
    void SetBrushStrength(float _Strength) { m_brushStrength = _Strength; }

    Vec2 GetBrushScale() const { return m_brushScale; }
    void SetBrushScale(Vec2 _Scale) { m_brushScale = _Scale; }

private:
    void Init();
    void CreateMesh();
    void CreateComputeShader();
    void CreateTexture();

public:
    void Raycasting();

public:
    virtual void finaltick() override;
    virtual void UpdateData() override;
    virtual void render() override;
    virtual void render(Ptr<Material> _mtrl) override;
    virtual void render(UINT _Subset) override;

public:
    CLONE(LandScape);

    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

public:
    LandScape();
    virtual ~LandScape();
};

} // namespace forest
