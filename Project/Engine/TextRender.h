#pragma once
#include "RenderComponent.h"


namespace forest
{
class TextRender : public RenderComponent
{
private:
    wstring m_text;
    float m_size;
    Vec4 m_color;
    int m_cameraIdx;

public:
    virtual void finaltick() override;
    virtual void UpdateData() override{};
    virtual void render() override;
    virtual void render(Ptr<Material> _mtrl) override;
    virtual void render(UINT _Subset) override;

public:
    const wstring& GetText() const { return m_text; }
    void SetText(const wstring& _Text) { m_text = _Text; }

    float GetTextSize() const { return m_size; }
    void SetTextSize(float _size) { m_size = _size; }

    Vec4 GetTextColor() const { return m_color; }
    void SetTextColor(Vec4 _color) { m_color = _color; }

    int GetCameraIdx() const { return m_cameraIdx; }
    void SetCameraIdx(int _Idx) { m_cameraIdx = _Idx; }

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(TextRender);

public:
    TextRender();
    virtual ~TextRender();
};

} // namespace forest
