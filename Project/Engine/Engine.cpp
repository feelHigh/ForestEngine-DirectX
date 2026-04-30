#include "pch.h"
#include "Engine.h"
#include "Device.h"

#include "PathMgr.h"
#include "TimeMgr.h"
#include "KeyMgr.h"
#include "AssetMgr.h"
#include "LevelMgr.h"
#include "EditorMgr.h"
#include "TaskMgr.h"
#include "GrabageCollector.h"
#include "RenderMgr.h"
#include "Physics2DMgr.h"
#include "FontMgr.h"
#include "PhysicsMgr.h"
#include "InstancingBuffer.h"
#include "SoundMgr.h"

#include "Sound.h"


namespace forest
{
Engine::Engine()
    : m_hMainWnd(nullptr)
    , m_vResolution()
{
}

Engine::~Engine()
{
}

int Engine::init(HWND _hWnd, Vec2 _vResolution)
{
    m_hMainWnd = _hWnd;
    m_vResolution = _vResolution;

    RECT rt = {0, 0, (int)m_vResolution.x, (int)m_vResolution.y};
    SetMenu(m_hMainWnd, nullptr);
    AdjustWindowRect(&rt, WS_OVERLAPPEDWINDOW, false); // hide menu bar
    SetWindowPos(m_hMainWnd, nullptr, 10, 10, rt.right - rt.left, rt.bottom - rt.top, 0);

    if (FAILED(Device::GetInst()->init(m_hMainWnd, m_vResolution)))
    {
        MessageBox(nullptr, L"Device init failed", L"Init Failed", MB_OK);
        return E_FAIL;
    }

    // Manager init
    LevelMgr::GetInst()->init();
    PathMgr::init();
    TimeMgr::GetInst()->init();
    KeyMgr::GetInst()->init();
    AssetMgr::GetInst()->init();
    RenderMgr::GetInst()->init();
    EditorMgr::GetInst()->init();
    FontMgr::GetInst()->init();
    InstancingBuffer::GetInst()->init();

    return S_OK;
}

void Engine::progress()
{
    // ===========================
    // tick
    // ===========================
    {
        // Manager Update
        TimeMgr::GetInst()->tick();
        KeyMgr::GetInst()->tick();

        // Level Update
        EditorMgr::GetInst()->tick();
        LevelMgr::GetInst()->tick();

        // Physics Update
        Physics2DMgr::GetInst()->tick();
        PhysicsMgr::GetInst()->tick();

        // FMOD Update
        SoundMgr::GetInst()->tick();
        Sound::g_pFMOD->update();
    }

    // ===========================
    // Rendering
    // ===========================
    {
        // Level Render
        RenderMgr::GetInst()->render();
        EditorMgr::GetInst()->render(); // call after level render

        // Present
        Device::GetInst()->Present();
    }

    // ===========================
    // Clear
    // ===========================
    {
        // Grabage Collector
        GrabageCollector::GetInst()->tick();

        // Task Execute
        TaskMgr::GetInst()->tick();

        KeyMgr::GetInst()->clear();
    }
}

} // namespace forest
