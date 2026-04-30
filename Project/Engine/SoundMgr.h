#pragma once


namespace forest
{
struct tSoundEvent
{
    Ptr<Sound> pSound;
    float StartVolume;
    float EndVolume;
    float Acc;               // accumulated time
    float Duration;          // fade duration from StartVolume to EndVolume
    bool bLoopAfterDuration; // loop or stop once duration elapses
    bool bOverlap;

    // 3DSound Param
    bool b3DSound;
    Vec3 WorldPos;
    float Mindistance;
    float Maxdistance;
};

class SoundMgr : public Singleton<SoundMgr>
{
    SINGLE(SoundMgr);

private:
    std::list<tSoundEvent> m_listSoundEvent;
    bool m_bSoundLock;

public:
    void tick();
    void FadeSound(const wstring& _SoundPath, float _StartVolume, float _EndVolume, float _Duration, bool _bLoopAfterDuration, bool _bOverlap = false,
                   bool _b3DSound = false, Vec3 _WorldPos = Vec3(), float _Mindistance = 100.f, float _Maxdistance = 1000.f);
    void ClearSoundEvent();

public:
    bool IsSoundLock() const { return m_bSoundLock; }
    void SetSoundLock(bool _bLock) { m_bSoundLock = _bLock; }
};

} // namespace forest
