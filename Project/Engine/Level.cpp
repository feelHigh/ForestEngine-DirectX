#include "pch.h"
#include "Level.h"

#include "TimeMgr.h"
#include "RenderMgr.h"
#include "Physics2DMgr.h"
#include "PhysicsMgr.h"

#include "Layer.h"
#include "GameObject.h"
#include "Transform.h"
#include "Camera.h"


namespace forest
{
Level::Level()
    : m_arrLayer{}
    , m_state(LEVEL_STATE::STOP)
    , m_prevState(m_state)
    , m_stepFrames(0)
{
    for (UINT i = 0; i < LAYER_MAX; ++i)
    {
        m_arrLayer[i] = new Layer;
        m_arrLayer[i]->m_iLayerIdx = i;
    }
}

Level::Level(const Level& origin)
    : Entity(origin)
    , m_arrLayer{}
    , m_state(LEVEL_STATE::STOP)
    , m_prevState(m_state)
    , m_stepFrames(origin.m_stepFrames)
{
    for (size_t i = 0; i < LAYER_MAX; i++)
    {
        m_arrLayer[i] = origin.m_arrLayer[i]->Clone();
    }
}

Level::~Level()
{
    Delete_Array(m_arrLayer);
}

void Level::begin()
{
    for (int i = 0; i < LAYER_MAX; ++i)
    {
        m_arrLayer[i]->begin();
    }
}

void Level::tick()
{
    for (int i = 0; i < LAYER_MAX; ++i)
    {
        m_arrLayer[i]->tick();
    }
}

void Level::finaltick()
{
    for (int i = 0; i < LAYER_MAX; ++i)
    {
        m_arrLayer[i]->finaltick();
    }

    // Step
    if (0 < m_stepFrames)
    {
        m_stepFrames--;

        if (0 == m_stepFrames)
            TimeMgr::GetInst()->LockDeltaTime(true);
    }
}

void Level::AddObject(GameObject* _Object, int _LayerIdx, bool _bChildMove)
{
    if (nullptr == _Object || _LayerIdx < 0 || _LayerIdx >= LAYER_MAX)
        return;

    m_arrLayer[_LayerIdx]->AddObject(_Object, _bChildMove);
}

void Level::AddObject(GameObject* _Object, const wstring& _strLayerName, bool _bChildMove)
{
    if (nullptr == _Object)
        return;

    Layer* pLayer = GetLayer(_strLayerName);
    if (nullptr == pLayer)
        return;

    pLayer->AddObject(_Object, _bChildMove);
}

Layer* Level::GetLayer(const wstring& _strLayerName) const
{
    for (int i = 0; i < LAYER_MAX; ++i)
    {
        if (_strLayerName == m_arrLayer[i]->GetName())
        {
            return m_arrLayer[i];
        }
    }
    return nullptr;
}

GameObject* Level::FindObjectByName(const wstring& _strName)
{
    for (UINT i = 0; i < LAYER_MAX; ++i)
    {
        if (nullptr == m_arrLayer[i])
            continue;

        const vector<GameObject*>& vecParent = m_arrLayer[i]->GetParentObjects();

        for (size_t j = 0; j < vecParent.size(); ++j)
        {
            list<GameObject*> queue;
            queue.push_back(vecParent[j]);

            // Walk the parent and its full descendant tree
            while (!queue.empty())
            {
                GameObject* pObject = queue.front();
                queue.pop_front();

                if (nullptr == pObject)
                    continue;

                const vector<GameObject*>& vecChild = pObject->GetChildObject();
                for (size_t k = 0; k < vecChild.size(); ++k)
                {
                    queue.push_back(vecChild[k]);
                }

                if (_strName == pObject->GetName())
                {
                    return pObject;
                }
            }
        }
    }

    return nullptr;
}

void Level::ChangeState(LEVEL_STATE _NextState)
{
    m_prevState = m_state;
    m_state = _NextState;

    if (m_prevState == _NextState)
    {
        if (LEVEL_STATE::PLAY == m_prevState)
        {
            TimeMgr::GetInst()->LockDeltaTime(false);
            RenderMgr::GetInst()->ActiveEditorMode(false);
        }
        else if (LEVEL_STATE::SIMULATE == m_prevState)
        {
            TimeMgr::GetInst()->LockDeltaTime(false);
            RenderMgr::GetInst()->ActiveEditorMode(true);
        }
        else if (LEVEL_STATE::PAUSE == m_prevState)
        {
            TimeMgr::GetInst()->LockDeltaTime(true);
            RenderMgr::GetInst()->ActiveEditorMode(true);
        }
        else if (LEVEL_STATE::STOP == m_prevState)
        {
            TimeMgr::GetInst()->LockDeltaTime(true);
            RenderMgr::GetInst()->ActiveEditorMode(true);
            Physics2DMgr::GetInst()->OnPhysics2DStop();
            PhysicsMgr::GetInst()->OnPhysicsStop();
        }
    }
    else
    {
        switch (m_prevState)
        {
        case LEVEL_STATE::PLAY: {
            if (LEVEL_STATE::PAUSE == _NextState)
            {
                RenderMgr::GetInst()->ActiveEditorMode(true);
                TimeMgr::GetInst()->LockDeltaTime(true);

                Camera* MainCam = RenderMgr::GetInst()->GetMainCamera();
                Camera* EditorCam = RenderMgr::GetInst()->GetEditorCamera();

                // Sync editor camera transform to the main camera
                if (nullptr != MainCam)
                {
                    EditorCam->GetTransform()->SetLocalPos(MainCam->GetTransform()->GetWorldPos());
                    EditorCam->GetTransform()->SetLocalRotation(MainCam->GetTransform()->GetWorldQuaternion().ToEuler());
                }
            }
            else if (LEVEL_STATE::STOP == _NextState)
            {
                TimeMgr::GetInst()->LockDeltaTime(true);
                RenderMgr::GetInst()->ActiveEditorMode(true);
                Physics2DMgr::GetInst()->OnPhysics2DStop();
                PhysicsMgr::GetInst()->OnPhysicsStop();

                // Static Light Depth Map Clear
                Texture::Clear(24);
                Texture::Clear(25);
                Texture::Clear(26);
            }
        }
        break;
        case LEVEL_STATE::SIMULATE: {
            TimeMgr::GetInst()->LockDeltaTime(true);

            // if (LEVEL_STATE::PAUSE == _NextState)
            //{
            // }
            if (LEVEL_STATE::STOP == _NextState)
            {
                RenderMgr::GetInst()->ActiveEditorMode(true);
                Physics2DMgr::GetInst()->OnPhysics2DStop();
                PhysicsMgr::GetInst()->OnPhysicsStop();

                // Static Light Depth Map Clear
                Texture::Clear(24);
                Texture::Clear(25);
                Texture::Clear(26);
            }
        }
        break;
        case LEVEL_STATE::PAUSE: {
            if (LEVEL_STATE::PLAY == _NextState)
            {
                RenderMgr::GetInst()->ActiveEditorMode(false);
                TimeMgr::GetInst()->LockDeltaTime(false);
            }
            else if (LEVEL_STATE::SIMULATE == _NextState)
            {
                TimeMgr::GetInst()->LockDeltaTime(false);
            }
            else if (LEVEL_STATE::STOP == _NextState)
            {
                TimeMgr::GetInst()->LockDeltaTime(true);
                RenderMgr::GetInst()->ActiveEditorMode(true);
                Physics2DMgr::GetInst()->OnPhysics2DStop();
                PhysicsMgr::GetInst()->OnPhysicsStop();

                // Static Light Depth Map Clear
                Texture::Clear(24);
                Texture::Clear(25);
                Texture::Clear(26);
            }
        }
        break;
        case LEVEL_STATE::STOP: {
            TimeMgr::GetInst()->LockDeltaTime(false);
            Physics2DMgr::GetInst()->OnPhysics2DStart();
            PhysicsMgr::GetInst()->OnPhysicsStart();
            RenderMgr::GetInst()->render_StaticShadowDepth();
            begin();

            if (LEVEL_STATE::PLAY == _NextState)
            {
                RenderMgr::GetInst()->ActiveEditorMode(false);
            }
            else if (LEVEL_STATE::SIMULATE == _NextState)
            {
                RenderMgr::GetInst()->ActiveEditorMode(true);
            }
        }
        break;
        }
    }
}

void Level::Step(int _Frames)
{
    m_stepFrames = _Frames;
    TimeMgr::GetInst()->LockDeltaTime(false);
}

int Level::FindLayerIndexByName(const wstring& _strName)
{
    int Idx = -1;
    for (int i = 0; i < LAYER_MAX; i++)
    {
        if (_strName == GetLayer(i)->GetName())
        {
            Idx = i;
            break;
        }
    }

    return Idx;
}

wstring Level::FindLayerNameByIndex(int _Index)
{
    if (_Index < 0 || _Index >= LAYER_MAX)
        return wstring();

    return GetLayer(_Index)->GetName();
}

bool Level::IsExistLevel(GameObject* _Object)
{
    for (UINT i = 0; i < LAYER_MAX; ++i)
    {
        if (nullptr == m_arrLayer[i])
            continue;

        const vector<GameObject*>& vecParent = m_arrLayer[i]->GetParentObjects();

        for (size_t j = 0; j < vecParent.size(); ++j)
        {
            list<GameObject*> queue;
            queue.push_back(vecParent[j]);

            // Walk the parent and its full descendant tree
            while (!queue.empty())
            {
                GameObject* pObject = queue.front();
                queue.pop_front();

                if (nullptr == pObject)
                    continue;

                const vector<GameObject*>& vecChild = pObject->GetChildObject();
                for (size_t k = 0; k < vecChild.size(); ++k)
                {
                    queue.push_back(vecChild[k]);
                }

                // Found in level
                if (_Object == pObject)
                {
                    return true;
                }
            }
        }
    }

    return false;
}

void Level::clear()
{
    for (UINT i = 0; i < LAYER_MAX; ++i)
    {
        m_arrLayer[i]->m_vecObjects.clear();
    }
}
} // namespace forest
