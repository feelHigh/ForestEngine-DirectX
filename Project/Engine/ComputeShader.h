#pragma once
#include "Shader.h"

#include "StructuredBuffer.h"
#include "Texture.h"


namespace forest
{
class ComputeShader : public Shader
{
private:
    ComPtr<ID3DBlob> m_cSBlob;
    ComPtr<ID3D11ComputeShader> m_cS;

    // dispatch group counts
    UINT m_groupX;
    UINT m_groupY;
    UINT m_groupZ;

protected:
    // threads per group (numthreads in HLSL)
    const UINT m_threadX;
    const UINT m_threadY;
    const UINT m_threadZ;

    tMtrlConst m_const;

public:
    int Create(const wstring& _strRelativePath, const string& _strFuncName);

public:
    void Execute();

protected:
    UINT GetGroupX() const { return m_groupX; }
    UINT GetGroupY() const { return m_groupY; }
    UINT GetGroupZ() const { return m_groupZ; }

    void SetGroupX(UINT _Group) { m_groupX = _Group; }
    void SetGroupY(UINT _Group) { m_groupY = _Group; }
    void SetGroupZ(UINT _Group) { m_groupZ = _Group; }

    void SetGroup(UINT _X, UINT _Y, UINT _Z)
    {
        m_groupX = _X;
        m_groupY = _Y;
        m_groupZ = _Z;
    }

private:
    virtual int UpdateData() = 0;
    virtual void UpdateGroupCount() = 0;
    virtual void Clear() = 0;

public:
    ComputeShader(UINT _ThreadX, UINT _ThreadY, UINT _ThreadZ);
    virtual ~ComputeShader();
};

} // namespace forest
