#include "pch.h"
#include "WeightMapShader.h"


namespace forest
{
WeightMapShader::WeightMapShader()
    : ComputeShader(32, 32, 1)
    , m_weightMap(nullptr)
    , m_raycastInfo(nullptr)
    , m_brushIdx(0)
    , m_weightIdx(0)
    , m_width(0)
    , m_height(0)
{
    Create(L"shader/weightmap.hlsl", "CS_WeightMap");
}

WeightMapShader::~WeightMapShader()
{
}

int WeightMapShader::UpdateData()
{
    if (!m_weightMap || !m_brushArrTex.Get() || !m_raycastInfo)
        return E_FAIL;

    m_const.arrInt[0] = (int)m_width;
    m_const.arrInt[1] = (int)m_height;
    m_const.arrInt[2] = m_brushIdx;
    m_const.arrInt[3] = m_weightIdx;
    m_const.arrVec2[0] = m_brushScale;

    m_weightMap->UpdateData_CS_UAV(0);
    m_brushArrTex->UpdateData_CS_SRV(0);
    m_raycastInfo->UpdateData_CS_SRV(16);

    return S_OK;
}

void WeightMapShader::UpdateGroupCount()
{
    UINT GroupX = (m_width / m_threadX) + 1;
    UINT GroupY = (m_height / m_threadY) + 1;
    UINT GroupZ = 1;

    SetGroup(GroupX, GroupY, GroupZ);
}

void WeightMapShader::Clear()
{
    if (nullptr != m_weightMap)
    {
        m_weightMap->Clear_CS_UAV();
        m_weightMap = nullptr;
    }

    if (nullptr != m_brushArrTex)
    {
        m_brushArrTex->Clear_CS_SRV();
        m_brushArrTex = nullptr;
    }

    if (nullptr != m_raycastInfo)
    {
        m_raycastInfo->Clear_CS_SRV();
        m_raycastInfo = nullptr;
    }
}

} // namespace forest
