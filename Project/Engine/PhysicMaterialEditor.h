#pragma once
#include "Editor.h"


namespace forest
{
class PhysicMaterialEditor : public Editor
{
private:
    Ptr<PhysicMaterial> m_mtrl;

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
    void SetMaterial(Ptr<PhysicMaterial> _Mtrl) { m_mtrl = _Mtrl; }

public:
    PhysicMaterialEditor();
    virtual ~PhysicMaterialEditor();
};

} // namespace forest
