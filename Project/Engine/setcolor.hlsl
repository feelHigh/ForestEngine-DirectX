#ifndef _SETCOLOR
#define _SETCOLOR

#include "global.hlsli"

#define TEX_WIDTH  g_int_0
#define TEX_HEIGHT g_int_1

RWTexture2D<float4> g_TargetTex : register(u0);

// SV_GroupID: group ID
// SV_GroupThreadID: thread ID within the group
// SV_GroupIndex: flattened thread ID within the group
// SV_DispatchThreadID: global thread ID across all groups
[numthreads(32, 32, 1)]
void CS_SetColor(uint3 id : SV_DispatchThreadID)
{
    if (TEX_WIDTH <= (int) id.x || TEX_HEIGHT <= (int) id.y)
    {
        return;
    }
    
    g_TargetTex[id.xy] = float4(g_vec4_0.rgb, 1.f);
}

#endif
