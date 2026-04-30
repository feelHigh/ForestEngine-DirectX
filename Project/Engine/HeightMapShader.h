#pragma once
#include "ComputeShader.h"

#include "ptr.h"
#include "Texture.h"


namespace forest
{
class StructuredBuffer;

class HeightMapShader : public ComputeShader
{
private:
    Ptr<Texture> m_pHeightMap;
    Ptr<Texture> m_pBrushTex;
    Vec2 m_vScale;    // brush size
    float m_strength; // brush strength
    int m_iBrushIdx;
    StructuredBuffer* m_pInput; // ray-hit position from raycast CS

public:
    void SetHeightMap(Ptr<Texture> _pTex) { m_pHeightMap = _pTex; }
    void SetBrushTex(Ptr<Texture> _pTex) { m_pBrushTex = _pTex; }
    void SetBrushStrength(float _Strength) { m_strength = _Strength; }
    void SetBrushScale(Vec2 _vScale) { m_vScale = _vScale; }
    void SetBrushIndex(int _iIdx) { m_iBrushIdx = _iIdx; }
    void SetInputBuffer(StructuredBuffer* _pInput) { m_pInput = _pInput; }

public:
    virtual int UpdateData() override;
    virtual void UpdateGroupCount() override;
    virtual void Clear() override;

public:
    HeightMapShader();
    virtual ~HeightMapShader();
};
} // namespace forest
