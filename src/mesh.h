// Triangle meshes and the surface builders the engine parts are made from.
#pragma once
#include "math.h"
#include <functional>
#include <map>
#include <string>
// Material numbers; shaders/materials.hlsli gives each its look. Keep both lists in step.
enum Mat : u32 { M_BLADE = 1, M_SPINNER, M_HUB, M_LIP, M_BARREL, M_DARKRING, M_ABRADE, M_COWL, M_GROUND, M_OGV, M_BOLT, M_SLAT, M_WING, M_FUSELAGE, M_SEAL, M_DARK, M_CORE, M_BRASS, M_EDGESEAL, M_GREY,
  M_TI, M_STEEL, M_NICKEL, M_HOTNI, M_TBC, M_ALU, M_ALUDARK, M_KEVLAR, M_PRIMER, M_HONEY, M_SHAFT, M_BALL, M_BRONZE, M_GEAR, M_HOSE, M_BRAID, M_SLEEVE, M_BLACKBOX, M_YELLOW, M_BLUEBAND, M_ORANGEBAND, M_REDBAND, M_CONDUIT, M_DUCT, M_FOIL, M_GLASS, M_LINERHOT, M_FLOOR, M_EXIT, M_TAIL, M_TIRE, M_GEARLEG, M_BRACE, M_LAMP, M_PYLON, M_DISC, M_GLASSWALL, M_CLAD, M_CONCRETE, M_ROOF, M_FACADE, M_JET, M_LEAF, M_BARK, M_VEHICLE, M_LIGHT, M_SIGN, M_BLADEGRASS };
struct Vtx { v3 p, n, t; v2 uv; u32 mat; }; // 48 bytes, same as in the shaders
struct Mesh { std::vector<Vtx> v; std::vector<u32> i; size_t tris() const { return i.size() / 3; } void add(const Mesh& o, const M34& x = {}); };
struct SP { v3 p; v2 uv; };                  // a surface sample: position and surface coordinates (metres or radians, per material)
typedef std::function<SP(float, float)> Surf; // u,v in 0..1
typedef std::function<v2(float)> Prof;        // a profile {x, r}, u in 0..1
void patch(Mesh& m, int nu, int nv, u32 mat, const Surf& f, bool flip = false);
// Surface of revolution about the engine axis. prof(u) gives {x, r}; uv = {signed arc length from u0, angle}.
void lathe(Mesh& m, int nu, int nth, u32 mat, const Prof& prof, bool flip = false, float s0 = 0);
void ring(Mesh& m, int nth, u32 mat, v2 a, v2 b, bool flip = false, int nu = 2); // straight band from {x,r} to {x,r}
void bolt(Mesh& m, v3 at, v3 axis, float r, float h, u32 mat);                    // domed fastener with a washer and a drive recess
// ---- closed solids: every one is watertight with its normals outwards, so a cut through it can be filled in -----------------
struct PP { float x, r, bev = .0014f; u32 mat = 0; };                              // outline corner {x, r}, its rounding, and the material of the side that starts here (0: the default)
void turn(Mesh& m, u32 mat, std::vector<PP> p, int nth = 192, const M34& at = {}, float a0 = 0, float a1 = 2 * PI); // closed outline turned about x; part turns get flat ends
// A sheet of thickness t: prof is its outside face, the thickness goes to the right-hand side of the direction of travel (inwards for a profile that runs aft).
void sheet(Mesh& m, u32 out, u32 in, const Prof& prof, float t, int nu, int nth, float s0 = 0, float a0 = 0, float a1 = 2 * PI);
void box(Mesh& m, u32 mat, const M34& at, v3 half, float rad = .004f, int seg = 3);     // rounded box
void rod(Mesh& m, u32 mat, v3 a, v3 b, float r0, float r1 = -1, int n = 20);             // straight round bar or cone with bevelled ends
std::vector<v3> pipe(Mesh& m, u32 mat, const std::vector<v3>& pts, float r, int n = 14, bool closed = false, int per = 8); // smooth tube through points; gives back the curve its middle follows
struct PipeEnd { const Mesh* m; u32 v0, v1; v3 p; float r; }; extern std::vector<PipeEnd> pipeEnds; // every open end of a pipe or wire, and which corners belong to the pipe itself: partcheck looks whether it is joined to something
struct Tube { const Mesh* m; std::vector<v3> c; float r; bool closed; }; extern std::vector<Tube> tubes; // the middle line of every pipe and longer bar: partcheck looks whether two run through each other
struct Rung { const Mesh* m; v3 p, d; float a0, a1, r0, r1; int n; }; extern std::vector<Rung> rungs; // every ring of blades, teeth or balls: the axis through p along d, the space it sweeps (along the axis and in radius) and how many there are; the picture smears them by how far they turned
extern std::map<std::string, std::vector<v3>> courses; // middle lines of the pipes whose contents are shown moving, so that the specks follow the metal
void ball(Mesh& m, u32 mat, v3 c, float r, int n = 16);
void prism(Mesh& m, u32 mat, const M34& at, const std::vector<v2>& outline, float depth, float bev = .001f); // flat outline (local y,z) with depth along local x
void gear(Mesh& m, u32 mat, const M34& at, float pitchR, int teeth, float width, float bore, float helix = 0);
void flange(Mesh& m, u32 mat, float x, float r, float h, float w, int bolts, float br = .0042f, int nth = 192); // a bolted joint round a case
M34 mul(const M34& a, const M34& b); M34 at(v3 p); M34 frameX(v3 p, v3 dirX, v3 up = {0, 1, 0}); // frameX: local x along dirX
// ---- aerofoils --------------------------------------------------------------------------------------------------------------
// turnDeg: how far the row bends the air (negative for turbines). Positive stagger leads into the direction the engine turns (+angle, anticlockwise from the front).
struct Foil { float r, x, chord, stag, turnDeg, thick, th = 0; };                      // one section: x is the front edge
struct Row { int n; Foil root, tip; u32 mat; int ns = 10, nc = 15; float bow = 0; float phase = 0; bool caps = true; float (*in)(float) = nullptr; float (*out)(float) = nullptr; float gapIn = 0, gapOut = 0; }; // in, out: the walls the blade runs between; then Foil::r is not used
void blades(Mesh& m, const Row& r);
// ---- the engine as a set of parts --------------------------------------------------------------------------------------------
enum Layer : u32 { L_NACELLE = 1, L_STRUCT = 2, L_ROTOR = 4, L_STATOR = 8, L_COMB = 16, L_NOZZLE = 32, L_BEARING = 64, L_GEARBOX = 128, L_FUEL = 256, L_AIR = 512, L_ELEC = 1024, L_DETAIL = 2048, L_WORLD = 1u << 16, L_STUDIO = 1u << 17, L_PROP = 1u << 18, /* the airport: shown through Scene::props */ L_ALL = 4095 };
enum Spin { S_FIX, S_N1, S_N2 };
enum Cut { C_NONE, C_NACELLE, C_CORECOWL, C_CASE, C_LINER, C_VANE, C_ROTOR, C_KINDS };  // which part of the cutaway opening removes it
const float CUT_FROM[C_KINDS] = {0, -38, -46, -26, -12, -26, 0}, CUT_TO[C_KINDS] = {0, 100, 112, 92, 78, 92, 0}; // the opening of the cutaway, in degrees round the axis: wider on the outside so the layers show as steps
enum Module { MO_INLET, MO_FAN, MO_FANCASE, MO_FANCOWL, MO_REVERSER, MO_BOOSTER, MO_FRAME, MO_HPC, MO_COMB, MO_HPT, MO_LPT, MO_TRF, MO_NOZZLE, MO_CORECOWL, MO_GEARBOX, MO_LPSHAFT, MO_HPSHAFT, MO_WORLD, MO_COUNT };
struct Part { std::string id, name; u32 layer; int module, spin, cut; bool solid = true; Mesh m; v3 axP{}, axD{}; float gearRatio = 0; int copies = 1; M34 home{}; }; // home: where a part of the aircraft stands // gearRatio: turns per N2 turn about its own axis
struct Prop { int part; M34 m; u32 look, group; }; // a thing standing about on the airport; look: which colours, group 1: part of the terminal, 2 to 4: a neighbouring aircraft; each hidden when the eye is inside it
struct Scene { std::vector<Part> parts; std::vector<Prop> props; Part& add(const char* id, const char* name, u32 layer, int module, int spin, int cut, bool solid = true) { parts.push_back({id, name, layer, module, spin, cut, solid}); return parts.back(); } int find(const std::string& id) const { for (size_t k = 0; k < parts.size(); k++) if (parts[k].id == id) return int(k); return -1; } };
void buildScene(Scene& s); void buildNacelle(Scene& s); void buildCore(Scene& s); void buildExternals(Scene& s); void buildAircraft(Scene& s); void buildGround(Scene& s); void buildWorld(Scene& s); M34 secondEngine(); bool atWing(v3 p, bool flying); bool atBody(v3 p, float room); // where the engine on the other wing is, seen from this one
 void buildWreckage(Scene& s);
const int BLADES = 22;
// ---- the lines the air follows, shared by every builder ------------------------------------------------------------------------
float ductR(float x);     // outside wall of the fan duct
float coreCowlR(float x); // inside wall of the fan duct: splitter, fan frame hub, core cowl
float caseR(float x);     // outside of the core engine's casings
float flowO(float x); float flowI(float x); // outer and inner wall of the core air path
float outerR(float x); float innerR(float x); float hubR(float x);
