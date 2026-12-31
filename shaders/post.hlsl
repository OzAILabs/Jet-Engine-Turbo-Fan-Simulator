// From light to picture: glare, exposure, a camera-like response curve, vignette and sensor grain. push[0]: x pass, y source, z target, w level.
#include "common.hlsli"
float3 agx(float3 c) { // AgX (Troy Sobotka), minimal fit by Benjamin Wrensch (MIT, see THIRD_PARTY_NOTICES.md): keeps bright metal neutral instead of clipping it to a hue
  const float3x3 a = {.842479062253094, .0784335999999992, .0792237451477643, .0423282422610123, .878468636469772, .0791661274605434, .0423756549057051, .0784336, .879142973793104};
  c = max(mul(a, max(c, 0)), 1e-10); c = saturate((log2(c) + 12.47393) / 16.5); float3 x2 = c * c, x4 = x2 * x2; c = 15.5 * x4 * x2 - 40.14 * x4 * c + 31.96 * x4 - 6.868 * x2 * c + .4298 * x2 + .1191 * c - .00232;
  float l = lum(c); c = pow(max(c, 0), contrast); l = lum(c); c = l + (c - l) * 1.30; const float3x3 i = {1.19687900512017, -.0980208811401368, -.0990297440797205, -.0528968517574562, 1.15190312990417, -.0989611768448433, -.0529716355144438, -.0980434501171241, 1.15107367264116}; c = saturate(mul(i, c)); return saturate((c - .012) / .875); } // display-encoded, gamma 2.2
[numthreads(8, 8, 1)] void main(uint3 id : SV_DispatchThreadID) {
  Texture2D<float4> S = ResourceDescriptorHeap[push[0].y]; RWTexture2D<float4> O = ResourceDescriptorHeap[push[0].z]; uint2 sz; O.GetDimensions(sz.x, sz.y); if (any(id.xy >= sz)) return; float2 uv = (id.xy + .5) / sz; uint pass = push[0].x, lv = push[0].w;
  if (pass == 0) { float4 c = S.SampleLevel(sClamp, uv, 0); c.rgb /= max(c.a, 1); O[id.xy] = float4(min(c.rgb * exposure, 400), 1); return; } // average, exposed, half size
  uint tw, th, mp; S.GetDimensions(0, tw, th, mp);
  if (pass == 1) { float2 t = 1.0 / float2(max(tw >> lv, 1u), max(th >> lv, 1u)); float3 c = 0; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) c += S.SampleLevel(sClamp, uv + float2(x, y) * t, lv).rgb * (2 - abs(x)) * (2 - abs(y)); O[id.xy] = float4(c / 16, 1); return; }
  float4 a = S.Load(int3(id.xy, 0)); float3 c = a.rgb / max(a.a, 1) * exposure; Texture2D<float4> B = ResourceDescriptorHeap[bloomI]; uint bw, bh, bm; B.GetDimensions(0, bw, bh, bm); float3 g = 0; float ws = 0; for (uint k = 1; k < bm; k++) { float w = pow(.72, k); g += B.SampleLevel(sClamp, uv, k).rgb * w; ws += w; } c = lerp(c, g / ws, bloom);
  float2 q = (uv - .5) * float2(aspect, 1); c *= 1 / sq(1 + vignette * dot(q, q)); c *= whiteBal; c = agx(c);
  rngInit(id.xy, frameNo * 7 + 5); float n = (rnd() + rnd() + rnd() - 1.5) * grain; c += n * (1 - .6 * lum(c)); O[id.xy] = float4(saturate(c) + (rnd() - .5) / 255, 1);
}
