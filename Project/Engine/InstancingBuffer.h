#pragma once

#include "StructuredBuffer.h"
#include "Texture.h"
#include "CopyBoneShader.h"


namespace forest
{
class InstancingBuffer : public Singleton<InstancingBuffer>
{
private:
    ComPtr<ID3D11Buffer> m_instancingBuffer;
    UINT m_maxCount;
    vector<tInstancingData> m_vecData;

    // Anim3D buffers
    vector<StructuredBuffer*> m_vecBoneMat;
    vector<StructuredBuffer*> m_vecPrevBoneMat;
    StructuredBuffer* m_boneBuffer;
    StructuredBuffer* m_prevBoneBuffer;

    Ptr<CopyBoneShader> m_copyShader;

public:
    void init();
    void Clear()
    {
        m_vecData.clear();
        m_vecBoneMat.clear();
        m_vecPrevBoneMat.clear();
    }
    void AddInstancingData(tInstancingData& _tData) { m_vecData.push_back(_tData); }

    UINT GetInstanceCount() const { return (UINT)m_vecData.size(); }
    ComPtr<ID3D11Buffer> GetBuffer() const { return m_instancingBuffer; }
    void SetData();

    void AddInstancingBoneMat(StructuredBuffer* _pBuffer, StructuredBuffer* _pPrevBuffer);
    StructuredBuffer* GetBoneBuffer() const { return m_boneBuffer; }
    StructuredBuffer* GetPrevBoneBuffer() const { return m_prevBoneBuffer; }

private:
    void Resize(UINT _iCount);

public:
    InstancingBuffer();
    virtual ~InstancingBuffer();
};

} // namespace forest
