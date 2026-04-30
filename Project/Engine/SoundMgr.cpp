#include "pch.h"
#include "SoundMgr.h"
#include "TimeMgr.h"


namespace forest
{
SoundMgr::SoundMgr()
    : m_listSoundEvent{}
    , m_bSoundLock(false)
{
}

SoundMgr::~SoundMgr()
{
}

void SoundMgr::tick()
{
    std::list<tSoundEvent>::iterator iter = m_listSoundEvent.begin();

    for (; iter != m_listSoundEvent.end();)
    {
        tSoundEvent& Event = *iter;
        Event.Acc += DT_ENGINE;

        if (Event.Acc >= Event.Duration)
        {
            // stop sound after duration elapses
            if (!Event.bLoopAfterDuration)
            {
                Event.pSound->Stop();
            }

            iter = m_listSoundEvent.erase(iter);
            continue;
        }

        float fVolume = Lerp(Event.StartVolume, Event.EndVolume, Event.Acc / Event.Duration);

        // start playback on first tick
        if (!Event.pSound->IsPlaying())
        {
            if (Event.b3DSound)
            {
                Event.pSound->Play3D(Event.WorldPos, 0, fVolume, Event.bOverlap, Event.Mindistance, Event.Maxdistance);
            }
            else
            {
                Event.pSound->Play2D(0, fVolume, Event.bOverlap);
            }
        }
        // already playing -> just update volume
        else
        {
            Event.pSound->SetVolume(fVolume);
        }

        ++iter;
    }
}

void SoundMgr::FadeSound(const wstring& _SoundPath, float _StartVolume, float _EndVolume, float _Duration, bool _bLoopAfterDuration, bool _bOverlap,
                          bool _b3DSound, Vec3 _WorldPos, float _Mindistance, float _Maxdistance)
{
    Ptr<Sound> pSound = AssetMgr::GetInst()->Load<Sound>(_SoundPath, _SoundPath);

    // sound not found
    if (nullptr == pSound)
        return;

    std::list<tSoundEvent>::iterator iter = m_listSoundEvent.begin();

    for (; iter != m_listSoundEvent.end(); iter++)
    {
        // sound already registered with SoundMgr
        if (iter->pSound == pSound)
        {
            return;
        }
    }

    tSoundEvent SoundEvent;
    SoundEvent.pSound = pSound;
    SoundEvent.StartVolume = _StartVolume;
    SoundEvent.EndVolume = _EndVolume;
    SoundEvent.Acc = 0.f;
    SoundEvent.Duration = _Duration;
    SoundEvent.bLoopAfterDuration = _bLoopAfterDuration;
    SoundEvent.bOverlap = _bOverlap;
    SoundEvent.b3DSound = _b3DSound;
    SoundEvent.WorldPos = _WorldPos;
    SoundEvent.Mindistance = _Mindistance;
    SoundEvent.Maxdistance = _Maxdistance;

    m_listSoundEvent.push_back(SoundEvent);
}

void SoundMgr::ClearSoundEvent()
{
    std::list<tSoundEvent>::iterator iter = m_listSoundEvent.begin();

    for (; iter != m_listSoundEvent.end();)
    {
        (*iter).pSound->Stop();
    }

    m_listSoundEvent.clear();
}

} // namespace forest
