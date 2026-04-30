#include "pch.h"
#include "SetColorShader.h"


namespace forest
{
SetColorShader::SetColorShader()
    : ComputeShader(32, 32, 1)
{
    Create(L"shader/setcolor.hlsl", "CS_SetColor");
}

SetColorShader::~SetColorShader()
{
}

int SetColorShader::UpdateData()
{
    if (nullptr == m_targetTex)
        return E_FAIL;

    m_const.arrInt[0] = m_targetTex->GetWidth();
    m_const.arrInt[1] = m_targetTex->GetHeight();
    m_const.arrVec4[0] = m_color;

    // bind target texture as UAV at u0
    if (FAILED(m_targetTex->UpdateData_CS_UAV(0)))
    {
        return E_FAIL;
    }

    return S_OK;
}

void SetColorShader::UpdateGroupCount()
{
    UINT width = m_targetTex->GetWidth();
    UINT height = m_targetTex->GetHeight();

    SetGroupX(1 + width / m_threadX);
    SetGroupY(1 + height / m_threadY);
    SetGroupZ(1);
}

void SetColorShader::Clear()
{
    m_targetTex->Clear_CS_UAV();
}

} // namespace forest
