#pragma once
#include "Component.h"

#include "Ptr.h"
#include "Texture.h"
#include "Material.h"
#include "Mesh.h"


namespace forest
{
class Mesh;
class StructuredBuffer;

class Animator : public Component
{
private:
    AnimatorUpdateMode m_updateMode;

    Ptr<Mesh> m_skeletalMesh;

    map<wstring, int> m_mapClip; // Key, Clip Index

    int m_curClipIdx;
    vector<double> m_vecClipUpdateTime;

    bool m_bPlay;
    bool m_bRepeat;
    bool m_bReverse;
    float m_playSpeed;

    double m_frameRate; // Animation FPS
    double m_curTime;

    int m_frameIdx;
    int m_nextFrameIdx;
    float m_ratio;      // blend ratio between frames

    vector<Matrix> m_boneTransformMat;
    StructuredBuffer* m_boneTransformMatBuffer;

    StructuredBuffer* m_boneFinalMatBuffer;
    StructuredBuffer* m_prevBoneFinalMatBuffer; // previous frame's final matrices
    bool m_bFinalMatUpdate;                      // skip compute shader if already updated this frame

    // Next Animation Parameter
    bool m_bChanging;
    double m_curChangeTime;
    double m_changeDuration;
    int m_nextClipIdx;
    bool m_bNextRepeat;
    bool m_bNextReverse;
    float m_nextPlaySpeed;

public:
    virtual void finaltick() override;
    virtual void UpdateData() override;

    void ClearData();

public:
    int FindClipIndex(const wstring& _strClipName);
    void Play(const wstring& _strClipName, bool _bRepeat = true, bool _bReverse = false, float _PlaySpeed = 2.5f, double _ChangeDuration = 0.1);
    void Play(int _ClipIndex, bool _bRepeat = true, bool _bReverse = false, float _PlaySpeed = 2.5f, double _ChangeDuration = 0.1);
    bool IsFinish() const;

    bool IsValid() const { return nullptr != m_skeletalMesh && m_skeletalMesh->IsSkeletalMesh(); };
    bool IsChainging() const { return m_bChanging; }

public:
    AnimatorUpdateMode GetAnimatorUpdateMode() const { return m_updateMode; }
    void SetAnimatorUpdateMode(AnimatorUpdateMode _Mode) { m_updateMode = _Mode; }

    Ptr<Mesh> GetSkeletalMesh() const { return m_skeletalMesh; }
    void SetSkeletalMesh(Ptr<Mesh> _SkeletalMesh);

    int GetCurClipIdx() const { return m_curClipIdx; }
    void SetCurClipIdx(int _Idx) { m_curClipIdx = _Idx; }

    const vector<double>& GetClipTime() const { return m_vecClipUpdateTime; }

    bool IsPlaying() const { return m_bPlay; }
    void SetPlay(bool _bPlay) { m_bPlay = _bPlay; }

    bool IsRepeat() const { return m_bRepeat; }
    void SetRepeat(bool _bRepeat) { m_bRepeat = _bRepeat; }

    bool IsReverse() const { return m_bReverse; }
    void SetReverse(bool _bReverse) { m_bReverse = _bReverse; }

    float GetPlaySpeed() const { return m_playSpeed; }
    void SetPlaySpeed(float _Speed) { m_playSpeed = _Speed; }

    double GetFrameRate() const { return m_frameRate; }

    // global frame index across all clips
    int GetCurFrameIdx() const { return m_frameIdx; }
    void SetFrameIdx(int _FrameIdx);

    // frame index within the current clip
    int GetClipFrameIndex();
    void SetClipFrameIndex(int _FrameIdx);
    float GetClipPlayRatio();

    float GetClipPlayTime();

    const vector<Matrix>& GetBoneTransformMat() const { return m_boneTransformMat; }
    const Matrix& GetBoneTransformMat(UINT _Idx) const { return m_boneTransformMat[_Idx]; }

    StructuredBuffer* GetFinalBoneMatBuffer() const { return m_boneFinalMatBuffer; }
    StructuredBuffer* GetPrevFinalBoneMatBuffer() const { return m_prevBoneFinalMatBuffer; }
    UINT GetBoneCount() const;

private:
    void CheckBoneMatBuffer();

public:
    virtual UINT SaveToLevelFile(FILE* _File) override;
    virtual UINT LoadFromLevelFile(FILE* _File) override;

    CLONE(Animator);

public:
    Animator();
    Animator(const Animator& _origin);
    virtual ~Animator();
};
} // namespace forest
