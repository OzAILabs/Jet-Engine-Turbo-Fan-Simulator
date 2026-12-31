#pragma once
#include "gpu.h"
#include "mesh.h"
struct Frame { // must match FrameCB in shaders/common.hlsli
  v3 camP; float tanH; v3 camR; float aspect; v3 camU; float lensR; v3 camF; float focus;
  v3 pCamP; float pTanH; v3 pCamR; u32 W; v3 pCamU; u32 H; v3 pCamF; u32 frameNo;
  u32 spp, bounces, mode, seed, tlasI, vertI, idxI, instI, envI, cdfI, accumI, outI;
  float envInt, wet, fanBlur, envRot, exposure, bloom, grain, vignette; v3 whiteBal; float contrast;
  u32 gN, gA, gM, histC, histM, dnA, dnB, bloomI; float shiftX, shiftY, clampV, asphalt; u32 cdfW, cdfH, reset, moving, albI, tlasN1; float fan0, fan1;
  u32 tlasN2; float core0, core1, spin2; float blur2; u32 cutOn, sectMask, nLights; float heatK, tt3K, glow, time; u32 studio, pick, mouseX, mouseY; u32 pickI, fxOn, fxSrc, fxDst; v4 cutA[8], cutB[8], sect, lightP[4], lightC[4], fx[8]; float jitX, jitY; u32 outW, outH, lowW, lowH, cutGroups, oneScene; float dry, flown, haze; u32 noiseI; float flownStep, spare0, spare1, spare2; v4 spinP[16], spinD[16], ringA[48], ringB[48]; // see shaders/common.hlsli
};
// How the engine is shown. Everything here can change from one frame to the next.
struct View { u32 layers = L_ALL, ghost = 0; float open = 0, explode = 0; bool chevrons = false; float nearCut = 0; /* flat view: the picture starts this far from the eye */ int section = -1; float sectionAt = 0; bool sectionFlip = false; int pick = -1; bool studio = false, flying = false, noFuselage = false, noWing = false; u32 noStand = 0; /* bit k: the neighbour of prop group k is left out, because the eye is inside it */ std::vector<uint8_t> hide; int lostBlade = -1; float hurt = -42 * DEG; }; // hurt: angle round the engine where the damage is // open: 0 closed .. 1 cutaway; section: 0 x, 1 y, 2 z
struct Pose { bool on = false; M34 m, prev; };   // a part that has come loose: where it is now and where it was a frame ago
struct Camera { v3 pos{-9, 2, 6}, at{0, 0, 0}; float fov = 30, roll = 0, focus = 0, fstop = 8, shiftX = 0, shiftY = 0; }; // fov: horizontal degrees; focus 0 = the point looked at
enum SkyKind { SKY_RAMP, SKY_WHITE, SKY_SUN, SKY_FURNACE, SKY_STUDIO, SKY_NIGHT, SKY_FLIGHT, SKY_KINDS };
struct Look { SkyKind sky = SKY_RAMP; float wet = .5f, asphalt = 0, exposure = 1, bloom = .035f, grain = .008f, vignette = .35f, contrast = 1.38f; v3 wb{1, 1, 1}; int bounces = 9; float clampV = 24; u32 mode = 0; };
// Broken parts flying, falling and lying about.
struct Renderer;
struct Wreckage { struct Bit { int part; v3 c, p, v, ax; float ang, w, wait; bool loose, down; }; std::vector<Bit> bits; int kind = 0; float t = 0; void start(Renderer& r, int kind, float side, float n1); void step(Renderer& r, float dt, bool ground); void clear(Renderer& r); bool moving() const; };
struct Turn { float prev = 0, a0 = 0, a1 = 0; bool fast = false; }; // a spool's angle a frame ago, and from shutter opening to closing; fast: too quick for the eye to follow
struct Whirl { bool on = false; double fan = 0; float step = 0, s1 = 0, s2 = 0; }; // the spools at their true speed: where the fan stands (turns), its step since the last frame less whole blades, and how far each spool turns while one frame is shown (radians)
struct FlowS { v4 a, c; }; struct FlowP { u32 kind, first, count, start; float speed, size, len, phase; }; // see shaders/flow.hlsl
enum FlowMask { FL_GAS = 1, FL_OIL = 2, FL_FUEL = 4, FL_AIR = 8 };
struct EngineSim;
struct Renderer {
  Gpu g; Scene sc; Frame f{}; ComPtr<ID3D12PipelineState> pt, post, dn, uip; Tex noisy, gn[2], ga, gm[2], hist[2], mom[2], tmp[2], show[2], mixd, longx; int flip = 0, shown = 0; bool haveHist = false, everShown = false; u32 rtBase = 0; Tex envs[SKY_KINDS], puffs; Buf cdfs[SKY_KINDS]; Buf verts, idx, inst, cb, scratch, tlas[3], tlasUp, pickRb; std::vector<Buf> blas; std::vector<u32> vo, io; Tex accum, out, bloom, alb, pickT, screen, letters; View view; std::vector<Pose> pose; Wreckage wreck; double n1Turns = 0, n2Turns = 0; Whirl whirl; bool fanBlurred = false, oneScene = false; /* the other engine's fan shows as a disc */ int hovered = -1; v3 hoverAt{}; int skyNow = -1; u32 samples = 0; double gpuMs = 0;
  void init(const std::string& root, bool debug); void resize(u32 w, u32 h, u32 screenW = 0, u32 screenH = 0); /* the picture may be drawn smaller than the window and enlarged */ void fresh() { haveHist = everShown = false; samples = 0; } /* forget earlier frames: the light or the place has changed */ void sky(SkyKind k);
  void camera(const Camera& c); void look(const Look& l);
  void accumulate(u32 spp, Turn n1, Turn n2, bool reset);
  // One live frame: spp paths per pixel, filtered. still: samples also pile up into the long exposure, which takes over as it clears.
  void live(u32 spp, Turn n1, Turn n2, bool camMoved, bool still);
  void flows(const EngineSim& s, u32 mask, int colour, float dt); // air, oil and fuel as moving specks; colour: 0 temperature, 1 pressure, 2 speed
  void effects(const EngineSim& s, bool dramatic, float dt);     // fire, smoke, exhaust, mist, and the light they throw
  Tex& finished() { return fxT; }                                // the picture with its effects, before tone and colour
  bool lively() const { return fxLive; }                         // something is moving even though the engine and camera are not
  void develop(bool fromLive = false); void save(const std::string& png);
public: void overlay(u32 srv) { dispatch(uip.Get(), {srv, out.srv, screen.uav[0]}, screen.w, screen.h); } // enlarges the picture if need be and lays the panels over it
  void place(bool first = false); // puts every part where it belongs for this frame
private: u32 outW = 0, outH = 0, jitN = 0; template <class T> void full(T go) { u32 w = f.W, h = f.H; f.W = outW; f.H = outH; go(); f.W = w; f.H = h; } /* passes at the size of the window */ void fxPass(u32 src, u32 depth, bool smear = false); void guides(); Tex fxT, fxV, spun[2], spunV[2], behind[2], layer[3]; int stillAt = 0; bool wasSmear = false; std::vector<std::vector<Rung>> bladesOf; Buf flowS, flowP; ComPtr<ID3D12PipelineState> fxp, flp; u32 flowN = 0, flowTotal = 0; bool fxLive = false; u32 steady = 0; public: bool changed = false; /* parts came or went this frame */ private: float litBefore[2]{}; /* frames since the light last changed: then more of the past may be kept */ float flowClock = 0, flash = 0; int bangsSeen = 0; void dispatch(ID3D12PipelineState* p, std::initializer_list<u32> c, u32 w, u32 h); void liveTargets(); u32 cbAt = 0; v3 lastP{}, lastR{}, lastU{}, lastF{}; float lastT = 0;
};
void savePng(const std::string& path, const uint8_t* rgba, u32 w, u32 h);
