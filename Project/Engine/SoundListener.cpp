#include "pch.h"
#include "SoundListener.h"
#include "Transform.h"


namespace forest
{
SoundListener::SoundListener()
    : Component(COMPONENT_TYPE::SOUNDLISTENER)
{
}

SoundListener::~SoundListener()
{
}

void SoundListener::finaltick()
{
    Vec3 WorldPos = GetTransform()->GetWorldPos();
    Vec3 WorldFront = GetTransform()->GetWorldDir(DIR_TYPE::FRONT);
    Vec3 WorldUp = GetTransform()->GetWorldDir(DIR_TYPE::UP);

    FMOD_VECTOR listenerPos = {WorldPos.x, WorldPos.y, WorldPos.z};
    FMOD_VECTOR listenerVel = {0.0f, 0.0f, 0.0f};
    FMOD_VECTOR forward = {WorldFront.x, WorldFront.y, WorldFront.z};
    FMOD_VECTOR up = {WorldUp.x, WorldUp.y, WorldUp.z};

    Sound::g_pFMOD->set3DListenerAttributes(0, &listenerPos, &listenerVel, &forward, &up);
}

UINT SoundListener::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;
    return MemoryByte;
}

UINT SoundListener::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;
    return MemoryByte;
}

} // namespace forest
