#include "pch.h"
#include "Layer.h"

#include "GameObject.h"
#include "GrabageCollector.h"


namespace forest
{
Layer::Layer()
    : m_iLayerIdx(-1)
{
}

Layer::Layer(const Layer& origin)
    : Entity(origin)
    , m_iLayerIdx(origin.m_iLayerIdx)
{
    for (size_t i = 0; i < origin.m_vecParent.size(); i++)
    {
        AddObject(origin.m_vecParent[i]->Clone(), false);
    }
}

Layer::~Layer()
{
    Delete_Vec(m_vecParent);
}

void Layer::begin()
{
    for (size_t i = 0; i < m_vecParent.size(); i++)
    {
        m_vecParent[i]->begin();
    }
}

void Layer::tick()
{
    for (size_t i = 0; i < m_vecParent.size(); i++)
    {
        m_vecParent[i]->tick();
    }
}

void Layer::finaltick()
{
    vector<GameObject*>::iterator iter = m_vecParent.begin();

    // Dead objects go to the garbage collector
    for (; iter != m_vecParent.end();)
    {
        (*iter)->finaltick();

        if ((*iter)->IsDead())
        {
            GrabageCollector::GetInst()->Add(*iter);
            iter = m_vecParent.erase(iter);
        }
        else
        {
            ++iter;
        }
    }
}

void Layer::AddObject(GameObject* _Object, bool _bMove)
{
    // _bMove == true : descendants of _Object also move to this layer.
    // _bMove == false: descendants stay in their current layer, except those with no layer (-1) which follow the parent.

    // Top-level parent path
    if (nullptr == _Object->GetParent())
    {
        // Currently in another layer: remove from previous layer's parent vector
        if (-1 != _Object->m_iLayerIdx)
        {
            _Object->DisconnectWithLayer();
        }

        // Track top-level parent in m_vecParent
        m_vecParent.push_back(_Object);
    }

    // Update layer membership for the object and traverse children
    list<GameObject*> queue;
    queue.push_back(_Object);

    // Walk the input object together with its entire descendant tree
    while (!queue.empty())
    {
        GameObject* pObject = queue.front();
        queue.pop_front();

        for (size_t i = 0; i < pObject->m_vecChild.size(); ++i)
        {
            queue.push_back(pObject->m_vecChild[i]);
        }

        // The originally-passed object always moves to this layer
        if (pObject == _Object)
            pObject->m_iLayerIdx = m_iLayerIdx;
        else
        {
            // Children follow the parent if _bMove is true
            if (_bMove)
                pObject->m_iLayerIdx = m_iLayerIdx;
            // Or if they currently have no layer
            else if (-1 == pObject->m_iLayerIdx)
                pObject->m_iLayerIdx = m_iLayerIdx;
        }
    }
}

bool Layer::DetachGameObject(GameObject* _Object)
{
    // Bail if not attached or not part of this layer
    if (nullptr == _Object || -1 == _Object->m_iLayerIdx || _Object->m_iLayerIdx != m_iLayerIdx)
        return false;

    // Has a parent: just clear layer membership
    if (nullptr != _Object->GetParent())
    {
        _Object->m_iLayerIdx = -1;
        return true;
    }

    // Top-level parent: also remove from m_vecParent
    else
    {
        vector<GameObject*>::iterator iter = m_vecParent.begin();
        for (; iter != m_vecParent.end(); ++iter)
        {
            if (*iter == _Object)
            {
                m_vecParent.erase(iter);
                _Object->m_iLayerIdx = -1;
                return true;
            }
        }
    }

    // Not found in this layer
    return false;
}
} // namespace forest
