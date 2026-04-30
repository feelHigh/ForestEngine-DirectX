#pragma once
#include <Engine/Script.h>


namespace forest
{
class ModelEditorCameraMoveScript : public Script
{
private:
    float m_camSpeed;

public:
    virtual void tick();

private:
    void MovePerspective();

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(ModelEditorCameraMoveScript);

public:
    ModelEditorCameraMoveScript();
    ModelEditorCameraMoveScript(const ModelEditorCameraMoveScript& origin);
    virtual ~ModelEditorCameraMoveScript();
};
} // namespace forest
