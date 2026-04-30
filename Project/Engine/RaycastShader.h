#pragma once

#include "ComputeShader.h"
#include "Texture.h"


namespace forest
{
class StructuredBuffer;

class RaycastShader : public ComputeShader
{
private:
    Ptr<Texture> m_pHeightMap;

    // terrain face counts
    UINT m_iXFace;
    UINT m_iZFace;

    // camera-to-cursor ray
    tRay m_ray;

    // output buffer for ray-terrain hit position
    StructuredBuffer* m_pOutput;

public:
    void SetFaceCount(UINT _x, UINT _z)
    {
        m_iXFace = _x;
        m_iZFace = _z;
    }
    void SetCameraRay(const tRay& _ray) { m_ray = _ray; }
    void SetOuputBuffer(StructuredBuffer* _pOutputBuffer) { m_pOutput = _pOutputBuffer; }
    void SetHeightMap(Ptr<Texture> _ptex) { m_pHeightMap = _ptex; }

protected:
    virtual int UpdateData() override;
    virtual void UpdateGroupCount() override;
    virtual void Clear() override;

public:
    RaycastShader();
    virtual ~RaycastShader();
};

} // namespace forest
