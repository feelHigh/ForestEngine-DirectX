#pragma once
#include "GameObject.h"


namespace forest
{
class GameObjectEx : public GameObject
{
public:
    virtual void begin() override;
    virtual void tick() override;
    virtual void finaltick() override;

    CLONE(GameObjectEx);
};

} // namespace forest
