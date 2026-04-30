#include "pch.h"
#include "CameraMoveScript.h"

#include <Engine/EditorMgr.h>
#include <Engine/LevelEditor.h>
#include <Engine/Device.h>
#include <Engine/LevelMgr.h>


namespace forest
{
CameraMoveScript::CameraMoveScript()
    : Script(CAMERAMOVESCRIPT)
    , m_camSpeed(150.f)
    , m_bFocus(false)
{
    AddScriptParam(SCRIPT_PARAM::FLOAT, &m_camSpeed, "Camera Speed");
}

CameraMoveScript::CameraMoveScript(const CameraMoveScript& origin)
    : Script(origin)
    , m_camSpeed(origin.m_camSpeed)
    , m_bFocus(false)
{
    AddScriptParam(SCRIPT_PARAM::FLOAT, &m_camSpeed, "Camera Speed");
}

CameraMoveScript::~CameraMoveScript()
{
}

void CameraMoveScript::tick()
{
    if (nullptr == GetCamera())
        return;

    // Editor mode
    if (EditorMgr::GetInst()->IsEnabled())
    {
        // Projection Change
        if (KEY_TAP(KEY::P))
        {
            if (EditorMgr::GetInst()->GetLevelEditor()->IsViewportFocused())
            {
                if (GetCamera()->GetProjType() == PROJ_TYPE::ORTHOGRAPHIC)
                    GetCamera()->SetProjType(PROJ_TYPE::PERSPECTIVE);
                else
                    GetCamera()->SetProjType(PROJ_TYPE::ORTHOGRAPHIC);

                // Reset rotation
                GetTransform()->SetLocalRotation(Vec3(0.f, 0.f, 0.f));
            }
        }

        // Selected Obejct Focus
        if (KEY_TAP(KEY::F))
            m_bFocus = true;

        if (m_bFocus)
        {
            if (GetCamera()->GetProjType() == PROJ_TYPE::ORTHOGRAPHIC)
                MoveFocusOrthographic();
            else
                MoveFocusPerspective();
        }

        // In the level editor, only apply camera movement inside the viewport
        if (!EditorMgr::GetInst()->GetLevelEditor()->IsViewportHovered())
            return;

        // Move
        if (GetCamera()->GetProjType() == PROJ_TYPE::ORTHOGRAPHIC)
            MoveOrthographic();
        else
            MovePerspective();
    }
    else
    {
        // Play mode

        // Projection Change
        if (KEY_TAP(KEY::P))
        {
            if (GetCamera()->GetProjType() == PROJ_TYPE::ORTHOGRAPHIC)
                GetCamera()->SetProjType(PROJ_TYPE::PERSPECTIVE);
            else
                GetCamera()->SetProjType(PROJ_TYPE::ORTHOGRAPHIC);

            // Reset rotation
            GetTransform()->SetLocalRotation(Vec3(0.f, 0.f, 0.f));
        }

        // Move
        if (GetCamera()->GetProjType() == PROJ_TYPE::ORTHOGRAPHIC)
            MoveOrthographic();
        else
            MovePerspective();
    }

    // Clamp camera speed
    if (m_camSpeed < 0.f)
        m_camSpeed = 0.f;
}

void CameraMoveScript::MoveOrthographic()
{
    // Drag
    if (KEY_PRESSED(KEY::RBTN))
    {
        Vec2 vDrag = KeyMgr::GetInst()->GetMouseDrag();
        float scale = GetCamera()->GetScale();

        Vec2 ViewportSize = EditorMgr::GetInst()->GetViewportSize();
        Vec2 RenderResolution = Device::GetInst()->GetRenderResolution();

        float xRatio = 0.f;
        float yRatio = 0.f;

        if (ViewportSize.x == 0 || ViewportSize.y == 0 || !EditorMgr::GetInst()->IsEnabled())
        {
            xRatio = 1.f;
            yRatio = 1.f;
        }
        else
        {
            xRatio = RenderResolution.x / ViewportSize.x;
            yRatio = RenderResolution.y / ViewportSize.y;
        }

        // Translate by the dragged pixel delta,
        // scaled by the viewport ratio.
        Vec3 vPos = GetTransform()->GetLocalPos();
        vPos.x -= vDrag.x * scale * xRatio;
        vPos.y += vDrag.y * scale * yRatio;
        GetTransform()->SetLocalPos(vPos);
    }

    // Zoom
    short wheel = KeyMgr::GetInst()->GetMouseWheel();
    if (wheel < 0)
        GetCamera()->SetScale(GetCamera()->GetScale() * 1.1f);
    else if (wheel > 0)
        GetCamera()->SetScale(GetCamera()->GetScale() * 0.9f);
}

void CameraMoveScript::MovePerspective()
{
    if (KEY_PRESSED(KEY::RBTN))
    {
        // Move
        Vec3 vPos = GetTransform()->GetLocalPos();

        Vec3 vFront = GetTransform()->GetWorldDir(DIR_TYPE::FRONT);
        Vec3 vRight = GetTransform()->GetWorldDir(DIR_TYPE::RIGHT);
        Vec3 vUp = GetTransform()->GetWorldDir(DIR_TYPE::UP);

        if (KEY_PRESSED(KEY::W))
            vPos += DT_ENGINE * m_camSpeed * vFront;

        if (KEY_PRESSED(KEY::S))
            vPos += DT_ENGINE * m_camSpeed * -vFront;

        if (KEY_PRESSED(KEY::A))
            vPos += DT_ENGINE * m_camSpeed * -vRight;

        if (KEY_PRESSED(KEY::D))
            vPos += DT_ENGINE * m_camSpeed * vRight;

        if (KEY_PRESSED(KEY::E))
            vPos += DT_ENGINE * m_camSpeed * vUp;

        if (KEY_PRESSED(KEY::Q))
            vPos += DT_ENGINE * m_camSpeed * -vUp;

        GetTransform()->SetLocalPos(vPos);

        // Drag
        Vec2 vDrag = KeyMgr::GetInst()->GetMouseDrag();
        Vec3 vRot = GetTransform()->GetLocalRotation();
        vRot.y += vDrag.x * XM_PI / 360.f;
        vRot.x += vDrag.y * XM_PI / 360.f;
        GetTransform()->SetLocalRotation(vRot);

        // Camera speed
        short wheel = KeyMgr::GetInst()->GetMouseWheel();
        if (wheel > 0)
            m_camSpeed *= 1.1f;
        else if (wheel < 0)
            m_camSpeed *= 0.9f;
    }

    // Zoom
    float Zoffset = 1.5f;
    if (KEY_PRESSED(KEY::B))
        GetCamera()->SetFOV(GetCamera()->GetFOV() + DT_ENGINE * Zoffset);

    if (KEY_PRESSED(KEY::M))
        GetCamera()->SetFOV(GetCamera()->GetFOV() - DT_ENGINE * Zoffset);
}

void CameraMoveScript::MoveFocusOrthographic()
{
    GameObject* pSelectedObj = EditorMgr::GetInst()->GetSelectedObject();

    if (nullptr == pSelectedObj)
    {
        m_bFocus = false;
        return;
    }

    Vec3 CamPos = GetTransform()->GetWorldPos();
    Vec3 ObjPos = pSelectedObj->GetTransform()->GetWorldPos();

    Vec2 dir = Vec2(ObjPos.x, ObjPos.y) - Vec2(CamPos.x, CamPos.y);

    // Stop when the camera itself is selected or when close to the target
    if (GetOwner() == pSelectedObj || (dir.Length() < 5.f))
    {
        m_bFocus = false;
    }

    if (m_bFocus)
    {
        Vec3 dir3 = Vec3(dir.x, dir.y, 0.f);
        float CamMoveSpeed = dir.Length() * 25.f;
        float scale = GetCamera()->GetScale();
        GetTransform()->SetLocalPos(GetTransform()->GetLocalPos() + DT_ENGINE * dir3.Normalize() * CamMoveSpeed * scale);
    }
}

void CameraMoveScript::MoveFocusPerspective()
{
    GameObject* pSelectedObj = EditorMgr::GetInst()->GetSelectedObject();

    if (nullptr == pSelectedObj)
    {
        m_bFocus = false;
        return;
    }

    float scale = 1.f;

    float focusDist = 5.f;
    Vec3 CamDir = GetTransform()->GetWorldDir(DIR_TYPE::FRONT);
    Vec3 CamDistPos = GetTransform()->GetWorldPos() + CamDir * focusDist * scale;

    Vec3 ObjPos = pSelectedObj->GetTransform()->GetWorldPos();
    Vec3 dir = ObjPos - CamDistPos;

    // Stop when the camera itself is selected or when close to the target
    if (GetOwner() == pSelectedObj || (dir.Length() < 1.f * scale))
    {
        m_bFocus = false;
    }

    if (m_bFocus)
    {
        float CamMoveSpeed = dir.Length() * 25.f;
        GetTransform()->SetLocalPos(GetTransform()->GetLocalPos() + DT_ENGINE * dir.Normalize() * CamMoveSpeed);
    }
}

UINT CameraMoveScript::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fwrite(&m_camSpeed, sizeof(float), 1, _File);

    MemoryByte += sizeof(float);

    return MemoryByte;
}

UINT CameraMoveScript::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fread(&m_camSpeed, sizeof(float), 1, _File);

    MemoryByte += sizeof(float);

    return MemoryByte;
}

} // namespace forest
