#pragma once
#include "Entity.h"
#include "Layer.h"
#include "GameObject.h"


namespace forest
{
class Level : public Entity
{
private:
    Layer* m_arrLayer[LAYER_MAX];
    LEVEL_STATE m_state;
    LEVEL_STATE m_prevState;
    int m_stepFrames;

public:
    virtual void begin();
    virtual void tick();
    virtual void finaltick();

    // _bChildMove : whether descendants are also moved into the same layer
    void AddObject(GameObject* _Object, int _LayerIdx, bool _bChildMove = true);
    void AddObject(GameObject* _Object, const wstring& _strLayerName, bool _bChildMove = true);

    Layer* GetLayer(int _iLayerIdx) const { return m_arrLayer[_iLayerIdx]; }
    Layer* GetLayer(const wstring& _strLayerName) const;

public:
    void ChangeState(LEVEL_STATE _NextState);
    LEVEL_STATE GetState() const { return m_state; }
    LEVEL_STATE GetPrevState() const { return m_prevState; }
    void Step(int _Frames = 1);

public:
    GameObject* FindObjectByName(const wstring& _strName);
    
    template <typename T>
    GameObject* FindObjectOfType();

    template <typename T>
    vector<GameObject*> FindObjectsOfType();

    int FindLayerIndexByName(const wstring& _strName);
    wstring FindLayerNameByIndex(int _Index);

    bool IsExistLevel(GameObject* _Object); 

private:
    void clear();

    CLONE(Level);

public:
    Level();
    Level(const Level& origin);
    virtual ~Level();

    friend class LevelMgr;
};

template <typename T>
inline GameObject* Level::FindObjectOfType()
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

                if (nullptr != pObject->GetComponent<T>() || nullptr != pObject->GetScript<T>())
                {
                    return pObject;
                }
            }
        }
    }

    return nullptr;
}

template <typename T>
inline vector<GameObject*> Level::FindObjectsOfType()
{
    vector<GameObject*> vecObj;

    for (UINT i = 0; i < LAYER_MAX; ++i)
    {
        if (nullptr == m_arrLayer[i])
            continue;

        const vector<GameObject*>& vecParent = m_arrLayer[i]->GetParentObjects();

        for (size_t j = 0; j < vecParent.size(); ++j)
        {
            list<GameObject*> queue;
            queue.push_back(vecParent[j]);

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

                if (nullptr != pObject->GetComponent<T>() || nullptr != pObject->GetScript<T>())
                {
                    vecObj.push_back(pObject);
                }
            }
        }
    }

    return vecObj;
}

} // namespace forest
