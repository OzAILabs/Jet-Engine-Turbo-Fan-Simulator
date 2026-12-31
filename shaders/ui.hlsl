// Crisps the picture a little and lays the panels over it. push[0]: x panel layer (premultiplied), y picture, z target.
#include "common.hlsli"
[numthreads(8, 8, 1)] void main(uint3 id : SV_DispatchThreadID) {
  Texture2D<float4> B = ResourceDescriptorHeap[push[0].x], S = ResourceDescriptorHeap[push[0].y]; RWTexture2D<float4> O = ResourceDescriptorHeap[push[0].z]; uint w, h; O.GetDimensions(w, h); if (id.x >= w || id.y >= h) return; float3 c;
  { const int2 q = int2(id.xy), m = int2(w, h) - 1; c = S[q].rgb; const float3 n = S[min(q + int2(1, 0), m)].rgb, e = S[max(q - int2(1, 0), 0)].rgb, s = S[min(q + int2(0, 1), m)].rgb, o = S[max(q - int2(0, 1), 0)].rgb, lo = min(c, min(min(n, e), min(s, o))), hi = max(c, max(max(n, e), max(s, o))); c = clamp(c + (c - (n + e + s + o) * .25) * .22, lo, hi); } // a touch of crispness, never beyond the neighbours
  float4 p = B[id.xy]; O[id.xy] = float4(c * (1 - p.a) + p.rgb, 1); }
