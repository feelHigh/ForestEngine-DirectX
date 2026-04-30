#pragma once
#include "Component.h"


namespace forest
{
class SoundListener : public Component
{
public:
    virtual void finaltick() override;

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(SoundListener);

public:
    SoundListener();
    virtual ~SoundListener();
};

} // namespace forest
