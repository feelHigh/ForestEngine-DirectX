#include "pch.h"
#include "CreatePBRLevel.h"

#include <Engine/func.h>
#include <Engine/Level.h>
#include <Engine/Layer.h>
#include <Engine/GameObject.h>
#include <Engine/components.h>
#include <Engine/LevelMgr.h>


namespace forest
{
Level* CreatePBRLevel::Create()
{
    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();
    pCurLevel->SetName(L"PBR Level");

    for (int i = 0; i < LAYER_MAX; i++)
    {
        std::wstring Name = L"Layer ";
        Name += std::to_wstring(i);
        pCurLevel->GetLayer(i)->SetName(Name);
    }

    pCurLevel->GetLayer(0)->SetName(L"Default");
    pCurLevel->GetLayer(1)->SetName(L"Camera");
    pCurLevel->GetLayer(2)->SetName(L"Light");
    pCurLevel->GetLayer(3)->SetName(L"Player");
    pCurLevel->GetLayer(4)->SetName(L"Monster");
    pCurLevel->GetLayer(5)->SetName(L"Bullet");
    pCurLevel->GetLayer(6)->SetName(L"Effect");
    pCurLevel->GetLayer(7)->SetName(L"Tile");
    pCurLevel->GetLayer(8)->SetName(L"Model");
    pCurLevel->GetLayer(12)->SetName(L"BackGround");
    pCurLevel->GetLayer(13)->SetName(L"SkyBox");
    pCurLevel->GetLayer(14)->SetName(L"PostProcess");
    pCurLevel->GetLayer(15)->SetName(L"UI");

    // AddSample(pCurLevel);
    AddModels(pCurLevel);

    // Main Camera
    GameObject* pCamObj = new GameObject;
    pCamObj->SetName(L"Main Camera");
    pCamObj->AddComponent(new Transform);
    pCamObj->AddComponent(new Camera);

    pCamObj->GetCamera()->SetCameraPriority(0);
    pCamObj->GetCamera()->LayerMaskAll();
    pCamObj->GetCamera()->LayerMask(pCurLevel, L"UI", false);
    pCamObj->GetCamera()->SetHDRI(true);

    pCurLevel->AddObject(pCamObj, L"Camera");

    // UI Camera
    pCamObj = new GameObject;
    pCamObj->SetName(L"UI Camera");
    pCamObj->AddComponent(new Transform);
    pCamObj->AddComponent(new Camera);

    pCamObj->GetCamera()->SetCameraPriority(1);
    pCamObj->GetCamera()->LayerMask(pCurLevel, L"UI", true);

    pCurLevel->AddObject(pCamObj, L"Camera");

    // SkyBox
    GameObject* pSkyBox = new GameObject;
    pSkyBox->SetName(L"SkyBox");

    pSkyBox->AddComponent(new Transform);
    pSkyBox->AddComponent(new SkyBox);

    pSkyBox->GetTransform()->SetLocalPos(Vec3(0.f, 0.f, 0.f));
    pSkyBox->GetTransform()->SetLocalScale(Vec3(5000.f, 5000.f, 5000.f));
    pSkyBox->GetTransform()->SetAbsolute(true);

    pSkyBox->GetSkyBox()->SetShape(SKYBOX_SHAPE::BOX);

    pCurLevel->AddObject(pSkyBox, L"SkyBox");

    // BlinnPhong Obj
    GameObject* pPhongObj = new GameObject;
    pPhongObj->SetName(L"BlinnPhong Object");
    pPhongObj->AddComponent(new Transform);
    pPhongObj->AddComponent(new MeshRender);

    pPhongObj->GetTransform()->SetLocalPos(Vec3(-250.f, 0.f, 0.f));
    pPhongObj->GetTransform()->SetLocalScale(Vec3(100.f, 100.f, 100.f));

    pPhongObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"SphereMesh"));
    pPhongObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"BlinnPhongMtrl"), 0);

    pCurLevel->AddObject(pPhongObj, 0);

    GameObject* pFloor = new GameObject;
    pFloor->SetName(L"Floor");
    pFloor->AddComponent(new Transform);
    pFloor->AddComponent(new MeshRender);

    pFloor->GetTransform()->SetLocalPos(Vec3(0.f, -250.f, 0.f));
    pFloor->GetTransform()->SetLocalScale(Vec3(2500.f, 100.f, 2500.f));

    pFloor->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"BoxMesh"));
    pFloor->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"UnrealPBRMtrl"), 0);

    pCurLevel->AddObject(pFloor, 0);

    return pCurLevel;
}

void CreatePBRLevel::AddSample(Level* _CurLevel)
{
    //// ==========================
    //// worn-painted-metal-ue
    //// ==========================
    // vector<tMeshData> meshes;
    // meshes.push_back(AssetMgr::GetInst()->MakeSphere(1, 50, 50));
    // meshes[0].AmbientTextureFilename = "worn-painted-metal_albedo.png";
    // meshes[0].AoTextureFilename = "worn-painted-metal_ao.png";
    // meshes[0].NormalTextureFilename = "worn-painted-metal_normal-dx.png";
    // meshes[0].HeightTextureFilename = "worn-painted-metal_height.png";
    // meshes[0].MetallicTextureFilename = "worn-painted-metal_metallic.png";
    // meshes[0].RoughnessTextureFilename = "worn-painted-metal_roughness.png";
    // meshes[0].RelativeTextureFilePath = "Developers/Textures/PBR/worn-painted-metal-ue/";

    // GameObject* pObj = AssetMgr::GetInst()->LoadModel(L"worn-painted", meshes);
    // pObj->GetTransform()->SetLocalPos(Vec3(0.f, 0.f, 0.f));
    // for (const auto& child : pObj->GetChildObject())
    //{
    //     child->GetTransform()->SetLocalScale(Vec3(100.f, 100.f, 100.f));
    //     child->GetTransform()->SetAbsolute(true);
    // }
    //_CurLevel->AddObject(pObj, 0);

    //// ==========================
    //// brick-wall
    //// ==========================
    // meshes.clear();
    // meshes.push_back(AssetMgr::GetInst()->MakeSphere(1, 50, 50));
    // meshes[0].AmbientTextureFilename = "brick-wall_albedo.png";
    // meshes[0].AoTextureFilename = "brick-wall_ao.png";
    // meshes[0].NormalTextureFilename = "brick-wall_normal-dx.png";
    // meshes[0].HeightTextureFilename = "brick-wall_height.png";
    // meshes[0].MetallicTextureFilename = "brick-wall_metallic.png";
    // meshes[0].RoughnessTextureFilename = "brick-wall_roughness.png";
    // meshes[0].RelativeTextureFilePath = "Developers/Textures/PBR/brick-wall-ue/";

    // pObj = AssetMgr::GetInst()->LoadModel(L"brick-wall", meshes);
    // pObj->GetTransform()->SetLocalPos(Vec3(250.f, 0.f, 0.f));
    // for (const auto& child : pObj->GetChildObject())
    //{
    //     child->GetTransform()->SetLocalScale(Vec3(100.f, 100.f, 100.f));
    //     child->GetTransform()->SetAbsolute(true);
    // }
    //_CurLevel->AddObject(pObj, 0);

    //// ==========================
    //// columned-lava-rock-ue
    //// ==========================
    // meshes.clear();
    // meshes.push_back(AssetMgr::GetInst()->MakeSphere(1, 50, 50));
    // meshes[0].AmbientTextureFilename = "columned-lava-rock_albedo.png";
    // meshes[0].AoTextureFilename = "columned-lava-rock_ao.png";
    // meshes[0].NormalTextureFilename = "columned-lava-rock_normal-dx.png";
    // meshes[0].HeightTextureFilename = "columned-lava-rock_height.png";
    // meshes[0].MetallicTextureFilename = "columned-lava-rock_metallic.png";
    // meshes[0].RoughnessTextureFilename = "columned-lava-rock_roughness.png";
    // meshes[0].EmissiveTextureFilename = "columned-lava-rock_emissive.png";
    // meshes[0].RelativeTextureFilePath = "Developers/Textures/PBR/columned-lava-rock-ue/";

    // pObj = AssetMgr::GetInst()->LoadModel(L"columned-lava-rock", meshes);
    // pObj->GetTransform()->SetLocalPos(Vec3(500.f, 0.f, 0.f));
    // for (const auto& child : pObj->GetChildObject())
    //{
    //     child->GetTransform()->SetLocalScale(Vec3(100.f, 100.f, 100.f));
    //     child->GetTransform()->SetAbsolute(true);
    // }
    //_CurLevel->AddObject(pObj, 0);

    //// ==========================
    //// wrinkled-paper-ue
    //// ==========================
    // meshes.clear();
    // meshes.push_back(AssetMgr::GetInst()->MakeSphere(1, 50, 50));
    // meshes[0].AmbientTextureFilename = "wrinkled-paper-albedo.png";
    // meshes[0].AoTextureFilename = "wrinkled-paper-ao.png";
    // meshes[0].NormalTextureFilename = "wrinkled-paper-normal-dx.png";
    // meshes[0].HeightTextureFilename = "wrinkled-paper-height.png";
    // meshes[0].MetallicTextureFilename = "wrinkled-paper-metalness.png";
    // meshes[0].RoughnessTextureFilename = "wrinkled-paper-roughness.png";
    // meshes[0].RelativeTextureFilePath = "Developers/Textures/PBR/wrinkled-paper-ue/";

    // pObj = AssetMgr::GetInst()->LoadModel(L"wrinkled-paper", meshes);
    // pObj->GetTransform()->SetLocalPos(Vec3(750.f, 0.f, 0.f));
    // for (const auto& child : pObj->GetChildObject())
    //{
    //     child->GetTransform()->SetLocalScale(Vec3(100.f, 100.f, 100.f));
    //     child->GetTransform()->SetAbsolute(true);
    // }
    //_CurLevel->AddObject(pObj, 0);
}

void CreatePBRLevel::AddModels(Level* _CurLevel)
{
    //// Zelda Model
    // GameObject* pZelda = AssetMgr::GetInst()->LoadModel(L"Zelda", "Developers/Models/zeldaPosed001/", "zeldaPosed001.fbx");
    // if (nullptr != pZelda)
    //{
    //     pZelda->GetTransform()->SetLocalPos(Vec3(-500.f, 0.f, -250.f));
    //     pZelda->GetTransform()->SetLocalScale(Vec3(100.f, 100.f, 100.f));

    //    _CurLevel->AddObject(pZelda, L"Model");
    //}

    //// Damaged Helmet
    // GameObject* pDamagedHelmet = AssetMgr::GetInst()->LoadModel(L"Damaged Helmet", "Developers/Models/damaged-helmet/", "DamagedHelmet.gltf");
    // if (nullptr != pDamagedHelmet)
    //{
    //     pDamagedHelmet->GetTransform()->SetLocalPos(Vec3(-250.f, 0.f, -250.f));
    //     pDamagedHelmet->GetTransform()->SetLocalScale(Vec3(100.f, 100.f, 100.f));

    //    _CurLevel->AddObject(pDamagedHelmet, L"Model");
    //}

    //// torii gate
    // GameObject* ptoriigate = AssetMgr::GetInst()->LoadModel(L"torii gate", "Developers/Models/torii_gate/", "scene.gltf", true);
    // if (nullptr != ptoriigate)
    //{
    //     ptoriigate->GetTransform()->SetLocalPos(Vec3(0.f, 0.f, -250.f));
    //     ptoriigate->GetTransform()->SetLocalScale(Vec3(100.f, 100.f, 100.f));

    //    _CurLevel->AddObject(ptoriigate, L"Model");
    //}

    //// dragon warrior
    // GameObject* pDragonWarrior = AssetMgr::GetInst()->LoadModel(L"Dragon Warrior", "Developers/Models/dragon_warrior/", "scene.gltf", true);
    // if (nullptr != pDragonWarrior)
    //{
    //     pDragonWarrior->GetTransform()->SetLocalPos(Vec3(250.f, 0.f, -250.f));
    //     pDragonWarrior->GetTransform()->SetLocalScale(Vec3(100.f, 100.f, 100.f));

    //    _CurLevel->AddObject(pDragonWarrior, L"Model");
    //}

    //// ==========================
    //// PBR .fbx format
    //// ==========================
    // tMeshData meshData = {};
    // meshData.AmbientTextureFilename = "angel_armor_albedo.jpg";
    // meshData.NormalTextureFilename = "angel_armor_normal.jpg";
    // meshData.MetallicTextureFilename = "angel_armor_metalness.jpg";
    // meshData.RoughnessTextureFilename = "angel_armor_roughness.jpg";
    // meshData.EmissiveTextureFilename = "angel_armor_e.jpg";
    // meshData.RelativeTextureFilePath = "Developers/Models/armored-female-future-soldier/";

    // GameObject* pArmoredFemale =
    //     AssetMgr::GetInst()->LoadModel(L"angel_armor", "Developers/Models/armored-female-future-soldier/", "angel_armor.fbx", false, meshData);
    // if (nullptr != pArmoredFemale)
    //{
    //     pArmoredFemale->GetTransform()->SetLocalPos(Vec3(500.f, 0.f, -250.f));
    //     pArmoredFemale->GetTransform()->SetLocalScale(Vec3(100.f, 100.f, 100.f));
    //     _CurLevel->AddObject(pArmoredFemale, L"Model");
    // }
}

} // namespace forest
