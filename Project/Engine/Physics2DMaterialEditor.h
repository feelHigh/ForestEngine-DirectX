#pragma once
#include "Editor.h"


namespace forest
{
class Physics2DMaterialEditor : public Editor
{
private:
    Ptr<Physics2DMaterial> m_mtrl;

public:
    virtual void init() override{};
    virtual void tick() override{};
    virtual void finaltick() override{};
    virtual void render(bool* open) override;

private:
    void render();

private:
    void DrawDetails();

public:
    void SetMaterial(Ptr<Physics2DMaterial> _Mtrl) { m_mtrl = _Mtrl; }

public:
    Physics2DMaterialEditor();
    virtual ~Physics2DMaterialEditor();
};

} // namespace forest
