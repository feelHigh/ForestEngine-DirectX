#ifndef _WEIGHTMAP
#define _WEIGHTMAP

#include "global.hlsli"
#include "func.hlsli"

struct tWeight_4
{
    float arrWeight[4];
};

RWStructuredBuffer<tWeight_4> WEIGHT_MAP : register(u0); // unordered access
StructuredBuffer<tRaycastOut> LOCATION : register(t16); // Brush position (top-left origin)

#define WIDTH       g_int_0
#define HEIGHT      g_int_1

//#define BRUSH_TEX   g_texarr_0
#define BRUSH_TEX   g_tex_0
#define SCALE       g_vec2_0   // Brush size
#define BRUSH_IDX   g_int_2    // Brush index

#define WEIGHT_IDX  g_int_3    // Weight slot to increase

[numthreads(32, 32, 1)]
void CS_WeightMap(int3 _iThreadID : SV_DispatchThreadID)
{
    if (WIDTH <= _iThreadID.x || HEIGHT <= _iThreadID.y || !LOCATION[0].success)
    {
        return;
    }

    int2 vCenterPos = float2(WIDTH, HEIGHT) * LOCATION[0].vUV;
    int2 vScale = float2(WIDTH, HEIGHT) * SCALE;

    if (_iThreadID.x < vCenterPos.x - (vScale.x / 2) || vCenterPos.x + (vScale.x / 2) < _iThreadID.x
        || _iThreadID.y < vCenterPos.y - (vScale.y / 2) || vCenterPos.y + (vScale.y / 2) < _iThreadID.y)
    {
        return;
    }

    // Sample brush texture for influence
    int2 vLTPos = vCenterPos - (vScale / 2);
    float2 vUV = float2(_iThreadID.xy - vLTPos) / float2(vScale);

    //float4 vBrushColor = BRUSH_TEX.SampleLevel(g_sam_0, float3(vUV, BRUSH_IDX), 0);
    float4 vBrushColor = BRUSH_TEX.SampleLevel(g_LinearWrapSampler, vUV, 0);

    // 2D index -> 1D buffer index
    uint iIdx = (_iThreadID.y * WIDTH) + _iThreadID.x;

    // Current weights
    float arrWeight[4] = WEIGHT_MAP[iIdx].arrWeight;

    // Increment per frame
    float fAdd = g_EngineDT * vBrushColor.a * 2.f;

    // Boost selected weight, then rebalance the rest proportionally
    arrWeight[WEIGHT_IDX] = saturate(arrWeight[WEIGHT_IDX] + fAdd);

    // Sum of weights
    float fTotal = 0.f;
    for (int i = 0; i < 4; ++i)
    {
        fTotal += arrWeight[i];
    }

    // If total > 1, redistribute the excess
    if (1.f < fTotal)
    {
        float fOver = fTotal - 1.f;

        // Sum of remaining weights
        fTotal = fTotal - arrWeight[WEIGHT_IDX];

        for (int j = 0; j < 4; ++j)
        {
            if (j == WEIGHT_IDX)
                continue;

            // Subtract proportional share of excess from other weights
            arrWeight[j] = saturate(arrWeight[j] - fOver * (arrWeight[j] / fTotal));
        }
    }

    // Write back to buffer
    WEIGHT_MAP[iIdx].arrWeight = arrWeight;
}

#endif