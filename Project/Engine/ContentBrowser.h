#pragma once
#include "Entity.h"
#include "Texture.h"


namespace forest
{
class ContentBrowser : public Entity
{
private:
    std::filesystem::path m_currentDirectory;

    Ptr<Texture> m_directoryIcon;
    Ptr<Texture> m_fileIcon;

public:
    void init();
    void render();

    CLONE_DISABLE(ContentBrowser);

private:
    ContentBrowser();
    virtual ~ContentBrowser();

    friend class LevelEditor; // restrict construction to LevelEditor
};

} // namespace forest
