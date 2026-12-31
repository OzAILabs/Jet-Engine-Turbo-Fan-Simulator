// Shared by every shader. FrameCB must match struct Frame in src/render.h.
cbuffer FrameCB : register(b0) {
  float3 camP; float tanH; float3 camR; float aspect; float3 camU; float lensR; float3 camF; float focus;
  float3 pCamP; float pTanH; float3 pCamR; uint W; float3 pCamU; uint H; float3 pCamF; uint frameNo;
  uint spp, bounces, mode, seed; uint tlasI, vertI, idxI, instI; uint envI, cdfI, accumI, outI;
  float envInt, wet, fanBlur, envRot; float exposure, bloom, grain, vignette; float3 whiteBal; float contrast;
  uint gN, gA, gM, histC; uint histM, dnA, dnB, bloomI; float shiftX, shiftY, clampV, asphalt; uint cdfW, cdfH, reset, moving; uint albI, tlasN1; float fan0, fan1;
  uint tlasN2; float core0, core1, spin2; float blur2; uint cutOn, sectMask, nLights; float heatK, tt3K, glow, time; uint studio, pick, mouseX, mouseY; uint pickI, fxOn, fxSrc, fxDst;
  float4 cutA[8], cutB[8], sect, lightP[4], lightC[4], fx[8]; float2 jit; uint2 outSize, lowSize; uint cutGroups, oneScene; float dry, flown, haze; uint noiseI; float flownStep; float3 spare0; float4 spinP[16], spinD[16], ringA[48], ringB[48]; /* what turns at its true speed. spinP: a point on the axis of each class, how far (radians) its surface is smeared; spinD: the axis; ringA: a ring of blades: from, to along the axis, inner, outer radius; ringB: its class, its smear; spare0.y: how far the paint on the spinner is smeared; spare0.z: number of rings */ // jit: where in its pixel this frame looks; outSize: the window; lowSize: the picture the light is worked out for; dry: how far the engine has dried the ground under its inlet; flown: metres travelled in flight (0: on the ground), flownStep since the last frame; noiseI: the cloud pattern; haze: how fast distance pales, per metre; cutGroups: which groups of cut parts exist, 8 bits for each of the three structures. // cutA, cutB: two half-spaces whose overlap is cut away, per kind of part; lightP: x place on the axis, y height, z side, w ring radius about the axis; lightC: colour, size
};
cbuffer Push : register(b1) { uint4 push[4]; };
SamplerState sWrap : register(s0); SamplerState sClamp : register(s1); SamplerState sTile : register(s2); // sWrap repeats sideways only, sTile in every direction
static const float PI = 3.14159265358979;
struct Vtx { float3 p, n, t; float2 uv; uint mat; };
struct Inst { uint vOff, iOff, flags, part; float4 prev[3]; }; // flags: 1 solid, 2 glass, 4 on the N1 spool, 8 on the N2 spool, 16 bladed rotor, 32 fan blade, 64 a turning part, 128 spins too fast to follow, 8.. cut kind
float sq(float x) { return x * x; }
float wrapPi(float a) { return a - 2 * PI * floor((a + PI) / (2 * PI)); }
float lum(float3 c) { return dot(c, float3(.2126, .7152, .0722)); }
float remap(float a, float b, float x) { return saturate((x - a) / (b - a)); }
// ---- random numbers -----------------------------------------------------------------------------------------------------
static uint rngS;
uint pcg(uint v) { uint s = v * 747796405u + 2891336453u; uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (w >> 22u) ^ w; }
void rngInit(uint2 px, uint n) { rngS = pcg(px.x + pcg(px.y + pcg(n))); }
float rnd() { rngS = rngS * 747796405u + 2891336453u; uint w = ((rngS >> ((rngS >> 28u) + 4u)) ^ rngS) * 277803737u; w = (w >> 22u) ^ w; return min(w * 2.3283064365387e-10, .99999994); }
float2 rnd2() { float a = rnd(); return float2(a, rnd()); }
// ---- noise --------------------------------------------------------------------------------------------------------------
float h31(int3 p) { uint h = pcg(uint(p.x) + pcg(uint(p.y) + pcg(uint(p.z)))); return h * 2.3283064365387e-10; }
float h21(int2 p) { return pcg(uint(p.x) + pcg(uint(p.y) + 77u)) * 2.3283064365387e-10; }
// value noise in -1..1 (x) and its gradient (yzw)
float4 noised(float3 x) {
  int3 p = int3(floor(x)); float3 w = x - floor(x), u = w * w * w * (w * (w * 6 - 15) + 10), du = 30 * w * w * (w * (w - 2) + 1);
  float a = h31(p), b = h31(p + int3(1, 0, 0)), c = h31(p + int3(0, 1, 0)), d = h31(p + int3(1, 1, 0)), e = h31(p + int3(0, 0, 1)), f = h31(p + int3(1, 0, 1)), g = h31(p + int3(0, 1, 1)), h = h31(p + int3(1, 1, 1));
  float k0 = a, k1 = b - a, k2 = c - a, k3 = e - a, k4 = a - b - c + d, k5 = a - c - e + g, k6 = a - b - e + f, k7 = -a + b + c - d + e - f - g + h;
  return float4(-1 + 2 * (k0 + k1 * u.x + k2 * u.y + k3 * u.z + k4 * u.x * u.y + k5 * u.y * u.z + k6 * u.z * u.x + k7 * u.x * u.y * u.z),
    2 * du * float3(k1 + k4 * u.y + k6 * u.z + k7 * u.y * u.z, k2 + k5 * u.z + k4 * u.x + k7 * u.z * u.x, k3 + k6 * u.x + k5 * u.y + k7 * u.x * u.y));
}
float noise(float3 x) { return noised(x).x; }
static int finest = 9; // soft reflections do not need the finest layers of a pattern
float fbm(float3 x, int o) { o = min(o, finest); float s = 0, a = .5; for (int i = 0; i < o; i++) { s += a * noise(x); x = x.yzx * 2.03 + 17.1; a *= .5; } return s; } // about -1..1
// ---- colour -------------------------------------------------------------------------------------------------------------
float3 srgbOetf(float3 c) { return select(c <= .0031308, c * 12.92, 1.055 * pow(max(c, 0), 1 / 2.4) - .055); }
void basis(float3 n, out float3 t, out float3 b) { float s = n.z >= 0 ? 1 : -1, a = -1 / (s + n.z), c = n.x * n.y * a; t = float3(1 + s * n.x * n.x * a, s * c, -s * n.x); b = float3(c, s + n.y * n.y * a, -n.y); }
// Colour of glowing metal at a temperature in kelvin; 1 = an overcast sky (about 5,000 cd/m2).
float3 glowOf(float T) { return T < 700 ? 0 : 6.3e5 * exp(-float3(23590, 26160, 30940) * (1 / T - 1.0 / 6500)); }
