#include "pch.h"
#include "CreateTestLevel.h"

#include <Engine/func.h>
#include <Engine/Level.h>
#include <Engine/Layer.h>
#include <Engine/GameObject.h>
#include <Engine/components.h>
#include <Engine/Script.h>

#include <Engine/LevelMgr.h>
#include <Scripts/ScriptMgr.h>


namespace forest
{
Level* CreateTestLevel::Create()
{
    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();
    pCurLevel->SetName(L"Test Level");

    for (int i = 0; i < LAYER_MAX; i++)
    {
        wstring Name = L"Layer ";
        Name += std::to_wstring(i);
        pCurLevel->GetLayer(i)->SetName(Name);
    }

    GameObject* pCamObj = new GameObject;
    pCamObj->SetName(L"Main Camera");
    pCamObj->AddComponent(new Transform);
    pCamObj->AddComponent(new Camera);

    pCamObj->GetCamera()->SetCameraPriority(0);
    pCamObj->GetCamera()->LayerMaskAll();
    pCamObj->GetCamera()->LayerMask(pCurLevel, L"UI", false);
    pCamObj->GetCamera()->SetHDRI(false);

    pCurLevel->AddObject(pCamObj, 0);

    // Render UI only
    pCamObj = new GameObject;
    pCamObj->SetName(L"UI Camera");
    pCamObj->AddComponent(new Transform);
    pCamObj->AddComponent(new Camera);

    pCamObj->GetCamera()->SetCameraPriority(1);
    pCamObj->GetCamera()->LayerMask(pCurLevel, L"UI", true);

    pCurLevel->AddObject(pCamObj, 0);

    return pCurLevel;
}

} // namespace forest
