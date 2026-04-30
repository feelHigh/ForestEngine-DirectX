#include "pch.h"
#include "TimeMgr.h"

#include "Engine.h"


namespace forest
{
TimeMgr::TimeMgr()
    : m_frequency{}
    , m_prevCount{}
    , m_curCount{}
    , m_deltaTime(0.f)
    , m_engineDeltaTime(0.f)
    , m_iCall(0)
    , m_iFPS(0)
    , m_fAccTime(0.f)
    , m_bLock(true)
    , m_timeScale(1.f)
    , m_timeScaleDuration(0.f)
    , m_timeScaling(false)
{
}

TimeMgr::~TimeMgr()
{
}

void TimeMgr::init()
{
    QueryPerformanceFrequency(&m_frequency);

    QueryPerformanceCounter(&m_prevCount);
}

void TimeMgr::tick()
{
    QueryPerformanceCounter(&m_curCount);

    m_engineDeltaTime = m_deltaTime = float(m_curCount.QuadPart - m_prevCount.QuadPart) / float(m_frequency.QuadPart);

    if (m_bLock)
        m_deltaTime = 0.f;

    m_prevCount = m_curCount;

    // accumulate time; the branch below runs once per second
    m_fAccTime += m_engineDeltaTime;
    if (1.f <= m_fAccTime)
    {
        // wchar_t szText[50] = {};
        // swprintf_s(szText, 50, L"DeltaTime : %f, FPS : %d", m_deltaTime, m_iCall);
        // SetWindowText(Engine::GetInst()->GetMainWind(), szText);
        m_iFPS = m_iCall;
        m_iCall = 0;
        m_fAccTime = 0.f;
    }

    ++m_iCall;

    // apply TimeScale
    if (m_timeScaling)
    {
        m_timeScaleDuration -= m_engineDeltaTime;

        // duration expired: restore default TimeScale
        if (m_timeScaleDuration < 0.f)
        {
            m_timeScaling = false;
            m_timeScale = 1.f;
        }
    }

    m_deltaTime *= m_timeScale;

    g_Global.g_DT = m_deltaTime;
    g_Global.g_Time += m_deltaTime;
    g_Global.g_EngineDT = m_engineDeltaTime;
    g_Global.g_EngineTime += m_engineDeltaTime;
}

void TimeMgr::SetTimeScale(float _Duration, float _TimeScale)
{
    m_timeScaleDuration = _Duration;
    m_timeScale = _TimeScale;
    m_timeScaling = true;
}

} // namespace forest
