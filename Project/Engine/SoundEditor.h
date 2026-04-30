#pragma once
#include "Editor.h"


namespace forest
{
class SoundEditor : public Editor
{
private:
    Ptr<Sound> m_sound;
    int m_playPosition;
    float m_volume;
    float m_pitch;

public:
    virtual void init() override{};
    virtual void tick() override{};
    virtual void finaltick() override{};
    virtual void render(bool* open) override;

private:
    void render();

private:
    void DrawDetails();

public:
    void SetSound(Ptr<Sound> _Sound);

public:
    SoundEditor();
    virtual ~SoundEditor();
};

} // namespace forest
