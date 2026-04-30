#include "pch.h"
#include "LevelSaveLoad.h"

#include "Physics2DMgr.h"
#include "PhysicsMgr.h"
#include <Scripts/ScriptMgr.h>

#include "Level.h"
#include "Layer.h"
#include "GameObject.h"
#include "components.h"
#include "Script.h"


namespace forest
{
wstring LevelSaveLoad::Level_extension = L".tLevel";
const UINT LevelSaveLoad::MemoryBlockSize = 8192;

void LevelSaveLoad::SaveLevel(Level* _Level, const wstring& _LevelFileName)
{
    if (nullptr == _Level)
    {
        assert(nullptr);
        return;
    }

    if (_Level->GetState() != LEVEL_STATE::STOP)
        return;

    // Force the configured level extension on save
    wstring strLevelPath = PathMgr::GetContentPath();
    strLevelPath += L"Levels/";
    strLevelPath += _LevelFileName;

    std::filesystem::path filePath = strLevelPath;

    // No extension provided
    if ("" == filePath.extension())
    {
        strLevelPath += Level_extension;
    }
    // Wrong extension provided
    else if (Level_extension != filePath.extension())
    {
        strLevelPath = filePath.replace_extension(Level_extension);
    }

    FILE* pFile = nullptr;
    _wfopen_s(&pFile, strLevelPath.c_str(), L"wb");

    if (nullptr == pFile)
        return;

    // Level name
    _Level->SetName(_LevelFileName);
    SaveWStringToFile(_Level->GetName(), pFile);

    // Level layers
    for (UINT i = 0; i < LAYER_MAX; ++i)
    {
        SaveLayer(_Level->GetLayer(i), pFile);
    }

    // Physics2DMgr
    {
        for (UINT i = 0; i < LAYER_MAX; ++i)
        {
            WORD ColLayer = Physics2DMgr::GetInst()->GetCollisionLayer(i);
            fwrite(&ColLayer, sizeof(WORD), 1, pFile);
        }

        Vec2 Gravity = Physics2DMgr::GetInst()->GetGravity();
        fwrite(&Gravity, sizeof(Vec2), 1, pFile);

        float PPM = Physics2DMgr::GetInst()->GetPPM();
        fwrite(&PPM, sizeof(float), 1, pFile);
    }

    // PhysicsMgr
    {
        for (UINT i = 0; i < LAYER_MAX; ++i)
        {
            WORD ColLayer = PhysicsMgr::GetInst()->GetCollisionLayer(i);
            fwrite(&ColLayer, sizeof(WORD), 1, pFile);
        }

        Vec3 Gravity = PhysicsMgr::GetInst()->GetGravity();
        fwrite(&Gravity, sizeof(Vec3), 1, pFile);

        float PPM = PhysicsMgr::GetInst()->GetPPM();
        fwrite(&PPM, sizeof(float), 1, pFile);
    }

    fclose(pFile);
}

void LevelSaveLoad::SaveLayer(Layer* _Layer, FILE* _File)
{
    // Layer name
    SaveWStringToFile(_Layer->GetName(), _File);

    // Top-level GameObjects in this layer
    const vector<GameObject*>& vecObject = _Layer->GetParentObjects();

    size_t ObjCount = vecObject.size();
    fwrite(&ObjCount, sizeof(size_t), 1, _File);

    for (size_t i = 0; i < vecObject.size(); ++i)
    {
        SaveGameObject(vecObject[i], _File);
    }
}

void LevelSaveLoad::SaveGameObject(GameObject* _Obj, FILE* _File)
{
    // GameObject name
    SaveWStringToFile(_Obj->GetName(), _File);

    // Layer index
    int layerIdx = _Obj->GetLayerIdx();
    fwrite(&layerIdx, sizeof(int), 1, _File);

    // Active flag
    bool Active = _Obj->m_bActive;
    fwrite(&Active, sizeof(bool), 1, _File);

    vector<pair<UINT, Component*>> vecComps;

    // Collect components
    for (UINT i = 0; i < (UINT)COMPONENT_TYPE::END; ++i)
    {
        Component* pCom = _Obj->GetComponent((COMPONENT_TYPE)i);
        if (nullptr == pCom)
            continue;

        vecComps.push_back({i, pCom});
    }

    // Component count
    size_t CompCount = vecComps.size();
    fwrite(&CompCount, sizeof(size_t), 1, _File);

    for (size_t i = 0; i < CompCount; i++)
    {
        // Component type name
        SaveWStringToFile(ToWstring(COMPONENT_TYPE_STRING[vecComps[i].first]), _File);

        // Component-specific data
        UINT MemoryByte = vecComps[i].second->SaveToLevelFile(_File);
        PaddingMemoryBlock(MemoryByte, _File, false);
    }

    // Scripts
    const vector<Script*>& vecScripts = _Obj->GetScripts();
    size_t ScriptCount = vecScripts.size();

    // Script count
    fwrite(&ScriptCount, sizeof(size_t), 1, _File);

    for (size_t i = 0; i < ScriptCount; ++i)
    {
        SaveWStringToFile(ScriptMgr::GetScriptName(vecScripts[i]), _File);
        UINT MemoryByte = vecScripts[i]->SaveToLevelFile(_File);
        PaddingMemoryBlock(MemoryByte, _File, false);
    }

    // Save BoneSocket
    int BoneIndex = -1;
    wstring BoneSocketName;
    const tBoneSocket* pBoneSocket = _Obj->GetBoneSocket();
    if (nullptr != pBoneSocket)
    {
        BoneIndex = pBoneSocket->BoneIndex;
        BoneSocketName = pBoneSocket->SoketName;
    }

    fwrite(&BoneIndex, sizeof(int), 1, _File);
    SaveWStringToFile(BoneSocketName, _File);

    // Recursively save children
    const vector<GameObject*>& vecChild = _Obj->GetChildObject();
    size_t childcount = vecChild.size();
    fwrite(&childcount, sizeof(size_t), 1, _File);

    for (size_t i = 0; i < childcount; ++i)
    {
        SaveGameObject(vecChild[i], _File);
    }
}

Level* LevelSaveLoad::LoadLevel(const wstring& _LevelFileName)
{
    // Build the level path
    wstring strLevelPath = PathMgr::GetContentPath();
    strLevelPath += L"Levels/";
    strLevelPath += _LevelFileName;

    std::filesystem::path filePath = strLevelPath;

    // No extension provided
    if ("" == filePath.extension())
    {
        strLevelPath += Level_extension;
    }
    // Wrong extension provided
    else if (Level_extension != filePath.extension())
    {
        strLevelPath = filePath.replace_extension(Level_extension);
    }

    FILE* pFile = nullptr;
    _wfopen_s(&pFile, strLevelPath.c_str(), L"rb");

    if (nullptr == pFile)
    {
        MessageBox(nullptr, L"Level path is invalid or level does not exist", L"Level load failed", MB_OK);
        return nullptr;
    }

    // Load level name
    Level* pLevel = new Level;
    wstring strLevelName;
    LoadWStringFromFile(strLevelName, pFile);
    pLevel->SetName(strLevelName);

    // Load layers
    for (UINT i = 0; i < LAYER_MAX; ++i)
    {
        LoadLayer(pLevel->GetLayer(i), pFile);
    }

    // Physics2DMgr
    {
        for (UINT i = 0; i < LAYER_MAX; ++i)
        {
            WORD ColLayer = 0;
            fread(&ColLayer, sizeof(WORD), 1, pFile);
            Physics2DMgr::GetInst()->SetCollisionLayer(i, ColLayer);
        }

        Vec2 Gravity = Vec2();
        fread(&Gravity, sizeof(Vec2), 1, pFile);
        Physics2DMgr::GetInst()->SetGravity(Gravity);

        float PPM = 0.f;
        fread(&PPM, sizeof(float), 1, pFile);
        Physics2DMgr::GetInst()->SetPPM(PPM);
    }

    // PhysicsMgr
    {
        for (UINT i = 0; i < LAYER_MAX; ++i)
        {
            WORD ColLayer = 0;
            fread(&ColLayer, sizeof(WORD), 1, pFile);
            PhysicsMgr::GetInst()->SetCollisionLayer(i, ColLayer);
        }

        Vec3 Gravity = Vec3();
        fread(&Gravity, sizeof(Vec3), 1, pFile);
        PhysicsMgr::GetInst()->SetGravity(Gravity);

        float PPM = 0.f;
        fread(&PPM, sizeof(float), 1, pFile);
        PhysicsMgr::GetInst()->SetPPM(PPM);
    }

    fclose(pFile);

    return pLevel;
}

void LevelSaveLoad::LoadLayer(Layer* _Layer, FILE* _File)
{
    // Layer name
    wstring strLayerName;
    LoadWStringFromFile(strLayerName, _File);
    _Layer->SetName(strLayerName);

    // Load GameObjects belonging to this layer
    size_t ObjCount = 0;
    fread(&ObjCount, sizeof(size_t), 1, _File);

    for (size_t i = 0; i < ObjCount; ++i)
    {
        _Layer->AddObject(LoadGameObject(nullptr, _File), false);
    }
}

GameObject* LevelSaveLoad::LoadGameObject(GameObject* _ParentObj, FILE* _File)
{
    GameObject* pObject = new GameObject;

    // GameObject name
    wstring strName;
    LoadWStringFromFile(strName, _File);
    pObject->SetName(strName);

    // Layer index
    int layerIdx = 0;
    fread(&layerIdx, sizeof(int), 1, _File);
    pObject->m_iLayerIdx = layerIdx;

    // Active
    bool Active = true;
    fread(&Active, sizeof(bool), 1, _File);
    pObject->m_bActive = Active;

    // Component count
    size_t CompCount = 0;
    fread(&CompCount, sizeof(size_t), 1, _File);

    // Load components
    for (size_t i = 0; i < CompCount; i++)
    {
        wstring CompName;
        LoadWStringFromFile(CompName, _File);
        string CompNameStr = ToString(CompName);
        COMPONENT_TYPE type = COMPONENT_TYPE::END;

        // Look up enum from string
        for (UINT i = 0; i < (UINT)COMPONENT_TYPE::END; i++)
        {
            if (CompNameStr == COMPONENT_TYPE_STRING[i])
            {
                type = (COMPONENT_TYPE)i;
                break;
            }
        }

        Component* pComponent = nullptr;

        switch (type)
        {
        case COMPONENT_TYPE::TRANSFORM:
            pComponent = new Transform;
            break;
        case COMPONENT_TYPE::ANIMATOR2D:
            pComponent = new Animator2D;
            break;
        case COMPONENT_TYPE::ANIMATOR:
            pComponent = new Animator;
            break;
        case COMPONENT_TYPE::LIGHT2D:
            pComponent = new Light2D;
            break;
        case COMPONENT_TYPE::LIGHT:
            pComponent = new Light;
            break;
        case COMPONENT_TYPE::CAMERA:
            pComponent = new Camera;
            break;
        case COMPONENT_TYPE::RIGIDBODY2D:
            pComponent = new Rigidbody2D;
            break;
        case COMPONENT_TYPE::BOXCOLLIDER2D:
            pComponent = new BoxCollider2D;
            break;
        case COMPONENT_TYPE::CIRCLECOLLIDER2D:
            pComponent = new CircleCollider2D;
            break;
        case COMPONENT_TYPE::POLYGONCOLLIDER2D:
            pComponent = new PolygonCollider2D;
            break;
        case COMPONENT_TYPE::EDGECOLLIDER2D:
            pComponent = new EdgeCollider2D;
            break;
        case COMPONENT_TYPE::RIGIDBODY:
            pComponent = new Rigidbody;
            break;
        case COMPONENT_TYPE::BOXCOLLIDER:
            pComponent = new BoxCollider;
            break;
        case COMPONENT_TYPE::SPHERECOLLIDER:
            pComponent = new SphereCollider;
            break;
        case COMPONENT_TYPE::CAPSULECOLLIDER:
            pComponent = new CapsuleCollider;
            break;
        case COMPONENT_TYPE::MESHCOLLIDER:
            pComponent = new MeshCollider;
            break;
        case COMPONENT_TYPE::CHARACTERCONTROLLER:
            pComponent = new CharacterController;
            break;
        case COMPONENT_TYPE::SOUNDLISTENER:
            pComponent = new SoundListener;
            break;
        case COMPONENT_TYPE::MESHRENDER:
            pComponent = new MeshRender;
            break;
        case COMPONENT_TYPE::TILEMAP:
            pComponent = new TileMap;
            break;
        case COMPONENT_TYPE::PARTICLESYSTEM:
            pComponent = new ParticleSystem;
            break;
        case COMPONENT_TYPE::SKYBOX:
            pComponent = new SkyBox;
            break;
        case COMPONENT_TYPE::DECAL:
            pComponent = new Decal;
            break;
        case COMPONENT_TYPE::LANDSCAPE:
            pComponent = new LandScape;
            break;
        case COMPONENT_TYPE::TEXTRENDER:
            pComponent = new TextRender;
            break;
        default:
            assert(nullptr); // No matching component for this type
            break;
        }

        // Load component-specific data. If the saved component type was
        // not recognized (Phase 9 9c renames invalidated old type tags
        // like `CTransform` for any pre-9c saved level — accepted per
        // Direction §3), skip past the fixed-size memory block to stay
        // aligned with the next component / script entry.
        if (nullptr == pComponent)
        {
            LOG(Error, "Unknown component type '%s' in level - skipping block", CompNameStr.c_str());
            PaddingMemoryBlock(0, _File, true);
            continue;
        }

        pObject->AddComponent(pComponent);

        UINT MemoryByte = pComponent->LoadFromLevelFile(_File);
        PaddingMemoryBlock(MemoryByte, _File, true);
    }

    // Script count
    size_t ScriptCount = 0;
    fread(&ScriptCount, sizeof(size_t), 1, _File);

    for (size_t i = 0; i < ScriptCount; ++i)
    {
        wstring strScriptName;
        LoadWStringFromFile(strScriptName, _File);

        Script* pScript = ScriptMgr::GetScript(strScriptName);
        // Saved levels written before the Phase 9 9c rename store the
        // C-prefixed script class name (e.g. "CEngineTestScript"); the
        // post-rename ScriptMgr only knows "EngineTestScript", so the
        // lookup returns nullptr. Skip the entry instead of crashing in
        // AddComponent's GetComponentType() deref.
        if (nullptr == pScript)
        {
            LOG(Error, "Unknown script '%s' in level - skipping block", ToString(strScriptName).c_str());
            PaddingMemoryBlock(0, _File, true);
            continue;
        }

        pObject->AddComponent(pScript);
        UINT MemoryByte = pScript->LoadFromLevelFile(_File);
        PaddingMemoryBlock(MemoryByte, _File, true);
    }

    // Load BoneSocket
    int BoneIndex = -1;
    wstring BoneSocketName;
    fread(&BoneIndex, sizeof(int), 1, _File);
    LoadWStringFromFile(BoneSocketName, _File);

    if (nullptr != _ParentObj && -1 != BoneIndex)
    {
        const tMTBone& Bone = _ParentObj->GetAnimator()->GetSkeletalMesh()->GetBones()->at(BoneIndex);
        for (tBoneSocket* BoneSocket : Bone.vecBoneSocket)
        {
            if (BoneSocket->SoketName == BoneSocketName)
            {
                pObject->SetBoneSocket(BoneSocket);
                break;
            }
        }
    }

    // Recursively load children
    size_t childcount = 0;
    fread(&childcount, sizeof(size_t), 1, _File);

    for (size_t i = 0; i < childcount; ++i)
    {
        pObject->AddChild(LoadGameObject(pObject, _File));
    }

    return pObject;
}

void LevelSaveLoad::PaddingMemoryBlock(UINT MemoryByte, FILE* _File, bool _bRead)
{
    // Component/script payload exceeds the fixed memory block size
    if (MemoryByte > MemoryBlockSize)
    {
        MessageBox(nullptr, L"Memory Overflow!!", L"MemoryBlock padding failed", MB_ICONHAND);
        return;
    }

    // No padding needed if size matches exactly
    if (MemoryByte == MemoryBlockSize)
        return;

    // Pad with zeros
    UINT PaddingByte = MemoryBlockSize - MemoryByte;
    vector<char> padding(PaddingByte, 0);

    if (_bRead)
    {
        fread(padding.data(), padding.size(), 1, _File);
    }
    else
    {
        fwrite(padding.data(), padding.size(), 1, _File);
    }
}

} // namespace forest
