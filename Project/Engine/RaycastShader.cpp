#include "pch.h"
#include "RaycastShader.h"

#include "ConstBuffer.h"
#include "StructuredBuffer.h"
#include "Texture.h"


namespace forest
{
RaycastShader::RaycastShader()
    : ComputeShader(32, 32, 1)
    , m_pHeightMap(nullptr)
    , m_iXFace(0)
    , m_iZFace(0)
    , m_ray{}
    , m_pOutput(nullptr)
{
    Create(L"shader/raycast.hlsl", "CS_Raycast");
}

RaycastShader::~RaycastShader()
{
}

int RaycastShader::UpdateData()
{
    if (nullptr == m_pOutput)
        return E_FAIL;

    m_const.arrInt[0] = m_iXFace;
    m_const.arrInt[1] = m_iZFace;

    m_const.arrVec4[0] = m_ray.vStart;
    m_const.arrVec4[1] = m_ray.vDir;

    // height map (t0)
    m_pHeightMap->UpdateData_CS_SRV(0);

    // hit-result output buffer (u0)
    m_pOutput->UpdateData_CS_UAV(0);

    return S_OK;
}

void RaycastShader::UpdateGroupCount()
{
    UINT GroupX = ((m_iXFace * 2) / m_threadX) + 1;
    UINT GroupY = (m_iZFace / m_threadY) + 1;
    UINT GroupZ = 1;

    SetGroup(GroupX, GroupY, GroupZ);
}

void RaycastShader::Clear()
{
    m_pHeightMap->Clear_CS_SRV();
    m_pOutput->Clear_CS_UAV();
}
} // namespace forest
