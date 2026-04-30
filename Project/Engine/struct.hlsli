#ifndef _STRUCT
#define _STRUCT

struct VS_IN
{
    float3 vPos : POSITION;
  
    float3 vNormal : NORMAL;
    float3 vTangent : TANGENT;
    float3 vBitangent : BINORMAL;
    
    float4 vColor : COLOR;
    
    float2 vUV0 : TEXCOORD0;
    float2 vUV1 : TEXCOORD1;
    float2 vUV2 : TEXCOORD2;
    float2 vUV3 : TEXCOORD3;
    
    float4 vIndices : BLENDINDICES;
    float4 vWeights : BLENDWEIGHT;
        
    // Per Instance Data    
    row_major matrix matWorld : WORLD;
    row_major matrix matWorldInvTranspose : WORLDINVTRANSPOSE;
    row_major matrix matViewProj : VIEWPROJ;
    row_major matrix matPrevTransform : PREVMAT; // Prev W * Prev V * Cur P 
    uint iRowIndex : ROWINDEX;
    uint iMotionBlur : MOTIONBLUR;
};

struct PS_IN
{
    float4 vPosProj : SV_Position;
    float3 vPosWorld : POSITION;
    
    float3 vNormalWorld : NORMAL;
    float3 vTangentWorld : TANGENT;
    float3 vBitangentWorld : BINORMAL;
    
    float4 vColor : COLOR;
    
    float2 vUV0 : TEXCOORD0;
    float2 vUV1 : TEXCOORD1;
    float2 vUV2 : TEXCOORD2;
    float2 vUV3 : TEXCOORD3;
 
    float4 vMotionVector : TEXCOORD4;
};

struct PS_OUT_DEFERRED
{
    float4 vColor : SV_Target0;
    float4 vPosition : SV_Target1;
    float4 vNormal : SV_Target2;
    float4 vTangent : SV_Target3;
    float4 vBitangent : SV_Target4;
    float4 vEmissive : SV_Target5;
    float4 vMRA : SV_Target6;
    float4 vMotionVector : SV_Target7;
};

struct PS_OUT_FORWARD
{
    float4 vColor : SV_Target0;
    float4 vMotionVector : SV_Target1;
};

struct tLightInfo
{
    float4 vRadiance; // Outgoing light intensity

    float3 vWorldPos;
    float3 vWorldDir;
    float fRadius; // Influence radius / distance
    float fAngle; // Cone angle

    int LightType;

    // Distance attenuation range
    float fallOffStart;
    float fallOffEnd;
    float spotPower;
    
    row_major Matrix viewMat;
    row_major Matrix projMat;
    row_major Matrix invProj;
    
    int ShadowIndex;
    float HaloRadius;
    float HaloStrength;
    int LightPadd;
};

struct tTileInfo
{
    float2 vLeftTopUV;
    int bRender;
    int ImageIndex;
};

struct tParticle
{
    float4 vLocalPos;
    float4 vWorldPos;
    float4 vWorldRotation;
    float4 vWorldInitScale;
    float4 vWorldScale;
    float4 vVelocity;
    float4 vColor;
    float4 vForce; // Accumulated force on this particle
    float4 vNoiseForce; // Random force from NoiseForce module

    float Angle;
    float Radius;

    float NoiseForceTime; // Timestamp when NoiseForce was set
    float NormalizeAge; // Age / Life
    float Mass;
    float Age;
    float Life;
    int Active;
};

struct tParticleModule
{
    // Spawn module
    float4 vSpawnColor;
    float4 vSpawnMinScale;
    float4 vSpawnMaxScale;

    float MinLife;
    float MaxLife;
    float MinMass;
    float MaxMass;
    int SpawnRate; // Spawns per second
    int SpaceType; // 0: LocalSpace, 1: WorldSpace
    int SpawnShape; // 0: Sphere, 1: Box
    float Radius; // For Sphere spawn shape
    float4 vSpawnBoxScale; // For Box spawn shape

    // Drag
    float DragTime; // Time taken to decelerate

    // Scale
    float4 vScaleRatio;

    // Add Velocity
    int AddVelocityType; // 0 : From Center, 1: To Center, 2: Fix Direction
    float MinSpeed;
    float MaxSpeed;
    float FixedAngle; // Random angle range around fixed direction
    float4 vFixedDirection;

    // Spiral Velocity
    int SpiralVelocityAxis; // 0 : X, 1 : Y, 2 : Z
    float SpiralVelocityAxisSpeed;
    float SpiralVelocityStartRadius;
    float SpiralVelocityEndRadius;
    float SpiralVelocityRotateSpeed;

    // Noise Force
    float NoiseForceScale;
    float NoiseForceTerm;
    
	// Render
    int VelocityAlignment; // 0 : off, 1 : On, 2 : Cross Mesh
    int AlphaBasedLife; // 0 : off, 1 : NomrlizedAge, 2: Age
    float AlphaMaxAge;

    // Module On / Off
    int arrModuleCheck[8];
    
    float modulepadd;
};

struct tRaycastOut
{
    float2 vUV;
    float fDist;
    int success;
};

struct tSkinningInfo
{
    float3 vPos;
    float3 vPrevPos;
    float3 vTangent;
    float3 vBinormal;
    float3 vNormal;
};

#endif