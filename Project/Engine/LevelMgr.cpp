#include "pch.h"
#include "Engine.h"
#include "Level.h"
#include "LevelMgr.h"
#include "TaskMgr.h"
#include "Device.h"
#include "EditorMgr.h"
#include "Editor.h"
#include "Layer.h"
#include "RenderMgr.h"
#include "TaskMgr.h"

#include "LevelSaveLoad.h"
#include "components.h"


namespace forest
{
LevelMgr::LevelMgr()
    : m_curLevel(nullptr)
{
}

LevelMgr::~LevelMgr()
{
    if (nullptr != m_curLevel)
    {
        delete m_curLevel;
        m_curLevel = nullptr;
    }
}

void LevelMgr::init()
{
    m_curLevel = new Level;
    m_curLevel->ChangeState(LEVEL_STATE::STOP);
}

void LevelMgr::tick()
{
    if (nullptr == m_curLevel)
        return;

    // Clear objects registered in the previous frame
    m_curLevel->clear();

    // Tick when in Play/Simulate, or Paused-but-stepping
    LEVEL_STATE State = m_curLevel->GetState();
    if (State == LEVEL_STATE::PLAY || State == LEVEL_STATE::SIMULATE || (State == LEVEL_STATE::PAUSE && m_curLevel->m_stepFrames > 0))
    {
        m_curLevel->tick();
    }

    m_curLevel->finaltick();
}

Level* LevelMgr::CreateDefaultLevel()
{
    Level* NewLevel = new Level;
    NewLevel->SetName(L"Default Level");

    for (int i = 0; i < LAYER_MAX; i++)
    {
        wstring Name = L"Layer ";
        Name += std::to_wstring(i);
        NewLevel->GetLayer(i)->SetName(Name);
    }

    GameObject* pCamObj = new GameObject;
    pCamObj->SetName(L"Main Camera");
    pCamObj->AddComponent(new Transform);
    pCamObj->AddComponent(new MeshRender);
    pCamObj->AddComponent(new Camera);

    pCamObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"PointMesh"));
    pCamObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"CameraIconMtrl"), 0);
    pCamObj->GetMeshRender()->SetFrustumCheck(false);
    pCamObj->GetMeshRender()->SetCastShadow(false);

    pCamObj->GetCamera()->SetProjType(PROJ_TYPE::PERSPECTIVE);
    pCamObj->GetCamera()->SetCameraPriority(0);
    pCamObj->GetCamera()->LayerMaskAll();
    pCamObj->GetCamera()->LayerMask(NewLevel, L"UI", false);
    pCamObj->GetCamera()->SetHDRI(false);

    NewLevel->AddObject(pCamObj, 0);

    // UI-only rendering
    GameObject* pUICamObj = new GameObject;
    pUICamObj->SetName(L"UI Camera");
    pUICamObj->AddComponent(new Transform);
    pUICamObj->AddComponent(new MeshRender);
    pUICamObj->AddComponent(new Camera);

    pUICamObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"PointMesh"));
    pUICamObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"CameraIconMtrl"), 0);
    pUICamObj->GetMeshRender()->SetFrustumCheck(false);
    pUICamObj->GetMeshRender()->SetCastShadow(false);

    pUICamObj->GetCamera()->SetCameraPriority(1);
    pUICamObj->GetCamera()->LayerMask(NewLevel, L"UI", true);

    NewLevel->AddObject(pUICamObj, 0);

    // SkyBox
    GameObject* pSkyBoxObj = new GameObject;
    pSkyBoxObj->SetName(L"SkyBox");
    pSkyBoxObj->AddComponent(new Transform);
    pSkyBoxObj->AddComponent(new SkyBox);

    pSkyBoxObj->GetTransform()->SetLocalPos(Vec3(5000.f, 0.f, 0.f));

    pSkyBoxObj->GetSkyBox()->SetEnvTex(
        AssetMgr::GetInst()->Load<Texture>(L"Texture/skybox/moonless/moonlessEnvHDR.dds", L"Texture/skybox/moonless/moonlessEnvHDR.dds"));

    pSkyBoxObj->GetSkyBox()->SetBrdfTex(
        AssetMgr::GetInst()->Load<Texture>(L"Texture/skybox/moonless/moonlessBrdf.dds", L"Texture/skybox/moonless/moonlessBrdf.dds"));

    pSkyBoxObj->GetSkyBox()->SetDiffuseTex(AssetMgr::GetInst()->Load<Texture>(L"Texture/skybox/moonless/moonlessDiffuseHDR.dds",
                                                                             L"Texture/skybox/moonless/moonlessDiffuseHDR.dds"));

    pSkyBoxObj->GetSkyBox()->SetSpecularTex(AssetMgr::GetInst()->Load<Texture>(L"Texture/skybox/moonless/moonlessSpecularHDR.dds",
                                                                              L"Texture/skybox/moonless/moonlessSpecularHDR.dds"));

    NewLevel->AddObject(pSkyBoxObj, 15);

    return NewLevel;
}

void LevelMgr::ChangeLevel(Level* _NextLevel, LEVEL_STATE _StartState)
{
    if (m_curLevel == _NextLevel)
        return;

    if (nullptr != m_curLevel)
        delete m_curLevel;

    m_curLevel = _NextLevel;

    // Compute transforms so the physics world initializes correctly
    m_curLevel->finaltick();
    RenderMgr::GetInst()->Clear(); // Clear lights registered during finaltick

    if (nullptr != m_curLevel)
        m_curLevel->ChangeState(_StartState);
}

} // namespace forest
