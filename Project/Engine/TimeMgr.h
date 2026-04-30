#pragma once


namespace forest
{
class TimeMgr : public Singleton<TimeMgr>
{
    SINGLE(TimeMgr);

private:
    LARGE_INTEGER m_frequency;
    LARGE_INTEGER m_prevCount;
    LARGE_INTEGER m_curCount;

    float m_deltaTime;
    float m_engineDeltaTime;

    UINT m_iCall;
    UINT m_iFPS;
    float m_fAccTime;

    bool m_bLock;

    float m_timeScale;
    float m_timeScaleDuration;
    bool m_timeScaling;

public:
    float GetDeltaTime() const { return m_deltaTime; }
    float GetEngineDeltaTime() const { return m_engineDeltaTime; }
    UINT GetFPS() const { return m_iFPS; }
    void LockDeltaTime(bool _Lock) { m_bLock = _Lock; }

    float GetTimeScale() const { return m_timeScale; }
    void SetTimeScale(float _TimeScale) { m_timeScale = _TimeScale; }
    void SetTimeScale(float _Duration, float _TimeScale);

public:
    void init();
    void tick();
};

} // namespace forest
