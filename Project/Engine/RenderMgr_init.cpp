#include "pch.h"
#include "RenderMgr.h"

#include "Device.h"
#include "MeshRender.h"
#include "AssetMgr.h"

#include "GameObject.h"
#include "Transform.h"

#include "StructuredBuffer.h"


namespace forest
{
void RenderMgr::init()
{
    m_light2DBuffer = new StructuredBuffer;
    m_light2DBuffer->Create(sizeof(tLightInfo), 10, SB_TYPE::READ_ONLY, true);

    m_lightBuffer = new StructuredBuffer;
    m_lightBuffer->Create(sizeof(tLightInfo), 10, SB_TYPE::READ_ONLY, true);

    m_pDebugObj = new GameObject;
    m_pDebugObj->AddComponent(new Transform);
    m_pDebugObj->AddComponent(new MeshRender);
    m_pDebugObj->GetMeshRender()->SetFrustumCheck(false);
    m_pDebugObj->GetMeshRender()->SetCastShadow(false);

    Vec2 vRenderResolution = Device::GetInst()->GetRenderResolution();
    CreateRTCopyTex(vRenderResolution);
    CreateIDMapTex(vRenderResolution);
    CreateDepthOnlyTex(vRenderResolution);
    CreateMotionVectorTex(vRenderResolution);
    CreatePostProcessTex(vRenderResolution);
    CreateCameraPreviewTex(vRenderResolution);

    m_floatRTTex = AssetMgr::GetInst()->FindAsset<Texture>(L"FloatRenderTargetTexture");
    CreateMRT(vRenderResolution);

    // Noise Texture Load
    m_vecNoiseTex.push_back(AssetMgr::GetInst()->Load<Texture>(L"Texture/noise/noise_01.jpg", L"Texture/noise/noise_01.jpg"));
    m_vecNoiseTex.push_back(AssetMgr::GetInst()->Load<Texture>(L"Texture/noise/noise_02.jpg", L"Texture/noise/noise_02.jpg"));
    m_vecNoiseTex.push_back(AssetMgr::GetInst()->Load<Texture>(L"Texture/noise/noise_03.jpg", L"Texture/noise/noise_03.jpg"));

    m_vecNoiseTex[1]->UpdateData(16);
    m_vecNoiseTex[1]->UpdateData_CS_SRV(16);
    g_Global.g_NoiseTexResolution = Vec2(m_vecNoiseTex[1]->GetWidth(), m_vecNoiseTex[1]->GetHeight());

    // Post Processing
    CreateBloomTextures(vRenderResolution);

    // LDRI Bloom
    m_samplingObj = new GameObject;
    m_samplingObj->AddComponent(new Transform);
    m_samplingObj->AddComponent(new MeshRender);
    m_samplingObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    m_samplingObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"SamplingMtrl"), 0);

    m_blurXObj = new GameObject;
    m_blurXObj->AddComponent(new Transform);
    m_blurXObj->AddComponent(new MeshRender);
    m_blurXObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    m_blurXObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"BlurXMtrl"), 0);

    m_blurYObj = new GameObject;
    m_blurYObj->AddComponent(new Transform);
    m_blurYObj->AddComponent(new MeshRender);
    m_blurYObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    m_blurYObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"BlurYMtrl"), 0);

    m_combineObj = new GameObject;
    m_combineObj->AddComponent(new Transform);
    m_combineObj->AddComponent(new MeshRender);
    m_combineObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    m_combineObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"CombineMtrl"), 0);
    m_combineObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_rTCopyTex);
    m_combineObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_1, m_bloomRTTex_LDRI);

    // HDRI Bloom
    m_bloomDownObj = new GameObject;
    m_bloomDownObj->AddComponent(new Transform);
    m_bloomDownObj->AddComponent(new MeshRender);
    m_bloomDownObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    m_bloomDownObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"BloomDownMtrl"), 0);

    m_bloomUpObj = new GameObject;
    m_bloomUpObj->AddComponent(new Transform);
    m_bloomUpObj->AddComponent(new MeshRender);
    m_bloomUpObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    m_bloomUpObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"BloomUpMtrl"), 0);

    m_toneMappingObj = new GameObject;
    m_toneMappingObj->AddComponent(new Transform);
    m_toneMappingObj->AddComponent(new MeshRender);
    m_toneMappingObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    m_toneMappingObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"ToneMappingMtrl"), 0);
    m_toneMappingObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_floatRTTex);
    m_toneMappingObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_1, m_postProcessTex_HDRI);

    // PostEffect
    m_postEffectObj = new GameObject;
    m_postEffectObj->AddComponent(new Transform);
    m_postEffectObj->AddComponent(new MeshRender);
    m_postEffectObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    m_postEffectObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"PostEffectMtrl"), 0);
    m_postEffectObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_floatRTTex);

    // DepthMasking
    m_depthMaskingObj = new GameObject;
    m_depthMaskingObj->AddComponent(new Transform);
    m_depthMaskingObj->AddComponent(new MeshRender);
    m_depthMaskingObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    m_depthMaskingObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"DepthMaskingMtrl"), 0);
    m_depthMaskingObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_floatRTTex);
    m_depthMaskingObj->GetMeshRender()->GetMaterial(0)->SetScalarParam(FLOAT_1, 0.25f);

    // Depth of Field
    m_dOFObj = new GameObject;
    m_dOFObj->AddComponent(new Transform);
    m_dOFObj->AddComponent(new MeshRender);
    m_dOFObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    m_dOFObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"DOFMtrl"), 0);
    m_dOFObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_rTCopyTex);

    // Motion Blur
    m_motionBlurObj = new GameObject;
    m_motionBlurObj->AddComponent(new Transform);
    m_motionBlurObj->AddComponent(new MeshRender);
    m_motionBlurObj->GetMeshRender()->SetMesh(AssetMgr::GetInst()->FindAsset<Mesh>(L"RectMesh"));
    m_motionBlurObj->GetMeshRender()->SetMaterial(AssetMgr::GetInst()->FindAsset<Material>(L"MotionBlurMtrl"), 0);
    m_motionBlurObj->GetMeshRender()->GetMaterial(0)->SetTexParam(TEX_0, m_motionVectorTex);
}
} // namespace forest
