#pragma once
#include "Entity.h"


namespace forest
{
class GameObject;

class Layer : public Entity
{
private:
    vector<GameObject*> m_vecParent;
    vector<GameObject*> m_vecObjects;
    int m_iLayerIdx;

public:
    void begin();
    void tick();
    void finaltick();

public:
    // Remove a specific object from this layer
    bool DetachGameObject(GameObject* _Object);
    void RegisterGameObject(GameObject* _Object) { m_vecObjects.push_back(_Object); }
    int GetLayerIdx() const { return m_iLayerIdx; }

    const vector<GameObject*>& GetParentObjects() const { return m_vecParent; }
    const vector<GameObject*>& GetLayerObjects() const { return m_vecObjects; }

    void AddObject(GameObject* _Object, bool _bMove);

    CLONE(Layer);
public:
    Layer();
    Layer(const Layer& origin);
    virtual ~Layer();

    friend class Level;
};

} // namespace forest
