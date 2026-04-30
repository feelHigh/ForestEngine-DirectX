#pragma once
#include <Engine/Script.h>


namespace forest
{
class CameraMoveScript : public Script
{
private:
    float m_camSpeed;
    bool m_bFocus;

public:
    virtual void tick();

private:
    void MoveOrthographic();
    void MovePerspective();

private:
    void MoveFocusOrthographic();
    void MoveFocusPerspective();

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(CameraMoveScript);

public:
    CameraMoveScript();
    CameraMoveScript(const CameraMoveScript& origin);
    virtual ~CameraMoveScript();
};

} // namespace forest
