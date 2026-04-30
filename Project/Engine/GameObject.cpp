#include "pch.h"
#include "GameObject.h"

#include "LevelMgr.h"
#include "Physics2DMgr.h"
#include "TaskMgr.h"
#include <Scripts/ScriptMgr.h>

#include "Component.h"
#include "RenderComponent.h"

#include "Script.h"

#include "Level.h"
#include "Layer.h"

#include "GrabageCollector.h"


namespace forest
{
GameObject::GameObject()
    : m_arrCom{}
    , m_renderCom(nullptr)
    , m_parent(nullptr)
    , m_iLayerIdx(-1) // not attached to any layer
    , m_bActive(true)
    , m_bDead(false)
    , m_bBeginCalled(false)
    , m_boneSocket(nullptr)
{
}

GameObject::GameObject(const GameObject& origin)
    : Entity(origin)
    , m_arrCom{}
    , m_renderCom(nullptr)
    , m_parent(nullptr)
    , m_iLayerIdx(origin.m_iLayerIdx)
    , m_bActive(origin.m_bActive)
    , m_bDead(false)
    , m_bBeginCalled(false)
    , m_boneSocket(origin.m_boneSocket)
{
    for (UINT i = 0; i < (UINT)COMPONENT_TYPE::END; ++i)
    {
        if (nullptr == origin.m_arrCom[i])
            continue;

        Component* pComp = origin.m_arrCom[i]->Clone();
        if (nullptr == pComp)
        {
            LOG(Error, "%s Clone Failed!!", COMPONENT_TYPE_STRING[i]);
        }
        else
        {
            AddComponent(pComp);
        }
    }

    for (size_t i = 0; i < origin.m_vecScript.size(); ++i)
    {
        Script* pScript = origin.m_vecScript[i]->Clone();
        if (nullptr == pScript)
        {
            LOG(Error, "%s Clone Failed!!", ToString(ScriptMgr::GetScriptName(origin.m_vecScript[i])).c_str());
        }
        else
        {
            AddComponent(pScript);
        }
    }

    for (size_t i = 0; i < origin.m_vecChild.size(); ++i)
    {
        AddChild(origin.m_vecChild[i]->Clone());
    }
}

GameObject::~GameObject()
{
    Delete_Array(m_arrCom);
    Delete_Vec(m_vecScript);
    Delete_Vec(m_vecChild);
}

void GameObject::begin()
{
    // skip if inactive, not attached to a layer, or begin already ran
    if (!m_bActive || -1 == m_iLayerIdx || m_bBeginCalled)
        return;

    m_bBeginCalled = true;

    for (UINT i = 0; i < UINT(COMPONENT_TYPE::END); ++i)
    {
        if (nullptr != m_arrCom[i])
        {
            m_arrCom[i]->begin();
        }
    }

    for (size_t i = 0; i < m_vecScript.size(); ++i)
    {
        m_vecScript[i]->begin();
    }

    for (size_t i = 0; i < m_vecChild.size(); ++i)
    {
        m_vecChild[i]->begin();
    }
}

void GameObject::tick()
{
    // skip if inactive or not attached to a layer
    if (!m_bActive || -1 == m_iLayerIdx)
        return;

    for (UINT i = 0; i < UINT(COMPONENT_TYPE::END); ++i)
    {
        if (nullptr == m_arrCom[i])
            continue;

        m_arrCom[i]->tick();
    }

    for (size_t i = 0; i < m_vecScript.size(); ++i)
    {
        m_vecScript[i]->tick();
    }

    for (size_t i = 0; i < m_vecChild.size(); ++i)
    {
        m_vecChild[i]->tick();
    }
}

void GameObject::finaltick()
{
    // skip if inactive or not attached to a layer
    if (!m_bActive || -1 == m_iLayerIdx)
        return;

    for (UINT i = 0; i < UINT(COMPONENT_TYPE::END); ++i)
    {
        if (nullptr == m_arrCom[i])
            continue;

        m_arrCom[i]->finaltick();
    }

    // register this object with its layer for this frame's render pass
    Layer* pCurLayer = LevelMgr::GetInst()->GetCurrentLevel()->GetLayer(m_iLayerIdx);
    pCurLayer->RegisterGameObject(this);

    // hand dead children off to the garbage collector
    vector<GameObject*>::iterator iter = m_vecChild.begin();
    for (; iter != m_vecChild.end();)
    {
        (*iter)->finaltick();

        if ((*iter)->m_bDead)
        {
            GrabageCollector::GetInst()->Add(*iter);
            iter = m_vecChild.erase(iter);
        }
        else
        {
            ++iter;
        }
    }
}

void GameObject::render()
{
    if (nullptr == m_renderCom)
        return;

    m_renderCom->render();
}

void GameObject::render(Ptr<Material> _mtrl)
{
    if (nullptr == m_renderCom)
        return;

    m_renderCom->render(_mtrl);
}

void GameObject::AddComponent(Component* _Component)
{
    if (nullptr == _Component)
    {
        assert(nullptr); // caller should not pass null; guard against unknown deserializer types reaching here
        return;
    }

    COMPONENT_TYPE type = _Component->GetComponentType();

    if (type == COMPONENT_TYPE::SCRIPT)
    {
        // SCRIPT-typed component must actually derive from Script
        if (nullptr == dynamic_cast<Script*>(_Component))
        {
            assert(nullptr);
            return;
        }

        m_vecScript.push_back((Script*)_Component);
        _Component->m_owner = this;
    }
    else
    {
        // a component of this type is already attached
        if (nullptr != m_arrCom[(UINT)type])
        {
            assert(nullptr);
            return;
        }

        m_arrCom[(UINT)type] = _Component;
        _Component->m_owner = this;

        RenderComponent* pRenderCom = dynamic_cast<RenderComponent*>(_Component);
        if (nullptr != pRenderCom)
        {
            // only one RenderComponent allowed per object
            if (nullptr != m_renderCom)
            {
                assert(nullptr);
                return;
            }

            m_renderCom = pRenderCom;
        }
    }
}

void GameObject::RemoveComponent(COMPONENT_TYPE _Type)
{
    if (nullptr == m_arrCom[(UINT)_Type])
        return;

    // Transform cannot be removed
    if (COMPONENT_TYPE::TRANSFORM == _Type)
        return;

    // Render Component
    if (COMPONENT_TYPE::MESHRENDER == _Type || COMPONENT_TYPE::TILEMAP == _Type || COMPONENT_TYPE::PARTICLESYSTEM == _Type ||
        COMPONENT_TYPE::SKYBOX == _Type || COMPONENT_TYPE::DECAL == _Type || COMPONENT_TYPE::LANDSCAPE == _Type ||
        COMPONENT_TYPE::TEXTRENDER == _Type)
    {
        m_renderCom = nullptr;
    }

    delete m_arrCom[(UINT)_Type];
    m_arrCom[(UINT)_Type] = nullptr;
}

void GameObject::RemoveScript(Script* _script)
{
    std::vector<Script*>::iterator iter = m_vecScript.begin();

    for (; iter != m_vecScript.end(); iter++)
    {
        if ((*iter) == _script)
        {
            m_vecScript.erase(iter);
            delete _script;
            _script = nullptr;
            break;
        }
    }
}

void GameObject::DisconnectWithParent()
{
    if (nullptr == m_parent)
        return;

    bool bSuccess = false;
    vector<GameObject*>::iterator iter = m_parent->m_vecChild.begin();
    for (; iter != m_parent->m_vecChild.end(); ++iter)
    {
        if (*iter == this)
        {
            m_parent->m_vecChild.erase(iter);
            m_parent = nullptr;
            m_boneSocket = nullptr;
            bSuccess = true;
            break;
        }
    }

    // child references a parent that does not list it as a child
    if (!bSuccess)
    {
        assert(nullptr);
    }
}

void GameObject::DisconnectWithLayer()
{
    if (-1 == m_iLayerIdx)
        return;

    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();
    Layer* pCurLayer = pCurLevel->GetLayer(m_iLayerIdx);
    pCurLayer->DetachGameObject(this);
}

void GameObject::AddChild(GameObject* _Child)
{
    if (_Child->m_parent)
    {
        // detach from previous parent first
        _Child->DisconnectWithParent();
    }
    else
    {
        // incoming object was a top-level parent: remove it from its layer's parent list
        // but preserve the layer index
        int iLayerIdx = _Child->m_iLayerIdx;
        _Child->DisconnectWithLayer();
        _Child->m_iLayerIdx = iLayerIdx;
    }

    // inherit parent's layer if child has none
    if (-1 == _Child->m_iLayerIdx)
        _Child->m_iLayerIdx = m_iLayerIdx;

    // wire up parent-child link
    _Child->m_parent = this;
    m_vecChild.push_back(_Child);
}

bool GameObject::IsActive() const
{
    bool bActive = m_bActive;

    // children inherit inactive state from any ancestor
    if (bActive)
    {
        GameObject* pParent = GetParent();

        while (pParent)
        {
            bActive = pParent->IsActive();

            if (!bActive)
                break;

            pParent = pParent->GetParent();
        }
    }

    return bActive;
}

void GameObject::SetActive(bool _bActive)
{
    tTask task = {};
    task.Type = TASK_TYPE::ACTIVE_OBJECT;
    task.Param_1 = (DWORD_PTR)this;
    task.Param_2 = (DWORD_PTR)_bActive;
    TaskMgr::GetInst()->AddTask(task);
}

bool GameObject::IsAncestor(GameObject* _Other)
{
    GameObject* pParent = m_parent;

    while (pParent)
    {
        if (pParent == _Other)
            return true;

        pParent = pParent->m_parent;
    }

    return false;
}

GameObject* GameObject::GetChildObject(const wstring& _Name) const
{
    for (const auto& iter : m_vecChild)
    {
        if (iter->GetName() == _Name)
        {
            return iter;
        }
    }

    return nullptr;
}

void GameObject::DetachBoneSockets()
{
    for (GameObject* pChild : m_vecChild)
    {
        if (nullptr != pChild->GetBoneSocket())
        {
            pChild->SetBoneSocket(nullptr);
        }
    }
}

} // namespace forest
