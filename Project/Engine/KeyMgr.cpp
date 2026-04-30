#include "pch.h"
#include "KeyMgr.h"
#include "Engine.h"
#include "Device.h"
#include "TaskMgr.h"
#include "EditorMgr.h"


namespace forest
{
int g_KeySync[KEY::KEY_END] = {
    '0',        '1',        '2',        '3',         '4',        '5',        '6',        '7',        '8',        '9',

    VK_NUMPAD0, VK_NUMPAD1, VK_NUMPAD2, VK_NUMPAD3,  VK_NUMPAD4, VK_NUMPAD5, VK_NUMPAD6, VK_NUMPAD7, VK_NUMPAD8, VK_NUMPAD9,

    VK_F1,      VK_F2,      VK_F3,      VK_F4,       VK_F5,      VK_F6,      VK_F7,      VK_F8,      VK_F9,      VK_F10,     VK_F11, VK_F12,

    'Q',        'W',        'E',        'R',         'T',        'Y',        'U',        'I',        'O',        'P',

    'A',        'S',        'D',        'F',         'G',        'H',        'J',        'K',        'L',

    'Z',        'X',        'C',        'V',         'B',        'N',        'M',

    VK_TAB,     VK_LSHIFT,  VK_LMENU,   VK_LCONTROL, VK_SPACE,

    VK_ESCAPE,  VK_RETURN,  VK_BACK,

    VK_LEFT,    VK_RIGHT,   VK_UP,      VK_DOWN,

    VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_SNAPSHOT, VK_DELETE,
};

KeyMgr::KeyMgr()
    : m_vMousePos{}
    , m_vMousePrevPos{}
    , m_vMouseDrag{}
    , m_mouseWheel(0)
{
}

KeyMgr::~KeyMgr()
{
}

void KeyMgr::init()
{
    // pre-allocate capacity
    m_vecKeyData.reserve(KEY::KEY_END);

    for (UINT i = 0; i < KEY_END; ++i)
    {
        m_vecKeyData.push_back(FKeyData{(KEY)i, NONE, false});
    }
}

void KeyMgr::tick()
{
    if (nullptr == GetFocus())
    {
        for (size_t i = 0; i < m_vecKeyData.size(); ++i)
        {
            if (TAP == m_vecKeyData[i].eState)
            {
                m_vecKeyData[i].eState = PRESSED;
            }
            else if (PRESSED == m_vecKeyData[i].eState)
            {
                m_vecKeyData[i].eState = RELEASED;
            }
            else if (RELEASED == m_vecKeyData[i].eState)
            {
                m_vecKeyData[i].eState = NONE;
            }
        }
    }
    else
    {
        for (size_t i = 0; i < m_vecKeyData.size(); ++i)
        {
            if (GetAsyncKeyState(g_KeySync[m_vecKeyData[i].eKey]) & 0x8001)
            {
                // key is down this frame
                if (m_vecKeyData[i].bPressed)
                {
                    // was already down: still pressed
                    m_vecKeyData[i].eState = PRESSED;
                }
                else
                {
                    // was up last frame: just tapped
                    m_vecKeyData[i].eState = TAP;
                }

                m_vecKeyData[i].bPressed = true;
            }
            else
            {
                // key is up this frame
                if (m_vecKeyData[i].bPressed)
                {
                    // was down last frame: just released
                    m_vecKeyData[i].eState = RELEASED;
                }
                else
                {
                    m_vecKeyData[i].eState = NONE;
                }

                m_vecKeyData[i].bPressed = false;
            }
        }

        // update mouse position
        m_vMousePrevPos = m_vMousePos;

        POINT pt = {};
        GetCursorPos(&pt);
        ScreenToClient(Engine::GetInst()->GetMainWind(), &pt);
        m_vMousePos = Vec2((float)pt.x, (float)pt.y);

        m_vMouseDrag = m_vMousePos - m_vMousePrevPos;

        // in editor mode, take wheel state from ImGui
        if (EditorMgr::GetInst()->IsEnabled())
        {
            float wheel = ImGui::GetIO().MouseWheel;
            if (wheel > 0)
                m_mouseWheel = 120;
            else if (wheel < 0)
                m_mouseWheel = -120;
        }
    }
}

void KeyMgr::clear()
{
    SetMouseWheel(0);
}

} // namespace forest
