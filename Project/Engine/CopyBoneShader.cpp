#include "pch.h"
#include "CopyBoneShader.h"


namespace forest
{
CopyBoneShader::CopyBoneShader()
    : ComputeShader(256, 1, 1)
    , m_srcBuffer(nullptr)
    , m_destBuffer(nullptr)
{
    Create(L"shader/copybone.hlsl", "CS_CopyBoneMatrix");
}

CopyBoneShader::~CopyBoneShader()
{
}

int CopyBoneShader::UpdateData()
{
    // bind structured buffers to CS register slots
    m_srcBuffer->UpdateData_CS_SRV(34); // t34
    m_destBuffer->UpdateData_CS_UAV(0); // u0

    return S_OK;
}

void CopyBoneShader::UpdateGroupCount()
{
    int iBoneCount = m_const.arrInt[0];

    UINT GroupX = iBoneCount / m_threadX + 1;
    UINT GroupY = 1;
    UINT GroupZ = 1;

    SetGroup(GroupX, GroupY, GroupZ);
}

void CopyBoneShader::Clear()
{
    m_srcBuffer->Clear_CS_SRV();
    m_destBuffer->Clear_CS_UAV();
}

} // namespace forest
