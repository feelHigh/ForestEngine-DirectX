#pragma once
#include "singleton.h"


namespace forest
{
class Entity;

class GrabageCollector : public Singleton<GrabageCollector>
{
    SINGLE(GrabageCollector);

private:
    vector<Entity*> m_vecEntity;
    float m_accTime;

public:
    void tick();

    void Add(Entity* _Entity) { m_vecEntity.push_back(_Entity); }
    void Clear();
};

} // namespace forest
