#include "pch.h"
#include "HeightMapShader.h"

#include "ConstBuffer.h"
#include "StructuredBuffer.h"
#include "Texture.h"


namespace forest
{
HeightMapShader::HeightMapShader()
    : ComputeShader(32, 32, 1)
    , m_pHeightMap(nullptr)
    , m_pBrushTex(nullptr)
    , m_vScale(Vec2())
    , m_strength(0.f)
    , m_iBrushIdx(0)
    , m_pInput(nullptr)
{
    Create(L"shader/heightmap.hlsl", "CS_HeightMap");
}

HeightMapShader::~HeightMapShader()
{
}

int HeightMapShader::UpdateData()
{
    if (nullptr == m_pHeightMap || nullptr == m_pBrushTex)
        return E_FAIL;

    m_const.arrInt[0] = (int)m_pHeightMap->GetWidth();
    m_const.arrInt[1] = (int)m_pHeightMap->GetHeight();
    m_const.arrInt[2] = m_iBrushIdx;
    m_const.arrFloat[0] = m_strength;
    m_const.arrVec2[0] = m_vScale;

    // height map (u0)
    m_pHeightMap->UpdateData_CS_UAV(0);

    // brush texture (t0)
    m_pBrushTex->UpdateData_CS_SRV(0);

    // optional terrain pick result from raycast CS (t16)
    if (nullptr != m_pInput)
    {
        m_pInput->UpdateData_CS_SRV(16);
    }

    return S_OK;
}

void HeightMapShader::UpdateGroupCount()
{
    // dispatch one group per heightmap tile
    UINT GroupX = ((UINT)m_pHeightMap->GetWidth() / m_threadX) + 1;
    UINT GroupY = ((UINT)m_pHeightMap->GetHeight() / m_threadY) + 1;
    UINT GroupZ = 1;

    SetGroup(GroupX, GroupY, GroupZ);
}

void HeightMapShader::Clear()
{
    if (nullptr != m_pHeightMap)
    {
        m_pHeightMap->Clear_CS_UAV();
        m_pHeightMap = nullptr;
    }

    if (nullptr != m_pBrushTex)
    {
        m_pBrushTex->Clear_CS_SRV();
        m_pBrushTex = nullptr;
    }

    if (nullptr != m_pInput)
    {
        m_pInput->Clear_CS_SRV();
        m_pInput = nullptr;
    }
}
} // namespace forest
