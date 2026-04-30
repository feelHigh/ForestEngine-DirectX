#pragma once
#include "ComputeShader.h"


namespace forest
{
class WeightMapShader : public ComputeShader
{
private:
    StructuredBuffer* m_weightMap;
    StructuredBuffer* m_raycastInfo;

    Ptr<Texture> m_brushArrTex;
    Vec2 m_brushScale;
    int m_brushIdx;
    int m_weightIdx; // weight channel to paint into

    int m_width;
    int m_height;

public:
    void SetWeightMap(StructuredBuffer* _pWeightMap, UINT _iWidth, UINT _iHeight)
    {
        m_weightMap = _pWeightMap;
        m_width = _iWidth;
        m_height = _iHeight;
    }
    void SetInputBuffer(StructuredBuffer* _pRaycastData) { m_raycastInfo = _pRaycastData; }
    void SetBrushArrTex(Ptr<Texture> _pBrushTex) { m_brushArrTex = _pBrushTex; }
    void SetBrushScale(Vec2 _vScale) { m_brushScale = _vScale; }
    void SetBrushIndex(int _iIdx) { m_brushIdx = _iIdx; }
    void SetWeightIdx(int _iIdx) { m_weightIdx = _iIdx; }

public:
    virtual int UpdateData() override;
    virtual void UpdateGroupCount() override;
    virtual void Clear() override;

public:
    WeightMapShader();
    virtual ~WeightMapShader();
};

} // namespace forest
