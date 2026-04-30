#pragma once

// Vertex placed in 3D space

namespace forest
{
struct Vtx
{
    Vec3 vPos;

    Vec3 vNormal;
    Vec3 vTangent;
    Vec3 vBiTangent;

    Vec4 vColor;

    // Texture coordinates (UV)
    Vec2 vUV0;
    Vec2 vUV1;
    Vec2 vUV2;
    Vec2 vUV3;

    Vec4 vIndices; // Bone indices
    Vec4 vWeights; // Bone weights
};

__declspec(align(16)) struct tLightInfo
{
    Vec4 vRadiance; // emitted light intensity

    Vec3 vWorldPos; // light position
    Vec3 vWorldDir; // light direction
    float fRadius;  // light influence radius / distance
    float fAngle;   // light cone angle

    int LightType;

    // Light received by an object falls off with distance from the source,
    // controlled by fallOffStart and fallOffEnd.
    float fallOffStart;
    float fallOffEnd;
    float spotPower;

    // Shadow rendering
    Matrix viewMat;
    Matrix projMat;
    Matrix invProj; // for shadow rendering debug

    int ShadowIndex;
    float HaloRadius;
    float HaloStrength;
};

// ============
// Animation 3D
// ============
struct tFrameTrans
{
    Vec4 vTranslate;
    Vec4 vScale;
    Vec4 qRot;
};

struct tMTKeyFrame
{
    double dTime;
    int iFrame;
    Vec3 vTranslate;
    Vec3 vScale;
    Vec4 qRot;
};

struct tBoneSocket
{
    wstring SoketName;
    int BoneIndex;
    Vec3 RelativePosition;
    Vec3 RelativeRotation;
    Vec3 RelativeScale;
    Matrix matSocket; // Bone Socket SRT
};

struct tMTBone
{
    wstring strBoneName;
    int iDepth;
    int iIdx;         // bone index
    int iParentIdx;   // parent bone index
    Matrix matOffset; // offset matrix (bone -> root)
    vector<tMTKeyFrame> vecKeyFrame;
    vector<tBoneSocket*> vecBoneSocket;
};

struct tMTAnimClip
{
    wstring strAnimName;
    int iStartFrame;
    int iEndFrame;
    int iFrameLength;

    double dStartTime;
    double dEndTime;
    double dTimeLength;

    FbxTime::EMode eMode;
};

// ===========
// Instancing
// ===========
union uInstID {
    struct
    {
        UINT iMesh;
        WORD iMtrl;
        WORD iMtrlIdx;
    };
    ULONG64 llID;
};

class GameObject;
struct tInstObj
{
    GameObject* pObj;
    UINT iMtrlIdx;
};

struct tInstancingData
{
    Matrix matWorld;
    Matrix matWorldInvTranspose;
    Matrix matViewProj;
    Matrix matPrevTransform; // Prev W * Prev V * Cur P
    int iRowIdx;
    int iMotionBlur;
};

// ==================
// Constant Buffer structs
// ==================
__declspec(align(16)) struct tTransform
{
    Matrix matPrevWorld;
    Matrix matWorld;
    Matrix matWorldInv;
    Matrix matWorldInvTranspose;

    Matrix matPrevView;
    Matrix matView;
    Matrix matViewInv;

    Matrix matProj;
    Matrix matProjInv;

    Matrix matPrevWV;
    Matrix matWV;
    Matrix matWVP;
};

// Material coefficients
struct tMtrlData
{
    Vec4 vAlbedo;
    Vec4 vDiffuse;
    Vec4 vSpecular;
    float vMetallic;
    float vRoughness;
    Vec2 mtrlpadd;
    Vec4 vEmission;
};

__declspec(align(16)) struct tMtrlConst
{
    tMtrlData mtrl;

    int arrInt[4];
    float arrFloat[4];
    Vec2 arrVec2[4];
    Vec4 arrVec4[4];
    Matrix arrMat[4];

    int bTex[TEX_PARAM::TEX_END];

    // 3D Animation data
    int arrAnimData[2];

    int bMotionBlur;
};

__declspec(align(16)) struct tGlobalData
{
    Vec2 g_RenderResolution;
    Vec2 g_NoiseTexResolution;

    float g_DT;
    float g_Time;
    float g_EngineDT;
    float g_EngineTime;

    Vec3 g_eyeWorld;
    int g_EnableSSAO = false;

    UINT g_Light2DCount;
    UINT g_LightCount;

    int g_DrawAsWireFrame = false;
    int g_RenderOutline = true;
    int g_MousePickingMode = 0; // 0 : Color, 1 : Physcis, 2 : Physcis2D
};

__declspec(align(16)) struct tAnimData2D
{
    Vec2 vLeftTop;
    Vec2 vSliceSize;
    Vec2 vBackGround;
    Vec2 vOffset;
    int UseAnim2D;
    int UseBackGround;
};

struct tMeshData
{
    std::vector<Vtx> vertices;
    std::vector<UINT> indices;
};

struct tPixel
{
    BYTE r, g, b, a;
};

// Ray
struct tRay
{
    Vec3 vStart;
    Vec3 vDir;
};

// Raycast result
struct tRaycastOut
{
    Vec2 vUV0;
    float fDist;
    int bSuccess;
};

__declspec(align(16)) struct tParticle
{
    Vec4 vLocalPos;       // local position
    Vec4 vWorldPos;       // world position
    Vec4 vWorldRotation;  // rotation
    Vec4 vWorldInitScale; // initial scale
    Vec4 vWorldScale;     // current scale
    Vec4 vVelocity;       // velocity
    Vec4 vColor;          // color
    Vec4 vForce;          // total accumulated force on the particle
    Vec4 vNoiseForce;     // random force from NoiseForce module

    // Spiral Velocity
    float Angle;  // current angle
    float Radius; // current radius

    float NoiseForceTime; // time when NoiseForce was last set
    float NormalizeAge;   // Age normalized to Life
    float Mass;
    float Age;
    float Life;
    int Active;           // active / inactive
};

__declspec(align(16)) struct tParticleModule
{
    // Spawn module
    Vec4 vSpawnColor;    // initial color
    Vec4 vSpawnMinScale; // initial min scale
    Vec4 vSpawnMaxScale; // initial max scale

    float MinLife;       // min life
    float MaxLife;       // max life
    float MinMass;       // min mass
    float MaxMass;       // max mass
    int SpawnRate;       // spawns per second
    int SpaceType;       // 0 : LocalSpace, 1 : WorldSpace
    int SpawnShape;      // 0 : Sphere, 1 : Box
    float Radius;        // radius when SpawnShape is Sphere
    Vec4 vSpawnBoxScale; // box size when SpawnShape is Box

    // Drag
    float DragTime; // time to fully decelerate

    // Scale
    Vec4 vScaleRatio;

    // Add Velocity
    int AddVelocityType; // 0 : From Center, 1: To Center, 2: Fix Direction
    float MinSpeed;
    float MaxSpeed;
    float FixedAngle;     // random spread around the fixed direction
    Vec4 vFixedDirection; // fixed direction

    // Spiral Velocity
    int SpiralVelocityAxis;          // 0 : X, 1 : Y, 2 : Z
    float SpiralVelocityAxisSpeed;   // axial speed
    float SpiralVelocityStartRadius; // start orbit radius
    float SpiralVelocityEndRadius;   // end orbit radius
    float SpiralVelocityRotateSpeed; // rotation speed

    // Noise Force
    float NoiseForceScale;
    float NoiseForceTerm;

    // Render
    int VelocityAlignment; // 0 : off, 1 : On, 2 : Cross Mesh
    int AlphaBasedLife;    // 0 : off, 1 : NormalizedAge, 2: Max Age
    float AlphaMaxAge;

    // Module On / Off
    int arrModuleCheck[(UINT)PARTICLE_MODULE::END];
};

__declspec(align(16)) struct tSpawnCount
{
    int SpawnCount;
};

extern tTransform g_Transform;
extern tGlobalData g_Global;

} // namespace forest

#include "Mesh.h"

namespace forest
{
struct tDebugShapeInfo
{
    DEBUG_SHAPE eShape;

    Vec3 vWorldPos;
    Vec3 vWorldScale;
    Vec3 vWorldRot;
    Matrix matWorld;

    Vec3 vColor;
    float fLifeTime;
    float fDuration;
    bool bDepthTest;

    Ptr<Mesh> pMesh;
};

} // namespace forest
