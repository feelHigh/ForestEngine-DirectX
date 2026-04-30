#pragma once


namespace forest
{
class Level;

class LevelMgr : public Singleton<LevelMgr>
{
    SINGLE(LevelMgr);

private:
    Level* m_curLevel;

public:
    void init();
    void tick();

    void ThreadRelease();

public:
    Level* GetCurrentLevel() const { return m_curLevel; }
    Level* CreateDefaultLevel();

public:
    void ChangeLevel(Level* _NextLevel, LEVEL_STATE _StartState);
};

} // namespace forest
