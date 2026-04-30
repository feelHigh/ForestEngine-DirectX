#pragma once
#include "ComputeShader.h"


namespace forest
{
class SetColorShader : public ComputeShader
{
private:
    Ptr<Texture> m_targetTex;
    Vec4 m_color;

public:
    void SetTargetTexture(Ptr<Texture> _tex) { m_targetTex = _tex; }
    void SetColor(Vec3 _Color) { m_color = _Color; }

public:
    virtual int UpdateData() override;
    virtual void UpdateGroupCount() override;
    virtual void Clear() override;

public:
    SetColorShader();
    virtual ~SetColorShader();
};

} // namespace forest
