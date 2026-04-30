#include "pch.h"
#include "ModelEditorCameraMoveScript.h"

#include <Engine/EditorMgr.h>
#include <Engine/LevelEditor.h>
#include <Engine/Device.h>
#include <Engine/LevelMgr.h>


namespace forest
{
ModelEditorCameraMoveScript::ModelEditorCameraMoveScript()
    : Script(MODELEDITORCAMERAMOVESCRIPT)
    , m_camSpeed(10.f)
{
    AddScriptParam(SCRIPT_PARAM::FLOAT, &m_camSpeed, "Camera Speed");
}

ModelEditorCameraMoveScript::ModelEditorCameraMoveScript(const ModelEditorCameraMoveScript& origin)
    : Script(origin)
    , m_camSpeed(origin.m_camSpeed)
{
    AddScriptParam(SCRIPT_PARAM::FLOAT, &m_camSpeed, "Camera Speed");
}

ModelEditorCameraMoveScript::~ModelEditorCameraMoveScript()
{
}

void ModelEditorCameraMoveScript::tick()
{
    if (nullptr == GetCamera())
        return;

    // Reset position
    if (KEY_TAP(KEY::F))
    {
        GetTransform()->SetLocalPos(Vec3(0.f, 250.f, -250.f));
        GetTransform()->SetLocalRotation(Vec3(DirectX::XMConvertToRadians(15.f), 0.f, 0.f));
    }

    // Move
    if (EditorMgr::GetInst()->GetModelEditor()->IsViewportHovered())
    {
        MovePerspective();
    }

    // Clamp camera speed
    if (m_camSpeed < 0.f)
        m_camSpeed = 0.f;
}

void ModelEditorCameraMoveScript::MovePerspective()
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

UINT ModelEditorCameraMoveScript::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fwrite(&m_camSpeed, sizeof(float), 1, _File);

    MemoryByte += sizeof(float);

    return MemoryByte;
}

UINT ModelEditorCameraMoveScript::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fread(&m_camSpeed, sizeof(float), 1, _File);

    MemoryByte += sizeof(float);

    return MemoryByte;
}
} // namespace forest
