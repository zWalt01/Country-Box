// Country-Box: the porting layer that lets smaa/SMAA.hlsl (Jimenez et al., MIT, unmodified) run in a compute shader.
// SMAA.hlsl is written for a vertex and a pixel shader; here every pixel runs its "vertex" part (the offsets) and its
// "pixel" part itself, and a pixel with no edge returns zeros instead of calling discard. Sampling is always at level
// zero (compute has no derivatives). The sampler of each binding is chosen by the caller (vk_aa.c): linear for
// everything but the search texture, which the algorithm reads with point filtering.
#extension GL_GOOGLE_include_directive : require

layout(push_constant) uniform Params {
    vec4 metrics;   // 1 / width, 1 / height, width, height
    vec4 unused;
} pc;

#define SMAA_CUSTOM_SL
#define SMAA_PRESET_HIGH
#define SMAA_RT_METRICS pc.metrics

#define float2 vec2
#define float3 vec3
#define float4 vec4
#define int2 ivec2
#define int3 ivec3
#define int4 ivec4
#define bool2 bvec2
#define bool3 bvec3
#define bool4 bvec4
#define lerp(a, b, t) mix(a, b, t)
#define saturate(a) clamp(a, 0.0, 1.0)
#define mad(a, b, c) fma(a, b, c)

#define SMAATexture2D(tex) sampler2D tex
#define SMAATexturePass2D(tex) tex
#define SMAASampleLevelZero(tex, coord) textureLod(tex, coord, 0.0)
#define SMAASampleLevelZeroPoint(tex, coord) textureLod(tex, coord, 0.0)
#define SMAASampleLevelZeroOffset(tex, coord, offset) textureLod(tex, (coord) + vec2(offset) * SMAA_RT_METRICS.xy, 0.0)
#define SMAASample(tex, coord) textureLod(tex, coord, 0.0)
#define SMAASamplePoint(tex, coord) textureLod(tex, coord, 0.0)
#define SMAASampleOffset(tex, coord, offset) textureLod(tex, (coord) + vec2(offset) * SMAA_RT_METRICS.xy, 0.0)
#define SMAA_FLATTEN
#define SMAA_BRANCH

// The three edge detectors end with `discard` when a pixel has no edge. In a compute shader that is "write no edge".
#define discard return float2(0.0, 0.0)

#include "smaa/SMAA.hlsl"

#undef discard
