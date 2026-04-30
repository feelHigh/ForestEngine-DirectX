#pragma once
#include "ComputeShader.h"


namespace forest
{
class CopyBoneShader : public ComputeShader
{
private:
    StructuredBuffer* m_srcBuffer;
    StructuredBuffer* m_destBuffer;

public:
    // g_int_0 : BonCount
    void SetBoneCount(UINT _iBoneCount) { m_const.arrInt[0] = _iBoneCount; }

    // g_int_1 : RowIndex
    void SetRowIndex(UINT _iRowIdx) { m_const.arrInt[1] = _iRowIdx; }

    void SetSourceBuffer(StructuredBuffer* _pBuffer) { m_srcBuffer = _pBuffer; }
    void SetDestBuffer(StructuredBuffer* _pBuffer) { m_destBuffer = _pBuffer; }

public:
    virtual int UpdateData() override;
    virtual void UpdateGroupCount() override;
    virtual void Clear() override;

public:
    CopyBoneShader();
    virtual ~CopyBoneShader();
};

} // namespace forest
