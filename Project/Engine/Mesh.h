#pragma once
#include "Asset.h"

#include "FBXLoader.h"


namespace forest
{
class StructuredBuffer;

struct tIndexInfo
{
    ComPtr<ID3D11Buffer> pIB;
    D3D11_BUFFER_DESC tIBDesc;
    UINT iIdxCount;
    void* pIdxSysMem;
    wstring IBName;
};

class Mesh : public Asset
{
private:
    ComPtr<ID3D11Buffer> m_vB;
    D3D11_BUFFER_DESC m_vBDesc;
    UINT m_vtxCount;
    void* m_vtxSysMem;

    // One vertex buffer paired with multiple index buffers (one per subset)
    vector<tIndexInfo> m_vecIdxInfo;

    // Animation data
    vector<tMTAnimClip> m_vecAnimClip;
    vector<tMTBone> m_vecBones;
    vector<tBoneSocket*> vecBoneSocket; // All bone sockets attached to bones

    StructuredBuffer* m_pBoneFrameData; // Per-bone keyframe TRS, sized by total frame count
    StructuredBuffer* m_pBoneOffset;    // Per-bone offset matrix (single row per bone)

private:
    void UpdateData(UINT _iSubset);
    void UpdateData_Inst(UINT _iSubset);

public:
    UINT GetVtxCount() const { return m_vtxCount; }
    Vtx* GetVtxSysMem() const { return (Vtx*)m_vtxSysMem; }
    UINT GetSubsetCount() const { return (UINT)m_vecIdxInfo.size(); }
    wstring GetIBName(UINT _Idx) const { return m_vecIdxInfo[_Idx].IBName; }

public:
    bool IsSkeletalMesh() const { return !m_vecBones.empty(); }

    const vector<tMTAnimClip>* GetAnimClip() const { return &m_vecAnimClip; }
    bool IsAnimMesh() const { return !m_vecAnimClip.empty(); }

    const vector<tMTBone>* GetBones() const { return &m_vecBones; }
    UINT GetBoneCount() const { return (UINT)m_vecBones.size(); }

    void AddBoneSocket(int _BoneIndex, tBoneSocket* _BoneSocket);
    void RemoveBoneSocket(int _BoneIndex, tBoneSocket* _BoneSocket);

    const vector<tBoneSocket*>& GetvecBoneSocket() const { return vecBoneSocket; }
    tBoneSocket* GetBoneSocket(const wstring& _SocketName);

    StructuredBuffer* GetBoneFrameDataBuffer() const { return m_pBoneFrameData; } // Per-bone keyframe TRS buffer
    StructuredBuffer* GetBoneOffsetBuffer() const { return m_pBoneOffset; }       // Per-bone offset matrix buffer

public:
    static Mesh* CreateFromContainer(FBXLoader& _loader);
    int Create(std::span<const Vtx> _Vtx, std::span<const UINT> _Idx);

    void render(UINT _iSubset);
    void render_draw(UINT _iSubset);
    void render_IndexedInstanced(UINT _InstanceCount);
    void render_instancing(UINT _iSubset);

public:
    virtual int Save(const wstring& _strRelativePath) override;
    virtual int Load(const wstring& _strFilePath) override;

    CLONE_DISABLE(Mesh);

public:
    Mesh(bool _bEngineAsset = false);
    virtual ~Mesh();

    friend class TaskMgr;
};

} // namespace forest
