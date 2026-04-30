#pragma once
#include "ComputeShader.h"


namespace forest
{
class AnimationUpdateShader : public ComputeShader
{
private:
    StructuredBuffer* m_pFrameDataBuffer; // t32
    StructuredBuffer* m_pOffsetMatBuffer; // t33

    StructuredBuffer* m_pBoneTransformMatBuffer; // u0
    StructuredBuffer* m_pFinalMatBuffer;         // u1
    StructuredBuffer* m_pPrevFinalMatBuffer;     // u2

public:
    // g_int_0 : BonCount, g_int_1 : Frame Index
    void SetBoneCount(int _iBoneCount) { m_const.arrInt[0] = _iBoneCount; }
    void SetFrameIndex(int _iFrameIdx) { m_const.arrInt[1] = _iFrameIdx; }
    void SetNextFrameIdx(int _iFrameIdx) { m_const.arrInt[2] = _iFrameIdx; }
    void SetFrameRatio(float _fFrameRatio) { m_const.arrFloat[0] = _fFrameRatio; }

    void SetFrameDataBuffer(StructuredBuffer* _buffer) { m_pFrameDataBuffer = _buffer; }
    void SetOffsetMatBuffer(StructuredBuffer* _buffer) { m_pOffsetMatBuffer = _buffer; }
    void SetBoneTransformMatBuffer(StructuredBuffer* _buffer) { m_pBoneTransformMatBuffer = _buffer; }
    void SetFinalMatBuffer(StructuredBuffer* _buffer) { m_pFinalMatBuffer = _buffer; }
    void SetPrevFinalMatBuffer(StructuredBuffer* _buffer) { m_pPrevFinalMatBuffer = _buffer; }

public:
    virtual int UpdateData() override;
    virtual void UpdateGroupCount() override;
    virtual void Clear() override;

public:
    AnimationUpdateShader();
    virtual ~AnimationUpdateShader();
};

} // namespace forest
