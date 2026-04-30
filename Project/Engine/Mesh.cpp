#include "pch.h"
#include "Mesh.h"

#include "AssetMgr.h"
#include "LevelMgr.h"

#include "Level.h"
#include "Layer.h"

#include "Device.h"
#include "InstancingBuffer.h"

#include "Texture.h"


namespace forest
{
Mesh::Mesh(bool _bEngineAsset)
    : Asset(ASSET_TYPE::MESH, _bEngineAsset)
    , m_vB{}
    , m_vBDesc{}
    , m_vtxCount(0)
    , m_vtxSysMem(nullptr)
    , m_vecIdxInfo{}
    , m_vecAnimClip{}
    , m_vecBones{}
    , vecBoneSocket{}
    , m_pBoneFrameData(nullptr)
    , m_pBoneOffset(nullptr)
{
}

Mesh::~Mesh()
{
    if (nullptr != m_vtxSysMem)
    {
        delete m_vtxSysMem;
        m_vtxSysMem = nullptr;
    }

    for (size_t i = 0; i < m_vecIdxInfo.size(); ++i)
    {
        if (nullptr != m_vecIdxInfo[i].pIdxSysMem)
        {
            delete m_vecIdxInfo[i].pIdxSysMem;
            m_vecIdxInfo[i].pIdxSysMem = nullptr;
        }
    }

    for (UINT i = 0; i < (UINT)m_vecBones.size(); ++i)
    {
        Delete_Vec(m_vecBones[i].vecBoneSocket);
    }

    if (nullptr != m_pBoneFrameData)
    {
        delete m_pBoneFrameData;
        m_pBoneFrameData = nullptr;
    }

    if (nullptr != m_pBoneOffset)
    {
        delete m_pBoneOffset;
        m_pBoneOffset = nullptr;
    }
}

void Mesh::UpdateData(UINT _iSubset)
{
    ID3D11Buffer* arrBuffer[2] = {m_vB.Get(), nullptr};
    UINT iStride[2] = {sizeof(Vtx), 0};
    UINT iOffset[2] = {0, 0};

    CONTEXT->IASetVertexBuffers(0, 2, arrBuffer, iStride, iOffset);
    CONTEXT->IASetIndexBuffer(m_vecIdxInfo[_iSubset].pIB.Get(), DXGI_FORMAT_R32_UINT, 0);
}

void Mesh::UpdateData_Inst(UINT _iSubset)
{
    if (_iSubset >= m_vecIdxInfo.size())
    {
        return;
    }

    ID3D11Buffer* arrBuffer[2] = {m_vB.Get(), InstancingBuffer::GetInst()->GetBuffer().Get()};
    UINT iStride[2] = {sizeof(Vtx), sizeof(tInstancingData)};
    UINT iOffset[2] = {0, 0};

    CONTEXT->IASetVertexBuffers(0, 2, arrBuffer, iStride, iOffset);
    CONTEXT->IASetIndexBuffer(m_vecIdxInfo[_iSubset].pIB.Get(), DXGI_FORMAT_R32_UINT, 0);
}

void Mesh::AddBoneSocket(int _BoneIndex, tBoneSocket* _BoneSocket)
{
    if (_BoneIndex <= -1 || _BoneIndex >= m_vecBones.size() || nullptr == _BoneSocket)
    {
        return;
    }

    _BoneSocket->BoneIndex = _BoneIndex;
    m_vecBones[_BoneIndex].vecBoneSocket.push_back(_BoneSocket);
    vecBoneSocket.push_back(_BoneSocket);
}

void Mesh::RemoveBoneSocket(int _BoneIndex, tBoneSocket* _BoneSocket)
{
    if (_BoneIndex <= -1 || _BoneIndex >= m_vecBones.size() || nullptr == _BoneSocket)
    {
        return;
    }

    m_vecBones[_BoneIndex].vecBoneSocket.erase(
        remove(m_vecBones[_BoneIndex].vecBoneSocket.begin(), m_vecBones[_BoneIndex].vecBoneSocket.end(), _BoneSocket),
        m_vecBones[_BoneIndex].vecBoneSocket.end());

    vecBoneSocket.erase(remove(vecBoneSocket.begin(), vecBoneSocket.end(), _BoneSocket), vecBoneSocket.end());

    // walk every level object and detach children referencing this BoneSocket
    Level* pCurLevel = LevelMgr::GetInst()->GetCurrentLevel();
    for (UINT i = 0; i < LAYER_MAX; i++)
    {
        const vector<GameObject*>& vecParentObj = pCurLevel->GetLayer(i)->GetParentObjects();

        for (const auto& ParentObj : vecParentObj)
        {
            list<GameObject*> queue;
            queue.push_back(ParentObj);

            while (!queue.empty())
            {
                GameObject* pObject = queue.front();
                queue.pop_front();

                const vector<GameObject*>& vecChildObj = pObject->GetChildObject();

                for (size_t i = 0; i < vecChildObj.size(); ++i)
                {
                    queue.push_back(vecChildObj[i]);
                }

                if (pObject->GetBoneSocket() == _BoneSocket)
                {
                    pObject->SetBoneSocket(nullptr);
                }
            }
        }
    }
}

tBoneSocket* Mesh::GetBoneSocket(const wstring& _SocketName)
{
    for (tBoneSocket* BoneSocket : vecBoneSocket)
    {
        if (_SocketName == BoneSocket->SoketName)
            return BoneSocket;
    }

    return nullptr;
}

Mesh* Mesh::CreateFromContainer(FBXLoader& _loader)
{
    vector<Vtx> vecVtx = {};
    for (int ContainerIndex = 0; ContainerIndex < _loader.GetContainerCount(); ++ContainerIndex)
    {
        const tContainer* container = &_loader.GetContainer(ContainerIndex);

        vector<Vtx> vecVtxContainer = {};
        UINT iVtxCount = (UINT)container->vecPos.size();
        vecVtxContainer.resize(iVtxCount);

        for (UINT i = 0; i < iVtxCount; ++i)
        {
            vecVtxContainer[i].vPos = container->vecPos[i];
            vecVtxContainer[i].vNormal = container->vecNormal[i];
            vecVtxContainer[i].vTangent = container->vecTangent[i];
            vecVtxContainer[i].vBiTangent = container->vecBinormal[i];
            vecVtxContainer[i].vColor = container->vecColor[i];
            vecVtxContainer[i].vUV0 = container->vecUV0[i];
            vecVtxContainer[i].vUV1 = container->vecUV1[i];
            vecVtxContainer[i].vUV2 = container->vecUV2[i];
            vecVtxContainer[i].vUV3 = container->vecUV3[i];
            vecVtxContainer[i].vIndices = container->vecIndices[i];
            vecVtxContainer[i].vWeights = container->vecWeights[i];
        }

        // concatenate every container's vertices into a single mesh
        vecVtx.insert(vecVtx.end(), vecVtxContainer.begin(), vecVtxContainer.end());
    }

    D3D11_BUFFER_DESC tVtxDesc = {};
    tVtxDesc.ByteWidth = UINT(sizeof(Vtx) * vecVtx.size());
    tVtxDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    tVtxDesc.Usage = D3D11_USAGE_DEFAULT;
    if (D3D11_USAGE_DYNAMIC == tVtxDesc.Usage)
        tVtxDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    void* pVecVtxSysMem = malloc(tVtxDesc.ByteWidth);
    memcpy(pVecVtxSysMem, vecVtx.data(), tVtxDesc.ByteWidth);

    D3D11_SUBRESOURCE_DATA tSub = {};
    tSub.pSysMem = pVecVtxSysMem;

    ComPtr<ID3D11Buffer> pVB = NULL;
    if (FAILED(DEVICE->CreateBuffer(&tVtxDesc, &tSub, pVB.GetAddressOf())))
    {
        return NULL;
    }

    Mesh* pMesh = new Mesh;
    pMesh->m_vB = pVB;
    pMesh->m_vBDesc = tVtxDesc;
    pMesh->m_vtxSysMem = pVecVtxSysMem;
    pMesh->m_vtxCount = (UINT)vecVtx.size();

    // index info
    UINT idxOffset = 0;
    for (int ContainerIndex = 0; ContainerIndex < _loader.GetContainerCount(); ++ContainerIndex)
    {
        const tContainer* container = &_loader.GetContainer(ContainerIndex);

        UINT iIdxBufferCount = (UINT)container->vecIdx.size();
        D3D11_BUFFER_DESC tIdxDesc = {};

        for (UINT i = 0; i < iIdxBufferCount; ++i)
        {
            vector<UINT> vecIdx(container->vecIdx[i].size());
            for (UINT j = 0; j < vecIdx.size(); ++j)
            {
                vecIdx[j] = idxOffset + container->vecIdx[i][j];
            }

            tIdxDesc.ByteWidth = (UINT)container->vecIdx[i].size() * sizeof(UINT); // index format is R32_UINT
            tIdxDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
            tIdxDesc.Usage = D3D11_USAGE_DEFAULT;
            if (D3D11_USAGE_DYNAMIC == tIdxDesc.Usage)
                tIdxDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

            void* pVecIdxSysMem = malloc(tIdxDesc.ByteWidth);
            memcpy(pVecIdxSysMem, vecIdx.data(), tIdxDesc.ByteWidth);
            tSub.pSysMem = pVecIdxSysMem;

            ComPtr<ID3D11Buffer> pIB = nullptr;
            if (FAILED(DEVICE->CreateBuffer(&tIdxDesc, &tSub, pIB.GetAddressOf())))
            {
                return NULL;
            }

            tIndexInfo info = {};
            info.tIBDesc = tIdxDesc;
            info.iIdxCount = (UINT)container->vecIdx[i].size();
            info.pIdxSysMem = pVecIdxSysMem;
            info.pIB = pIB;
            info.IBName = container->strName;

            pMesh->m_vecIdxInfo.push_back(info);
            idxOffset += (UINT)container->vecPos.size(); // shift indices by previous container's vertex count
        }
    }

    // Animator
    bool bHasAnim = false;
    for (int ContainerIndex = 0; ContainerIndex < _loader.GetContainerCount(); ++ContainerIndex)
    {
        const tContainer* container = &_loader.GetContainer(ContainerIndex);
        bHasAnim = container->bAnimation;
        if (bHasAnim)
            break;
    }

    // no animation present
    if (!bHasAnim)
        return pMesh;

    vector<tBone*>& vecBone = _loader.GetBones();
    UINT iFrameCount = 0;
    for (UINT i = 0; i < vecBone.size(); ++i)
    {
        tMTBone bone = {};
        bone.strBoneName = vecBone[i]->strBoneName;
        bone.iDepth = vecBone[i]->iDepth;
        bone.iIdx = i;
        bone.iParentIdx = vecBone[i]->iParentIndx;
        bone.matOffset = GetMatrixFromFbxMatrix(vecBone[i]->matOffset);

        for (UINT j = 0; j < vecBone[i]->vecKeyFrame.size(); ++j)
        {
            tMTKeyFrame tKeyframe = {};
            tKeyframe.dTime = vecBone[i]->vecKeyFrame[j].dTime;
            tKeyframe.iFrame = j;
            tKeyframe.vTranslate.x = (float)vecBone[i]->vecKeyFrame[j].matTransform.GetT().mData[0];
            tKeyframe.vTranslate.y = (float)vecBone[i]->vecKeyFrame[j].matTransform.GetT().mData[1];
            tKeyframe.vTranslate.z = (float)vecBone[i]->vecKeyFrame[j].matTransform.GetT().mData[2];

            tKeyframe.vScale.x = (float)vecBone[i]->vecKeyFrame[j].matTransform.GetS().mData[0];
            tKeyframe.vScale.y = (float)vecBone[i]->vecKeyFrame[j].matTransform.GetS().mData[1];
            tKeyframe.vScale.z = (float)vecBone[i]->vecKeyFrame[j].matTransform.GetS().mData[2];

            tKeyframe.qRot.x = (float)vecBone[i]->vecKeyFrame[j].matTransform.GetQ().mData[0];
            tKeyframe.qRot.y = (float)vecBone[i]->vecKeyFrame[j].matTransform.GetQ().mData[1];
            tKeyframe.qRot.z = (float)vecBone[i]->vecKeyFrame[j].matTransform.GetQ().mData[2];
            tKeyframe.qRot.w = (float)vecBone[i]->vecKeyFrame[j].matTransform.GetQ().mData[3];

            bone.vecKeyFrame.push_back(tKeyframe);
        }

        iFrameCount = max(iFrameCount, (UINT)bone.vecKeyFrame.size());

        pMesh->m_vecBones.push_back(bone);
    }

    UINT OffsetFrame = 0;
    vector<tAnimClip*>& vecAnimClip = _loader.GetAnimClip();
    for (UINT i = 0; i < vecAnimClip.size(); ++i)
    {
        tMTAnimClip tClip = {};

        tClip.strAnimName = vecAnimClip[i]->strName;

        tClip.iStartFrame = OffsetFrame + (int)vecAnimClip[i]->tStartTime.GetFrameCount(vecAnimClip[i]->eMode);
        tClip.iEndFrame = OffsetFrame + (int)vecAnimClip[i]->tEndTime.GetFrameCount(vecAnimClip[i]->eMode);
        tClip.iFrameLength = 1 + tClip.iEndFrame - tClip.iStartFrame;
        tClip.eMode = vecAnimClip[i]->eMode;

        double FrameRate = FbxTime::GetFrameRate(tClip.eMode);
        tClip.dStartTime = tClip.iStartFrame / FrameRate;
        tClip.dEndTime = tClip.iEndFrame / FrameRate;
        tClip.dTimeLength = tClip.dEndTime - tClip.dStartTime;

        pMesh->m_vecAnimClip.push_back(tClip);

        // start next clip after previous clip's end
        OffsetFrame += tClip.iFrameLength;
    }

    // build structured buffers for animated meshes
    if (pMesh->IsAnimMesh())
    {
        // bone offset matrices
        vector<Matrix> vecOffset;
        vector<tFrameTrans> vecFrameTrans;
        vecFrameTrans.resize((UINT)pMesh->m_vecBones.size() * iFrameCount);

        for (size_t i = 0; i < pMesh->m_vecBones.size(); ++i)
        {
            vecOffset.push_back(pMesh->m_vecBones[i].matOffset);

            for (size_t j = 0; j < pMesh->m_vecBones[i].vecKeyFrame.size(); ++j)
            {
                vecFrameTrans[(UINT)pMesh->m_vecBones.size() * j + i] =
                    tFrameTrans{Vec4(pMesh->m_vecBones[i].vecKeyFrame[j].vTranslate, 0.f), Vec4(pMesh->m_vecBones[i].vecKeyFrame[j].vScale, 0.f),
                                pMesh->m_vecBones[i].vecKeyFrame[j].qRot};
            }
        }

        pMesh->m_pBoneOffset = new StructuredBuffer;
        pMesh->m_pBoneOffset->Create(sizeof(Matrix), (UINT)vecOffset.size(), SB_TYPE::READ_ONLY, false, vecOffset.data());

        pMesh->m_pBoneFrameData = new StructuredBuffer;
        pMesh->m_pBoneFrameData->Create(sizeof(tFrameTrans), (UINT)vecOffset.size() * iFrameCount, SB_TYPE::READ_ONLY, false, vecFrameTrans.data());
    }

    return pMesh;
}

int Mesh::Create(std::span<const Vtx> _Vtx, std::span<const UINT> _Idx)
{
    m_vtxCount = (UINT)_Vtx.size();

    m_vBDesc = {
        .ByteWidth = sizeof(Vtx) * m_vtxCount,
        .Usage = D3D11_USAGE_DEFAULT,
        .BindFlags = D3D11_BIND_VERTEX_BUFFER,
        .StructureByteStride = sizeof(Vtx),
    };

    D3D11_SUBRESOURCE_DATA tSubData = { .pSysMem = _Vtx.data() };

    if (FAILED(DEVICE->CreateBuffer(&m_vBDesc, &tSubData, m_vB.GetAddressOf())))
    {
        MessageBox(nullptr, L"Vertex buffer creation failed", L"Error", MB_OK);
        return E_FAIL;
    }

    tIndexInfo IndexInfo = {
        .tIBDesc = {
            .ByteWidth = sizeof(UINT) * (UINT)_Idx.size(),
            .Usage = D3D11_USAGE_DEFAULT,
            .BindFlags = D3D11_BIND_INDEX_BUFFER,
        },
        .iIdxCount = (UINT)_Idx.size(),
    };

    tSubData.pSysMem = _Idx.data();

    if (FAILED(DEVICE->CreateBuffer(&IndexInfo.tIBDesc, &tSubData, IndexInfo.pIB.GetAddressOf())))
    {
        assert(nullptr);
    }

    // keep CPU-side copies of vertex/index data for later access
    m_vtxSysMem = new Vtx[m_vtxCount];
    IndexInfo.pIdxSysMem = new UINT[IndexInfo.iIdxCount];

    memcpy(m_vtxSysMem, _Vtx.data(), sizeof(Vtx) * m_vtxCount);
    memcpy(IndexInfo.pIdxSysMem, _Idx.data(), sizeof(UINT) * IndexInfo.iIdxCount);

    m_vecIdxInfo.push_back(IndexInfo);

    return S_OK;
}

void Mesh::render(UINT _iSubset)
{
    UpdateData(_iSubset);

    CONTEXT->DrawIndexed(m_vecIdxInfo[_iSubset].iIdxCount, 0, 0);
}

void Mesh::render_draw(UINT _iSubset)
{
    UpdateData(_iSubset);

    CONTEXT->Draw(m_vecIdxInfo[_iSubset].iIdxCount, 0);
}

void Mesh::render_IndexedInstanced(UINT _InstanceCount)
{
    UpdateData(0);

    CONTEXT->DrawIndexedInstanced(m_vecIdxInfo[0].iIdxCount, _InstanceCount, 0, 0, 0);
}

void Mesh::render_instancing(UINT _iSubset)
{
    UpdateData_Inst(_iSubset);

    CONTEXT->DrawIndexedInstanced(m_vecIdxInfo[_iSubset].iIdxCount, InstancingBuffer::GetInst()->GetInstanceCount(), 0, 0, 0);
}

int Mesh::Save(const wstring& _strRelativePath)
{
    if (IsEngineAsset())
        return E_FAIL;

    wstring strFilePath = PathMgr::GetContentPath() + _strRelativePath;

    FILE* pFile = nullptr;
    _wfopen_s(&pFile, strFilePath.c_str(), L"wb");

    if (nullptr == pFile)
        return E_FAIL;

    SetRelativePath(_strRelativePath);

    // name, key, relative path
    SaveWStringToFile(GetName(), pFile);
    SaveWStringToFile(GetKey(), pFile);
    SaveWStringToFile(GetRelativePath(), pFile);

    // vertex data
    UINT iByteSize = m_vBDesc.ByteWidth;
    fwrite(&iByteSize, sizeof(UINT), 1, pFile);
    fwrite(m_vtxSysMem, iByteSize, 1, pFile);

    // index info
    UINT iMtrlCount = (UINT)m_vecIdxInfo.size();
    fwrite(&iMtrlCount, sizeof(UINT), 1, pFile);

    for (UINT i = 0; i < iMtrlCount; ++i)
    {
        fwrite(&m_vecIdxInfo[i].tIBDesc, sizeof(D3D11_BUFFER_DESC), 1, pFile);
        fwrite(&m_vecIdxInfo[i].iIdxCount, sizeof(UINT), 1, pFile);
        fwrite(m_vecIdxInfo[i].pIdxSysMem, m_vecIdxInfo[i].iIdxCount * sizeof(UINT), 1, pFile);
        SaveWStringToFile(m_vecIdxInfo[i].IBName, pFile);
    }

    // animator info
    UINT iClipCount = (UINT)m_vecAnimClip.size();
    fwrite(&iClipCount, sizeof(UINT), 1, pFile);
    for (UINT i = 0; i < iClipCount; ++i)
    {
        SaveWStringToFile(m_vecAnimClip[i].strAnimName, pFile);
        fwrite(&m_vecAnimClip[i].dStartTime, sizeof(double), 1, pFile);
        fwrite(&m_vecAnimClip[i].dEndTime, sizeof(double), 1, pFile);
        fwrite(&m_vecAnimClip[i].dTimeLength, sizeof(double), 1, pFile);
        fwrite(&m_vecAnimClip[i].eMode, sizeof(FbxTime::EMode), 1, pFile);
        fwrite(&m_vecAnimClip[i].iStartFrame, sizeof(int), 1, pFile);
        fwrite(&m_vecAnimClip[i].iEndFrame, sizeof(int), 1, pFile);
        fwrite(&m_vecAnimClip[i].iFrameLength, sizeof(int), 1, pFile);
    }

    UINT iBoneCount = (UINT)m_vecBones.size();
    fwrite(&iBoneCount, sizeof(UINT), 1, pFile);

    for (UINT i = 0; i < iBoneCount; ++i)
    {
        SaveWStringToFile(m_vecBones[i].strBoneName, pFile);
        fwrite(&m_vecBones[i].iDepth, sizeof(int), 1, pFile);
        fwrite(&m_vecBones[i].iIdx, sizeof(int), 1, pFile);
        fwrite(&m_vecBones[i].iParentIdx, sizeof(int), 1, pFile);
        fwrite(&m_vecBones[i].matOffset, sizeof(Matrix), 1, pFile);

        // KeyFrame
        UINT iFrameCount = (UINT)m_vecBones[i].vecKeyFrame.size();
        fwrite(&iFrameCount, sizeof(UINT), 1, pFile);
        for (UINT j = 0; j < iFrameCount; ++j)
        {
            fwrite(&m_vecBones[i].vecKeyFrame[j], sizeof(tMTKeyFrame), 1, pFile);
        }

        // BoneSocket
        UINT iBoneSocketCount = (UINT)m_vecBones[i].vecBoneSocket.size();
        fwrite(&iBoneSocketCount, sizeof(UINT), 1, pFile);
        for (UINT j = 0; j < iBoneSocketCount; ++j)
        {
            SaveWStringToFile(m_vecBones[i].vecBoneSocket[j]->SoketName, pFile);
            fwrite(&m_vecBones[i].vecBoneSocket[j]->BoneIndex, sizeof(int), 1, pFile);
            fwrite(&m_vecBones[i].vecBoneSocket[j]->RelativePosition, sizeof(Vec3), 1, pFile);
            fwrite(&m_vecBones[i].vecBoneSocket[j]->RelativeRotation, sizeof(Vec3), 1, pFile);
            fwrite(&m_vecBones[i].vecBoneSocket[j]->RelativeScale, sizeof(Vec3), 1, pFile);
            fwrite(&m_vecBones[i].vecBoneSocket[j]->matSocket, sizeof(Matrix), 1, pFile);
        }
    }

    fclose(pFile);

    return S_OK;
}

int Mesh::Load(const wstring& _strFilePath)
{
    FILE* pFile = nullptr;

    _wfopen_s(&pFile, _strFilePath.c_str(), L"rb");

    if (nullptr == pFile)
        return E_FAIL;

    // name, key, relative path
    wstring strName, strKey, strRelativePath;
    LoadWStringFromFile(strName, pFile);
    LoadWStringFromFile(strKey, pFile);
    LoadWStringFromFile(strRelativePath, pFile);

    SetName(strName);
    SetKey(strKey);
    SetRelativePath(strRelativePath);

    // vertex data
    UINT iByteSize = 0;
    fread(&iByteSize, sizeof(UINT), 1, pFile);

    m_vtxSysMem = (Vtx*)malloc(iByteSize);
    fread(m_vtxSysMem, 1, iByteSize, pFile);

    m_vBDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    m_vBDesc.ByteWidth = iByteSize;
    m_vBDesc.Usage = D3D11_USAGE_DEFAULT;

    D3D11_SUBRESOURCE_DATA tSubData = {};
    tSubData.pSysMem = m_vtxSysMem;

    if (FAILED(DEVICE->CreateBuffer(&m_vBDesc, &tSubData, m_vB.GetAddressOf())))
    {
        assert(nullptr);
    }

    // index info
    UINT iMtrlCount = 0;
    fread(&iMtrlCount, sizeof(UINT), 1, pFile);

    for (UINT i = 0; i < iMtrlCount; ++i)
    {
        tIndexInfo info = {};
        fread(&info.tIBDesc, sizeof(D3D11_BUFFER_DESC), 1, pFile);
        fread(&info.iIdxCount, sizeof(UINT), 1, pFile);

        UINT iByteWidth = info.iIdxCount * sizeof(UINT);

        void* pSysMem = malloc(iByteWidth);
        info.pIdxSysMem = pSysMem;
        fread(info.pIdxSysMem, iByteWidth, 1, pFile);

        tSubData.pSysMem = info.pIdxSysMem;

        if (FAILED(DEVICE->CreateBuffer(&info.tIBDesc, &tSubData, info.pIB.GetAddressOf())))
        {
            assert(nullptr);
        }

        LoadWStringFromFile(info.IBName, pFile);

        m_vecIdxInfo.push_back(info);
    }

    // animator info
    UINT iClipCount = 0;
    fread(&iClipCount, sizeof(UINT), 1, pFile);
    for (UINT i = 0; i < iClipCount; ++i)
    {
        tMTAnimClip tClip = {};

        LoadWStringFromFile(tClip.strAnimName, pFile);
        fread(&tClip.dStartTime, sizeof(double), 1, pFile);
        fread(&tClip.dEndTime, sizeof(double), 1, pFile);
        fread(&tClip.dTimeLength, sizeof(double), 1, pFile);
        fread(&tClip.eMode, sizeof(FbxTime::EMode), 1, pFile);
        fread(&tClip.iStartFrame, sizeof(int), 1, pFile);
        fread(&tClip.iEndFrame, sizeof(int), 1, pFile);
        fread(&tClip.iFrameLength, sizeof(int), 1, pFile);

        m_vecAnimClip.push_back(tClip);
    }

    UINT iBoneCount = 0;
    fread(&iBoneCount, sizeof(UINT), 1, pFile);
    m_vecBones.resize(iBoneCount);

    UINT iMaxFrameCount = 0;
    for (UINT i = 0; i < iBoneCount; ++i)
    {
        LoadWStringFromFile(m_vecBones[i].strBoneName, pFile);
        fread(&m_vecBones[i].iDepth, sizeof(int), 1, pFile);
        fread(&m_vecBones[i].iIdx, sizeof(int), 1, pFile);
        fread(&m_vecBones[i].iParentIdx, sizeof(int), 1, pFile);
        fread(&m_vecBones[i].matOffset, sizeof(Matrix), 1, pFile);

        // KeyFrame
        UINT iFrameCount = 0;
        fread(&iFrameCount, sizeof(UINT), 1, pFile);
        m_vecBones[i].vecKeyFrame.resize(iFrameCount);
        iMaxFrameCount = max(iMaxFrameCount, iFrameCount);
        for (UINT j = 0; j < iFrameCount; ++j)
        {
            fread(&m_vecBones[i].vecKeyFrame[j], sizeof(tMTKeyFrame), 1, pFile);
        }

        // BoneSocket
        UINT iBoneSocketCount = 0;
        fread(&iBoneSocketCount, sizeof(UINT), 1, pFile);
        m_vecBones[i].vecBoneSocket.resize(iBoneSocketCount);
        for (UINT j = 0; j < iBoneSocketCount; ++j)
        {
            tBoneSocket* pBoneSocket = new tBoneSocket;
            LoadWStringFromFile(pBoneSocket->SoketName, pFile);
            fread(&pBoneSocket->BoneIndex, sizeof(int), 1, pFile);
            fread(&pBoneSocket->RelativePosition, sizeof(Vec3), 1, pFile);
            fread(&pBoneSocket->RelativeRotation, sizeof(Vec3), 1, pFile);
            fread(&pBoneSocket->RelativeScale, sizeof(Vec3), 1, pFile);
            fread(&pBoneSocket->matSocket, sizeof(Matrix), 1, pFile);
            m_vecBones[i].vecBoneSocket[j] = pBoneSocket;
            vecBoneSocket.push_back(pBoneSocket);
        }
    }

    // build bone structured buffers for animated meshes
    if (m_vecAnimClip.size() > 0 && m_vecBones.size() > 0)
    {
        wstring strBone = GetName();

        // bone offset matrices
        vector<Matrix> vecOffset;
        vector<tFrameTrans> vecFrameTrans;
        vecFrameTrans.resize((UINT)m_vecBones.size() * iMaxFrameCount);

        for (size_t i = 0; i < m_vecBones.size(); ++i)
        {
            vecOffset.push_back(m_vecBones[i].matOffset);

            for (size_t j = 0; j < m_vecBones[i].vecKeyFrame.size(); ++j)
            {
                vecFrameTrans[(UINT)m_vecBones.size() * j + i] =
                    tFrameTrans{Vec4(m_vecBones[i].vecKeyFrame[j].vTranslate, 0.f), Vec4(m_vecBones[i].vecKeyFrame[j].vScale, 0.f),
                                Vec4(m_vecBones[i].vecKeyFrame[j].qRot)};
            }
        }

        m_pBoneOffset = new StructuredBuffer;
        m_pBoneOffset->Create(sizeof(Matrix), (UINT)vecOffset.size(), SB_TYPE::READ_ONLY, false, vecOffset.data());

        m_pBoneFrameData = new StructuredBuffer;
        m_pBoneFrameData->Create(sizeof(tFrameTrans), (UINT)vecOffset.size() * (UINT)iMaxFrameCount, SB_TYPE::READ_ONLY, false, vecFrameTrans.data());
    }

    fclose(pFile);

    return S_OK;
}
} // namespace forest
