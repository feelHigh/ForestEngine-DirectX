#include "pch.h"

#include "Animator.h"

#include "TimeMgr.h"
#include "MeshRender.h"
#include "StructuredBuffer.h"
#include "AssetMgr.h"
#include "AnimationUpdateShader.h"
#include "KeyMgr.h"


namespace forest
{
Animator::Animator()
    : Component(COMPONENT_TYPE::ANIMATOR)
    , m_updateMode(AnimatorUpdateMode::Normal)
    , m_skeletalMesh(nullptr)
    , m_mapClip{}
    , m_curClipIdx(0)
    , m_vecClipUpdateTime{}
    , m_bPlay(true)
    , m_bRepeat(true)
    , m_bReverse(false)
    , m_playSpeed(1.f)
    , m_frameRate(30)
    , m_curTime(0.)
    , m_frameIdx(0)
    , m_nextFrameIdx(0)
    , m_ratio(0.f)
    , m_boneTransformMat{}
    , m_boneTransformMatBuffer(nullptr)
    , m_boneFinalMatBuffer(nullptr)
    , m_prevBoneFinalMatBuffer(nullptr)
    , m_bFinalMatUpdate(false)
    , m_bChanging(false)
    , m_curChangeTime(0.)
    , m_changeDuration(0.)
    , m_nextClipIdx(-1)
    , m_bNextRepeat(true)
    , m_bNextReverse(false)
    , m_nextPlaySpeed(1.f)
{
    m_boneTransformMatBuffer = new StructuredBuffer;
    m_boneFinalMatBuffer = new StructuredBuffer;
    m_prevBoneFinalMatBuffer = new StructuredBuffer;
}

Animator::Animator(const Animator& _origin)
    : Component(_origin)
    , m_updateMode(_origin.m_updateMode)
    , m_skeletalMesh(_origin.m_skeletalMesh)
    , m_mapClip(_origin.m_mapClip)
    , m_curClipIdx(_origin.m_curClipIdx)
    , m_vecClipUpdateTime(_origin.m_vecClipUpdateTime)
    , m_bPlay(_origin.m_bPlay)
    , m_bRepeat(_origin.m_bRepeat)
    , m_bReverse(_origin.m_bReverse)
    , m_playSpeed(_origin.m_playSpeed)
    , m_frameRate(_origin.m_frameRate)
    , m_curTime(_origin.m_curTime)
    , m_frameIdx(_origin.m_frameIdx)
    , m_nextFrameIdx(_origin.m_nextFrameIdx)
    , m_ratio(_origin.m_ratio)
    , m_boneTransformMat(_origin.m_boneTransformMat)
    , m_boneTransformMatBuffer(nullptr)
    , m_boneFinalMatBuffer(nullptr)
    , m_prevBoneFinalMatBuffer(nullptr)
    , m_bFinalMatUpdate(false)
    , m_bChanging(_origin.m_bChanging)
    , m_curChangeTime(_origin.m_curChangeTime)
    , m_changeDuration(_origin.m_changeDuration)
    , m_nextClipIdx(_origin.m_nextClipIdx)
    , m_bNextRepeat(_origin.m_bNextRepeat)
    , m_bNextReverse(_origin.m_bNextReverse)
    , m_nextPlaySpeed(_origin.m_nextPlaySpeed)
{
    m_boneTransformMatBuffer = new StructuredBuffer;
    m_boneFinalMatBuffer = new StructuredBuffer;
    m_prevBoneFinalMatBuffer = new StructuredBuffer;
}

Animator::~Animator()
{
    if (nullptr != m_boneTransformMatBuffer)
    {
        delete m_boneTransformMatBuffer;
        m_boneTransformMatBuffer = nullptr;
    }

    if (nullptr != m_boneFinalMatBuffer)
    {
        delete m_boneFinalMatBuffer;
        m_boneFinalMatBuffer = nullptr;
    }

    if (nullptr != m_prevBoneFinalMatBuffer)
    {
        delete m_prevBoneFinalMatBuffer;
        m_prevBoneFinalMatBuffer = nullptr;
    }

    // release bone sockets referenced by child objects
    if (IsValid())
    {
        GetOwner()->DetachBoneSockets();
    }
}

void Animator::finaltick()
{
    if (!IsValid())
        return;

    float DeltaTime = m_updateMode == AnimatorUpdateMode::Normal ? DT : DT_ENGINE;

    // crossfading to next clip
    if (m_bChanging)
    {
        if (m_bPlay)
        {
            m_curChangeTime += DeltaTime * m_playSpeed;
        }

        m_ratio = float(m_curChangeTime / m_changeDuration);

        if (m_curChangeTime >= m_changeDuration)
        {
            // commit next-clip playback settings
            m_bRepeat = m_bNextRepeat;
            m_bReverse = m_bNextReverse;
            m_playSpeed = m_nextPlaySpeed;

            SetCurClipIdx(m_nextClipIdx);

            if (m_bReverse)
            {
                m_vecClipUpdateTime[m_curClipIdx] = m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).dTimeLength; // start from end
            }
            else
            {
                m_vecClipUpdateTime[m_curClipIdx] = 0.f; // start from beginning
            }

            // reset
            m_bChanging = false;
            m_curChangeTime = 0.;
            m_changeDuration = 0.;
            m_nextClipIdx = -1;
            m_bNextRepeat = true;
            m_bNextReverse = false;
            m_nextPlaySpeed = 1.f;

            // apply this frame's animation state
            m_frameIdx = m_nextFrameIdx;
            m_nextFrameIdx = m_nextFrameIdx;
            m_ratio = 0.;
        }
    }
    else
    {
        // advance current clip time
        if (m_bPlay)
        {
            // reverse
            if (m_bReverse)
            {
                m_vecClipUpdateTime[m_curClipIdx] -= DeltaTime * m_playSpeed;

                if (m_vecClipUpdateTime[m_curClipIdx] <= 0.f)
                {
                    // loop
                    if (m_bRepeat)
                    {
                        m_vecClipUpdateTime[m_curClipIdx] = m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).dTimeLength;
                    }
                    else
                    {
                        m_vecClipUpdateTime[m_curClipIdx] = 0.f;
                    }
                }
            }
            // forward
            else
            {
                m_vecClipUpdateTime[m_curClipIdx] += DeltaTime * m_playSpeed;

                if (m_vecClipUpdateTime[m_curClipIdx] >= m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).dTimeLength)
                {
                    // loop
                    if (m_bRepeat)
                    {
                        m_vecClipUpdateTime[m_curClipIdx] = 0.f;
                    }
                    else
                    {
                        m_vecClipUpdateTime[m_curClipIdx] = m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).dTimeLength;
                    }
                }
            }
        }

        m_curTime = m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).dStartTime + m_vecClipUpdateTime[m_curClipIdx];

        // compute current frame index
        double dFrameIdx = m_curTime * m_frameRate;
        m_frameIdx = (int)dFrameIdx;

        if (m_bReverse)
        {
            if (m_frameIdx <= m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).iStartFrame)
            {
                m_nextFrameIdx = m_frameIdx; // stay if at clip end
            }
            else
            {
                m_nextFrameIdx = m_frameIdx - 1;
            }

            // inter-frame blend ratio
            m_ratio = 1.f - (float)(dFrameIdx - (double)m_frameIdx);
        }
        else
        {
            if (m_frameIdx >= m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).iEndFrame)
            {
                m_nextFrameIdx = m_frameIdx; // stay if at clip end
            }
            else
            {
                m_nextFrameIdx = m_frameIdx + 1;
            }

            // inter-frame blend ratio
            m_ratio = (float)(dFrameIdx - (double)m_frameIdx);
        }
    }

    // compute shader will run on demand in UpdateData
    m_bFinalMatUpdate = false;
}

void Animator::UpdateData()
{
    if (!IsValid())
        return;

    if (!m_bFinalMatUpdate)
    {
        // Animation Update Compute Shader
        static AnimationUpdateShader* pUpdateShader =
            (AnimationUpdateShader*)AssetMgr::GetInst()->FindAsset<ComputeShader>(L"AnimationUpdateCS").Get();

        // Bone Data Check
        CheckBoneMatBuffer();

        UINT BoneCount = m_skeletalMesh->GetBoneCount();
        pUpdateShader->SetBoneCount(BoneCount);
        pUpdateShader->SetFrameIndex(m_frameIdx);
        pUpdateShader->SetNextFrameIdx(m_nextFrameIdx);
        pUpdateShader->SetFrameRatio(m_ratio);

        pUpdateShader->SetFrameDataBuffer(m_skeletalMesh->GetBoneFrameDataBuffer());
        pUpdateShader->SetOffsetMatBuffer(m_skeletalMesh->GetBoneOffsetBuffer());
        pUpdateShader->SetBoneTransformMatBuffer(m_boneTransformMatBuffer);
        pUpdateShader->SetFinalMatBuffer(m_boneFinalMatBuffer);
        pUpdateShader->SetPrevFinalMatBuffer(m_prevBoneFinalMatBuffer);

        pUpdateShader->Execute();

        // copy out bone transform matrices
        m_boneTransformMatBuffer->GetData(m_boneTransformMat.data(), BoneCount);

        // build bone socket matrices
        vector<tBoneSocket*>& vecBoneSocket = const_cast<vector<tBoneSocket*>&>(m_skeletalMesh->GetvecBoneSocket());
        for (tBoneSocket* pBoneSocket : vecBoneSocket)
        {
            Matrix matScale = XMMatrixScaling(pBoneSocket->RelativeScale.x, pBoneSocket->RelativeScale.y, pBoneSocket->RelativeScale.z);

            Matrix matRotX = XMMatrixRotationX(pBoneSocket->RelativeRotation.x);
            Matrix matRotY = XMMatrixRotationY(pBoneSocket->RelativeRotation.y);
            Matrix matRotZ = XMMatrixRotationZ(pBoneSocket->RelativeRotation.z);

            Matrix matTranslation =
                XMMatrixTranslation(pBoneSocket->RelativePosition.x, pBoneSocket->RelativePosition.y, pBoneSocket->RelativePosition.z);

            pBoneSocket->matSocket = matScale * matRotX * matRotY * matRotZ * matTranslation;
        }

        m_bFinalMatUpdate = true;
    }

    // bind final-matrix structured buffers to registers
    m_boneFinalMatBuffer->UpdateData(31);
    m_prevBoneFinalMatBuffer->UpdateData(35);
}

void Animator::SetSkeletalMesh(Ptr<Mesh> _SkeletalMesh)
{
    // Reset
    m_skeletalMesh = nullptr;
    m_mapClip.clear();
    m_nextClipIdx = m_curClipIdx = 0;
    m_vecClipUpdateTime.clear();
    m_bPlay = true;
    m_bNextRepeat = m_bRepeat = true;
    m_bNextReverse = m_bReverse = false;
    m_nextPlaySpeed = m_playSpeed = 1.f;
    m_frameRate = 30;
    m_curTime = 0.;
    m_frameIdx = 0;
    m_nextFrameIdx = 0;
    m_ratio = 0.;
    m_bFinalMatUpdate = false;
    m_bChanging = false;
    m_curChangeTime = 0.f;
    m_changeDuration = 0.f;

    if (nullptr == _SkeletalMesh)
    {
        return;
    }

    m_skeletalMesh = _SkeletalMesh;

    const vector<tMTAnimClip>* vecAnimClip = m_skeletalMesh->GetAnimClip();
    for (int i = 0; i < (int)vecAnimClip->size(); ++i)
    {
        const tMTAnimClip& Clip = vecAnimClip->at(i);
        const auto& iter = m_mapClip.insert(make_pair(Clip.strAnimName, i));
        assert(!(iter.first == m_mapClip.end())); // duplicate clip key
    }

    m_vecClipUpdateTime.resize(vecAnimClip->size());

    if (!vecAnimClip->empty())
    {
        m_frameRate = FbxTime::GetFrameRate(vecAnimClip->back().eMode);
    }

    CheckBoneMatBuffer();
}

void Animator::SetFrameIdx(int _FrameIdx)
{
    double CurFrameTime = (_FrameIdx / m_frameRate) - m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).dStartTime;
    m_vecClipUpdateTime[m_curClipIdx] = std::clamp(CurFrameTime, 0., m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).dTimeLength);
}

UINT Animator::GetBoneCount() const
{
    if (nullptr == m_skeletalMesh)
        return 0;

    return m_skeletalMesh->GetBoneCount();
}

void Animator::ClearData()
{
    m_boneFinalMatBuffer->Clear(31);
    m_prevBoneFinalMatBuffer->Clear(35);

    UINT iMtrlCount = GetMeshRender()->GetMtrlCount();
    Ptr<Material> pMtrl = nullptr;
    for (UINT i = 0; i < iMtrlCount; ++i)
    {
        pMtrl = GetMeshRender()->GetMaterial(i);
        if (nullptr == pMtrl)
            continue;

        pMtrl->SetAnim3D(false);
        pMtrl->SetBoneCount(0);
    }
}

int Animator::FindClipIndex(const wstring& _strClipName)
{
    map<wstring, int>::iterator iter = m_mapClip.find(_strClipName);
    if (iter == m_mapClip.end())
        return -1; // no clip for the given key

    return iter->second;
}

void Animator::Play(const wstring& _strClipName, bool _bRepeat, bool _bReverse, float _PlaySpeed, double _ChangeDuration)
{
    Play(FindClipIndex(_strClipName), _bRepeat, _bReverse, _PlaySpeed, _ChangeDuration);
}

void Animator::Play(int _ClipIndex, bool _bRepeat, bool _bReverse, float _PlaySpeed, double _ChangeDuration)
{
    if (-1 == _ClipIndex || nullptr == m_skeletalMesh || m_vecClipUpdateTime.empty())
        return;

    // duration 0 = snap, no crossfade
    if (_ChangeDuration <= 0.)
    {
        // commit playback settings immediately
        m_bRepeat = _bRepeat;
        m_bReverse = _bReverse;
        m_playSpeed = _PlaySpeed;

        SetCurClipIdx(_ClipIndex);

        // reset
        m_bChanging = false;
        m_curChangeTime = 0.;
        m_changeDuration = 0.;
        m_nextClipIdx = -1;
        m_bNextRepeat = true;
        m_bNextReverse = false;
        m_nextPlaySpeed = 1.f;

        // apply this frame's animation state
        if (m_bReverse)
        {
            m_vecClipUpdateTime[m_curClipIdx] = m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).dTimeLength; // start from end
            m_nextFrameIdx = m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).iEndFrame;
        }
        else
        {
            m_vecClipUpdateTime[m_curClipIdx] = 0.f; // start from beginning
            m_nextFrameIdx = m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).iStartFrame;
        }

        m_frameIdx = m_nextFrameIdx;
        m_nextFrameIdx = m_nextFrameIdx;
        m_ratio = 0.;

        return;
    }

    m_bChanging = true;
    m_curChangeTime = 0.;
    m_changeDuration = _ChangeDuration;
    m_nextClipIdx = _ClipIndex;
    m_bNextRepeat = _bRepeat;
    m_bNextReverse = _bReverse;
    m_nextPlaySpeed = _PlaySpeed;

    // reverse
    if (m_bNextReverse)
    {
        m_nextFrameIdx = m_skeletalMesh->GetAnimClip()->at(m_nextClipIdx).iEndFrame;
    }
    // forward
    else
    {
        m_nextFrameIdx = m_skeletalMesh->GetAnimClip()->at(m_nextClipIdx).iStartFrame;
    }
}

bool Animator::IsFinish() const
{
    // never "finished" while crossfading
    if (m_bChanging)
        return false;

    // reverse: finished when ClipUpdateTime approaches 0
    if (m_bReverse)
    {
        return 1e-3 > m_vecClipUpdateTime[m_curClipIdx];
    }

    // forward: finished when ClipUpdateTime approaches TimeLength
    return 1e-3 > abs(m_vecClipUpdateTime[m_curClipIdx] - m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).dTimeLength);
}

int Animator::GetClipFrameIndex()
{
    return max(m_frameIdx - m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).iStartFrame, 0);
}

void Animator::SetClipFrameIndex(int _FrameIdx)
{
    SetFrameIdx(m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).iStartFrame + _FrameIdx);
}

float Animator::GetClipPlayTime()
{
    return (float)m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).dTimeLength;
}

float Animator::GetClipPlayRatio()
{
    int Len = m_skeletalMesh->GetAnimClip()->at(m_curClipIdx).iFrameLength;
    return GetClipFrameIndex() / (float)Len;
}

void Animator::CheckBoneMatBuffer()
{
    if (!IsValid())
        return;

    UINT iBoneCount = m_skeletalMesh->GetBoneCount();
    if (m_boneTransformMatBuffer->GetElementCount() != iBoneCount)
    {
        m_boneTransformMatBuffer->Create(sizeof(Matrix), iBoneCount, SB_TYPE::READ_WRITE, true, nullptr);
        m_boneTransformMat.clear();
        m_boneTransformMat.resize(iBoneCount);
    }

    if (m_boneFinalMatBuffer->GetElementCount() != iBoneCount)
    {
        m_boneFinalMatBuffer->Create(sizeof(Matrix), iBoneCount, SB_TYPE::READ_WRITE, false, nullptr);
        m_prevBoneFinalMatBuffer->Create(sizeof(Matrix), iBoneCount, SB_TYPE::READ_WRITE, false, nullptr);
    }
}

UINT Animator::SaveToLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fwrite(&m_updateMode, sizeof(AnimatorUpdateMode), 1, _File);
    MemoryByte += SaveAssetRef(m_skeletalMesh, _File);

    fwrite(&m_bPlay, 1, sizeof(bool), _File);
    fwrite(&m_bRepeat, 1, sizeof(bool), _File);
    fwrite(&m_bReverse, 1, sizeof(bool), _File);
    fwrite(&m_playSpeed, 1, sizeof(float), _File);
    fwrite(&m_curClipIdx, 1, sizeof(int), _File);

    MemoryByte += sizeof(AnimatorUpdateMode);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(int);

    return MemoryByte;
}

UINT Animator::LoadFromLevelFile(FILE* _File)
{
    UINT MemoryByte = 0;

    fread(&m_updateMode, sizeof(AnimatorUpdateMode), 1, _File);
    MemoryByte += LoadAssetRef(m_skeletalMesh, _File);
    SetSkeletalMesh(m_skeletalMesh);

    fread(&m_bPlay, 1, sizeof(bool), _File);
    fread(&m_bRepeat, 1, sizeof(bool), _File);
    fread(&m_bReverse, 1, sizeof(bool), _File);
    fread(&m_playSpeed, 1, sizeof(float), _File);
    fread(&m_curClipIdx, 1, sizeof(int), _File);

    MemoryByte += sizeof(AnimatorUpdateMode);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(bool);
    MemoryByte += sizeof(float);
    MemoryByte += sizeof(int);

    Play(m_curClipIdx, m_bRepeat, m_bReverse, m_playSpeed, 0.);

    return MemoryByte;
}
} // namespace forest
