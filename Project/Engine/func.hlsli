#ifndef _FUNC
#define _FUNC

#include "global.hlsli"

float3 NormalMapping(PS_IN input, Texture2D NormalTex, float2 vUV, SamplerState Sampler, bool InvertNoramlMapY = false)
{
    float3 normal = NormalTex.Sample(Sampler, vUV).rgb;
    
    // DXT5 normal map handling
    bool bDXT5Normal = 0.f >= normal.b ? true : false;
    if (bDXT5Normal)
    {
        normal.b = 1.f;
    }

    normal = 2.f * normal - 1.f; // remap to [-1, 1]

    // Flip Y for OpenGL-style normal maps
    normal.y = InvertNoramlMapY ? -normal.y : normal.y;

    float3 T = normalize(input.vTangentWorld);
    float3 B = normalize(input.vBitangentWorld);
    float3 N = normalize(input.vNormalWorld);

    // Compressed normal does not use bitangent
    float3x3 TBN = bDXT5Normal ? float3x3(T, T, N) : float3x3(T, B, N);
    
    return normalize(mul(normal, TBN));
}

float4 TexcoordToView(Texture2D tex, float2 texcoord)
{
    float4 posProj;

    // [0, 1]x[0, 1] -> [-1, 1]x[-1, 1]
    posProj.xy = texcoord * 2.0 - 1.0;
    posProj.y *= -1; // NOTE: Y must be flipped (texcoord vs NDC)
    posProj.z = tex.Sample(g_LinearClampSampler, texcoord).r;
    posProj.w = 1.0;

    // ProjectSpace -> ViewSpace
    float4 posView = mul(posProj, g_matProjInv);
    posView.xyz /= posView.w;
    
    return posView;
}

float4 TexcoordToView(Texture2D tex, float2 texcoord, float lod)
{
    float4 posProj;

    // [0, 1]x[0, 1] -> [-1, 1]x[-1, 1]
    posProj.xy = texcoord * 2.0 - 1.0;
    posProj.y *= -1; // NOTE: Y must be flipped (texcoord vs NDC)
    posProj.z = tex.SampleLevel(g_LinearClampSampler, texcoord, lod).r;
    posProj.w = 1.0;

    // ProjectSpace -> ViewSpace
    float4 posView = mul(posProj, g_matProjInv);
    posView.xyz /= posView.w;
    
    return posView;
}

// Apply Z-axis rotation to UV
float2 RotateUV(float2 uv, float angle)
{
    // Center UV at (0.5, 0.5)
    uv -= 0.5;

    float cosTheta = cos(angle);
    float sinTheta = sin(angle);

    // Apply rotation
    float2 rotatedUV;
    rotatedUV.x = uv.x * cosTheta - uv.y * sinTheta;
    rotatedUV.y = uv.x * sinTheta + uv.y * cosTheta;

    // Move back to original origin
    rotatedUV += 0.5;

    return rotatedUV;
}

float2 AspectRatioCorrection(float2 uv)
{
    float AspectRatio = g_RenderResolution.x / g_RenderResolution.y;
    uv.x *= AspectRatio;
    uv.x -= abs((1.f - AspectRatio) / 2.f); // shift by squeezed ratio to recenter
    
    return uv;
}

float4 PositionToNDC(float3 _Position)
{
    float4 NDCPos = mul(float4(_Position, 1.f), g_matView);
    NDCPos = mul(NDCPos, g_matProj);
    NDCPos.xyz /= NDCPos.w;
    
    return NDCPos;
}

float2 NDCToUV(float3 _NDC)
{
    float2 UV = float2(_NDC.x, -_NDC.y); // texcoord vs NDC have opposite Y
    UV += 1.f;
    UV *= 0.5f;
    return UV;
}

// X-axis rotation matrix
float3x3 RotationMatrixX(float angle)
{
    float cosA = cos(angle);
    float sinA = sin(angle);

    return float3x3(
        1.0f, 0.0f, 0.0f,
        0.0f, cosA, -sinA,
        0.0f, sinA, cosA
    );
}

// Y-axis rotation matrix
float3x3 RotationMatrixY(float angle)
{
    float cosA = cos(angle);
    float sinA = sin(angle);

    return float3x3(
        cosA, 0.0f, sinA,
        0.0f, 1.0f, 0.0f,
        -sinA, 0.0f, cosA
    );
}

// Z-axis rotation matrix
float3x3 RotationMatrixZ(float angle)
{
    float cosA = cos(angle);
    float sinA = sin(angle);

    return float3x3(
        cosA, -sinA, 0.0f,
        sinA, cosA, 0.0f,
        0.0f, 0.0f, 1.0f
    );
}

// ======
// Random
// ======
static float GaussianFilter[5][5] =
{
    0.003f, 0.0133f, 0.0219f, 0.0133f, 0.003f,
    0.0133f, 0.0596f, 0.0983f, 0.0596f, 0.0133f,
    0.0219f, 0.0983f, 0.1621f, 0.0983f, 0.0219f,
    0.0133f, 0.0596f, 0.0983f, 0.0596f, 0.0133f,
    0.003f, 0.0133f, 0.0219f, 0.0133f, 0.003f,
};

float4 GaussianBlur(Texture2D Tex, float2 vUV, SamplerState Sampler, float2 TexSize)
{
    float4 color = float4(0.f, 0.f, 0.f, 0.f);
    
    for (int y = -2; y <= 2; ++y)
    {
        for (int x = -2; x <= 2; ++x)
        {
            float2 offset = float2(x, y) / TexSize;
            float weight = GaussianFilter[y + 2][x + 2];

            color += Tex.Sample(Sampler, vUV + offset) * weight;
        }
    }
    
    return color;
}

void GaussianSample(in Texture2D _NoiseTex, float2 _vResolution, float _NomalizedThreadID, out float3 _vOut)
{
    float2 vUV = float2(_NomalizedThreadID, 0.5f);
    
    vUV.x += g_Time * 0.5f;
    
    // Compute sample UV using sine wave
    vUV.y -= (sin((_NomalizedThreadID - (g_Time /*rightward scroll speed*/)) * 2.f * PI * 10.f /*period*/) / 2.f);
    
    if (1.f < vUV.x)
        vUV.x = frac(vUV.x);
    else if (vUV.x < 0.f)
        vUV.x = 1.f + frac(vUV.x);
    
    if (1.f < vUV.y)
        vUV.y = frac(vUV.y);
    else if (vUV.y < 0.f)
        vUV.y = 1.f + frac(vUV.y);
        
    int2 pixel = vUV * _vResolution;
    int2 offset = int2(-2, -2);
    float3 vOut = (float3) 0.f;
    
    for (int i = 0; i < 5; ++i)
    {
        for (int j = 0; j < 5; ++j)
        {
            vOut += _NoiseTex[pixel + offset + int2(j, i)].xyz * GaussianFilter[i][j];
        }
    }
    
    _vOut = vOut;
}

// Reference: https://github.com/opengl-tutorials/ogl/blob/master/tutorial16_shadowmaps/ShadowMapping.fragmentshader
float random(float3 seed, int i)
{
    float4 seed4 = float4(seed, i);
    float dot_product = dot(seed4, float4(12.9898, 78.233, 45.164, 94.673));
    return frac(sin(dot_product) * 43758.5453);
}

int IntersectsRay(float3 _vertices[3], float3 _vStart, float3 _vDir, out float3 _vCrossPoint, out float _fResult)
{
    float3 edge[2] = { (float3) 0.f, (float3) 0.f };
    edge[0] = _vertices[1].xyz - _vertices[0].xyz;
    edge[1] = _vertices[2].xyz - _vertices[0].xyz;

    float3 normal = normalize(cross(edge[0], edge[1]));
    float b = dot(normal, _vDir);

    float3 w0 = _vStart - _vertices[0].xyz;
    float a = -dot(normal, w0);
    float t = a / b;

    _fResult = t;

    float3 p = _vStart + t * _vDir;

    _vCrossPoint = p;

    float uu, uv, vv, wu, wv, inverseD;
    uu = dot(edge[0], edge[0]);
    uv = dot(edge[0], edge[1]);
    vv = dot(edge[1], edge[1]);

    float3 w = p - _vertices[0].xyz;
    wu = dot(w, edge[0]);
    wv = dot(w, edge[1]);
    inverseD = uv * uv - uu * vv;
    inverseD = 1.0f / inverseD;

    float u = (uv * wv - vv * wu) * inverseD;
    if (u < 0.0f || u > 1.0f)
    {
        return 0;
    }

    float v = (uv * wu - uu * wv) * inverseD;
    if (v < 0.0f || (u + v) > 1.0f)
    {
        return 0;
    }

    return 1;
}

float GetTessFactor(float _Length, int _iMinLevel, int _iMaxLevel, float _MinDistance, float _MaxDistance)
{
    if (_MaxDistance < _Length)
    {
        return 0.f;
    }
    else if (_Length < _MinDistance)
    {
        return _iMaxLevel;
    }
    else
    {
        float fLevel = _iMaxLevel - (_iMaxLevel - _iMinLevel) * ((_Length - _MinDistance) / (_MaxDistance - _MinDistance));

        return fLevel;
    }
}

matrix GetBoneMat(int _iBoneIdx, int _iRowIdx)
{
    return g_arrBoneMat[(g_iBoneCount * _iRowIdx) + _iBoneIdx];
}

matrix GetPrevBoneMat(int _iBoneIdx, int _iRowIdx)
{
    return g_arrPrevBoneMat[(g_iBoneCount * _iRowIdx) + _iBoneIdx];
}

void Skinning(inout float3 _vPos, inout float3 _vPrevPos, inout float3 _vTangent, inout float3 _vBinormal, inout float3 _vNormal
    , inout float4 _vWeight, inout float4 _vIndices
    , int _iRowIdx)
{
    tSkinningInfo info = (tSkinningInfo) 0.f;

    if (_iRowIdx == -1)
        return;

    for (int i = 0; i < 4; ++i)
    {
        if (0.f == _vWeight[i])
            continue;

        matrix matBone = GetBoneMat((int) _vIndices[i], _iRowIdx);
        matrix matPrevBone = GetPrevBoneMat((int) _vIndices[i], _iRowIdx);

        info.vPos += (mul(float4(_vPos, 1.f), matBone) * _vWeight[i]).xyz;
        info.vPrevPos += (mul(float4(_vPrevPos, 1.f), matPrevBone) * _vWeight[i]).xyz;
        info.vTangent += (mul(float4(_vTangent, 0.f), matBone) * _vWeight[i]).xyz;
        info.vBinormal += (mul(float4(_vBinormal, 0.f), matBone) * _vWeight[i]).xyz;
        info.vNormal += (mul(float4(_vNormal, 0.f), matBone) * _vWeight[i]).xyz;
    }

    _vPos = info.vPos;
    _vPrevPos = info.vPrevPos;
    _vTangent = normalize(info.vTangent);
    _vBinormal = normalize(info.vBinormal);
    _vNormal = normalize(info.vNormal);
}

#endif