#pragma once
#include "Entity.h"


namespace forest
{
class Editor : public Entity
{
private:
    EDITOR_TYPE m_editorType;

public:
    virtual void init() = 0;
    virtual void tick() = 0;
    virtual void finaltick() = 0;
    virtual void render(bool* open) = 0;

public:
    EDITOR_TYPE GetEditorType() const { return m_editorType; }

    CLONE_DISABLE(Editor);

public:
    Editor(EDITOR_TYPE type);
    virtual ~Editor();
};

} // namespace forest
