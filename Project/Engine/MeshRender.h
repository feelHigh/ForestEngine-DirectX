#pragma once
#include "RenderComponent.h"


namespace forest
{
class MeshRender : public RenderComponent
{
private:
    bool m_bMotionBlur;

public:
    virtual void finaltick() override;
    virtual void UpdateData() override{};
    virtual void render() override;
    virtual void render(Ptr<Material> _mtrl) override;
    virtual void render(UINT _Subset) override;

public:
    bool IsUseMotionBlur() const { return m_bMotionBlur; }
    void SetUseMotionBlur(bool _Use) { m_bMotionBlur = _Use; }

public:
    CLONE(MeshRender);

    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

public:
    MeshRender();
    MeshRender(const MeshRender& origin);
    virtual ~MeshRender();
};

} // namespace forest
