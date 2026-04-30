#include "pch.h"
#include "LandScape.h"

#include "AssetMgr.h"
#include "StructuredBuffer.h"


namespace forest
{
void LandScape::Init()
{
    CreateMesh();

    SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"LandScapeMtrl"), 0);

    CreateComputeShader();

    CreateTexture();

    // Buffer for raycast results
    m_crossBuffer = new StructuredBuffer;
    m_crossBuffer->Create(sizeof(tRaycastOut), 1, SB_TYPE::READ_WRITE, true);

    // Tile texture (Color + Normal interleaved, 6 layers total)
    // m_tileArrTex = AssetMgr::GetInst()->Load<Texture>(L"texture/tile/TILE_ARRR.dds", L"texture/tile/TILE_ARRR.dds");
    // m_tileArrTex = AssetMgr::GetInst()->LoadTexture(L"texture/tile/TILE_ARRR.dds", L"texture/tile/TILE_ARRR.dds", 8);
    m_tileArrTex = AssetMgr::GetInst()->FindAsset<Texture>(L"Texture/tile/TILE_ARRR.dds");
    if (nullptr != m_tileArrTex)
    {
        m_tileArrTex->GenerateMip(8);
    }
}

void LandScape::CreateMesh()
{
    // Generate landscape-specific mesh
    vector<Vtx> vecVtx;
    Vtx v;

    // Vertex layout
    for (UINT i = 0; i < m_faceZ + 1; ++i)
    {
        for (UINT j = 0; j < m_faceX + 1; ++j)
        {
            v.vPos = Vec3((float)j, 0.f, (float)i);
            v.vTangent = Vec3(1.f, 0.f, 0.f);
            v.vNormal = Vec3(0.f, 1.f, 0.f);

            v.vColor = Vec4(1.f, 1.f, 1.f, 1.f);
            v.vUV0 = Vec2((float)j, m_faceZ - (float)i);

            vecVtx.push_back(v);
        }
    }

    // Index layout
    vector<UINT> vecIdx;

    for (UINT i = 0; i < m_faceZ; ++i)
    {
        for (UINT j = 0; j < m_faceX; ++j)
        {
            // 0
            // | \
			// 2--1
            vecIdx.push_back((m_faceX + 1) * (i + 1) + j);
            vecIdx.push_back((m_faceX + 1) * i + (j + 1));
            vecIdx.push_back((m_faceX + 1) * i + j);

            // 1--2
            //  \ |
            //    0
            vecIdx.push_back((m_faceX + 1) * i + (j + 1));
            vecIdx.push_back((m_faceX + 1) * (i + 1) + j);
            vecIdx.push_back((m_faceX + 1) * (i + 1) + j + 1);
        }
    }

    Ptr<Mesh> pMesh = new Mesh;
    pMesh->Create(vecVtx, vecIdx);
    SetMesh(pMesh);

    SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"LandScapeMtrl"), 0);
}

void LandScape::CreateComputeShader()
{
    // Height-edit compute shader
    m_cSHeightMap = (HeightMapShader*)AssetMgr::GetInst()->FindAsset<ComputeShader>(L"HeightMapShader").Get();

    // Terrain pick compute shader
    m_cSRaycast = (RaycastShader*)AssetMgr::GetInst()->FindAsset<ComputeShader>(L"RaycastShader").Get();

    // Weight-edit compute shader
    m_cSWeightMap = (WeightMapShader*)AssetMgr::GetInst()->FindAsset<ComputeShader>(L"WeightMapShader").Get();
}

void LandScape::CreateTexture()
{
    // Height map texture
    m_heightMapTex = AssetMgr::GetInst()->CreateTexture(L"LandScapeHeightMapTex", 2048, 2048, DXGI_FORMAT_R32_FLOAT,
                                                         D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS, D3D11_USAGE_DEFAULT);

    // Remove from asset manager so LandScape solely owns the height map
    GamePlayStatic::DeleteAsset(ASSET_TYPE::TEXTURE, m_heightMapTex.Get());

    m_brushTex = AssetMgr::GetInst()->FindAsset<Texture>(L"Texture/brush/Brush_02.png");

    // Weight buffer
    m_weightWidth = 1024;
    m_weightHeight = 1024;

    m_weightMapBuffer = new StructuredBuffer;
    m_weightMapBuffer->Create(sizeof(tWeight_4), m_weightWidth * m_weightHeight, SB_TYPE::READ_WRITE, false);
}

} // namespace forest
