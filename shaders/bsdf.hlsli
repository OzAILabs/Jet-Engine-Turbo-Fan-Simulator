// Layered surface model: an optional clear coat over either metal (two rough lobes, the haze of satin finishes) or a
// painted/plastic base. Everything is evaluated in the shading frame: z is the normal, x the grain direction.
struct Mat { float3 base; float metal, rough, rough2, mix2, aniso, coat, coatRough, f0; float3 n, t, emit; };
float schlick(float f0, float c) { return f0 + (saturate(f0 * 50) - f0) * pow(saturate(1 - c), 5); } // rough stuff such as grass (f0 below .02) has no mirror shine at flat angles
float3 schlick3(float3 f0, float c) { return f0 + (1 - f0) * pow(saturate(1 - c), 5); }
float2 alphas(float r, float an) { float a = max(r * r, .0012), k = sqrt(1 - .9 * an); return float2(a / k, a * k); } // x along the grain: the highlight stretches across it
float D(float3 h, float2 a) { float3 q = float3(h.x / a.x, h.y / a.y, h.z); float d = dot(q, q); return 1 / (PI * a.x * a.y * d * d); }
float lam(float3 v, float2 a) { return (-1 + sqrt(1 + (sq(a.x * v.x) + sq(a.y * v.y)) / max(v.z * v.z, 1e-8))) * .5; }
float3 sampleH(float3 v, float2 a, float2 u) { // visible normals, spherical caps (Dupuy and Benyoub 2023)
  float3 w = normalize(float3(v.xy * a, v.z)); float phi = 2 * PI * u.x, z = mad(1 - u.y, 1 + w.z, -w.z), s = sqrt(saturate(1 - z * z)); float3 h = float3(s * cos(phi), s * sin(phi), z) + w; return normalize(float3(h.xy * a, max(h.z, 1e-6)));
}
// Share of light one bounce off a perfect mirror-metal of this roughness returns (tabulated at start-up); the rest is given back as further bounces between the microscopic facets.
float singleBounce(float r, float nv) { Texture2D<float> t = ResourceDescriptorHeap[albI]; return t.SampleLevel(sClamp, float2(nv, r) * (31.0 / 32) + .5 / 32, 0); }
void ggx(float3 v, float3 l, float3 h, float2 a, out float f, out float pdf) { float d = D(h, a), lv = lam(v, a), ll = lam(l, a); f = d / ((1 + lv + ll) * 4 * v.z * l.z); pdf = d / ((1 + lv) * 4 * v.z); }
float4 lobeProb(Mat m, float nv) {
  float c = m.coat * schlick(.04, nv); float4 p; p.x = m.coat > 0 ? max(c, .12) : 0; float r = 1 - c, fs = schlick(m.f0, nv);
  p.y = r * m.metal * max(lum(m.base), .05); p.z = r * (1 - m.metal) * max(fs, .1); p.w = r * (1 - m.metal) * (1 - fs) * max(lum(m.base), .02); return p / dot(p, 1);
}
// Returns f * cos(l) and the density with which sampleBsdf would have picked l.
float3 evalBsdf(Mat m, float3 v, float3 l, out float pdf) {
  pdf = 0; if (v.z <= 1e-4 || l.z <= 1e-4) return 0; float3 h = normalize(v + l); float vh = saturate(dot(v, h)), f, p; float4 q = lobeProb(m, v.z); float3 o = 0; float att = 1;
  if (m.coat > 0) { float a = max(sq(m.coatRough), .0008); ggx(v, l, h, a.xx, f, p); o += m.coat * schlick(.04, vh) * f; pdf += q.x * p; att = (1 - m.coat * schlick(.04, v.z)) * (1 - m.coat * schlick(.04, l.z)); }
  if (m.metal > 0) { float3 F = schlick3(m.base, vh), k1 = 1 + m.base * (1 / singleBounce(m.rough, v.z) - 1), k2 = 1; float2 a = alphas(m.rough, m.aniso); ggx(v, l, h, a, f, p); float3 s = k1 * f * (1 - m.mix2); float sp = p * (1 - m.mix2);
    if (m.mix2 > 0) { a = alphas(m.rough2, m.aniso * .5); k2 += m.base * (1 / singleBounce(m.rough2, v.z) - 1); ggx(v, l, h, a, f, p); s += k2 * f * m.mix2; sp += p * m.mix2; } o += att * m.metal * F * s; pdf += q.y * sp; }
  if (m.metal < 1) { float a = max(sq(m.rough), .0012); ggx(v, l, h, a.xx, f, p); o += att * (1 - m.metal) * schlick(m.f0, vh) * f; pdf += q.z * p;
    o += att * (1 - m.metal) * m.base / PI * (1 - schlick(m.f0, v.z)) * (1 - schlick(m.f0, l.z)); pdf += q.w * l.z / PI; }
  return o * l.z;
}
float3 sampleBsdf(Mat m, float3 v) {
  float4 q = lobeProb(m, v.z); float r = rnd(); float2 u = rnd2(), a;
  if (r < q.x) a = max(sq(m.coatRough), .0008).xx; else if (r < q.x + q.y) { bool k = rnd() < m.mix2; a = alphas(k ? m.rough2 : m.rough, k ? m.aniso * .5 : m.aniso); } else if (r < q.x + q.y + q.z) a = max(sq(m.rough), .0012).xx;
  else { float s = sqrt(u.x), p = 2 * PI * u.y; return float3(s * cos(p), s * sin(p), sqrt(max(0, 1 - u.x))); }
  return reflect(-v, sampleH(v, a, u));
}
