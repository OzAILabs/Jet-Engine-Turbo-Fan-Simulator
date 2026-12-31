// The engine's shape. Dimensions: fan diameter 3.25 m, 22 blades [TCDS]; the rest is read off public
// photographs of the GE90-115B and is an estimate, not a drawing. x = 0 is the blade leading edge at the hub.
#include "mesh.h"
static const float RT = 1.628f, RH = .47f; // blade tip and (buried) root radius
float hubR(float x) { static Curve c{{-.075f, .487f}, {0, .505f}, {.2f, .555f}, {.42f, .612f}, {.7f, .645f}}; return c(x); }

// ---- fan blade ----------------------------------------------------------------------------------------------------------
// s: 0 root .. 1 tip. The front edge's S-curve is traced from two head-on photographs (angle ahead of the root, degrees).
struct Section { float r, xle, thle, chord, stagger, camber, thick; };
static Section bladeAt(float s) {
  static Curve lean{{0, 0}, {.13f, 2.6f}, {.26f, 5.6f}, {.40f, 7.7f}, {.53f, 7.1f}, {.65f, 5.4f}, {.78f, 4.1f}, {.88f, 4.4f}, {1, 5.9f}};
  static Curve sweep{{0, .03f}, {.2f, -.01f}, {.45f, -.066f}, {.68f, -.098f}, {.84f, -.082f}, {1, -.012f}};
  static Curve chord{{0, .39f}, {.3f, .455f}, {.6f, .54f}, {.82f, .585f}, {1, .565f}};
  static Curve stag{{0, 6}, {.2f, 22}, {.4f, 36}, {.6f, 47}, {.8f, 56}, {1, 62.5f}};
  static Curve camb{{0, 58}, {.25f, 40}, {.5f, 22}, {.75f, 10}, {1, 5}};
  static Curve thk{{0, .105f}, {.25f, .066f}, {.5f, .042f}, {.75f, .031f}, {1, .025f}};
  return {lerp(RH, RT, s), sweep(s), lean(s) * DEG, chord(s), stag(s) * DEG, camb(s) * DEG, thk(s)};
}
static float halfThick(float c, float t) { return t / .2f * (.2969f * sqrtf(std::max(c, 0.f)) - .1260f * c - .3516f * c * c + .2843f * c * c * c - .1036f * c * c * c * c) * .82f; }
// side: +1 suction (faces forward), -1 pressure
static v3 bladePoint(const Section& q, float c, float half) {
  float d = c * q.chord, cz = cosf(q.stagger), sz = sinf(q.stagger), off = (q.camber * .5f * c * (1 - c) + half) * q.chord;
  float ax = d * cz - sz * off, tn = -d * sz - cz * off; return cyl(q.xle + ax, q.r, q.thle + tn / q.r);
}
static void buildBlade(Mesh& m) {
  const int NS = 260, NC = 220;
  // Around the section: phi -pi..pi with 0 at the front edge, so the nose is smooth. uv = {span 0..1, distance from the front edge along the skin (+ suction, - pressure)}
  patch(m, NS, NC, M_BLADE, [](float u, float w) {
    float s = u, phi = (w * 2 - 1) * PI; phi = PI * sinf(phi * .5f) * .35f + phi * .65f; // denser near the edges
    Section q = bladeAt(s); float sn = sinf(phi * .5f), c = sn * sn, h = halfThick(c, q.thick); return SP{bladePoint(q, c, sn < 0 ? -h : h), {s, c * q.chord * (sn < 0 ? -1.f : 1.f)}};
  }, true);
  patch(m, NC / 2, 2, M_BLADE, [](float u, float w) { Section q = bladeAt(1); float phi = u * PI; phi = PI * sinf(phi * .5f) * .35f + phi * .65f; float sn = sinf(phi * .5f), c = sn * sn, h = halfThick(c, q.thick); return SP{bladePoint(q, c, lerp(-h, h, w)), {1, c * q.chord * (w * 2 - 1)}}; });
}
// ---- everything on the fan's shaft ahead of the booster ------------------------------------------------------------------
static float spinnerR(float x) { float d = std::max(0.f, x + .805f), t = d / .73f, g = .487f * (1.42f * t - .42f * t * t); return sqrtf(g * g + 2 * .013f * d * std::max(0.f, 1 - t)); } // a cone with a small round nose that flattens towards its base
static void buildFan(Scene& s) {
  { Part& p = s.add("blade", "Fan blade", L_ROTOR, MO_FAN, S_N1, C_NONE); p.copies = BLADES; buildBlade(p.m); // carbon-fibre blade; its root carries on down into the disk as a dovetail
    patch(p.m, 110, 2, M_BLADE, [](float u, float w) { Section q = bladeAt(0); float phi = u * PI; phi = PI * sinf(phi * .5f) * .35f + phi * .65f; float sn = sinf(phi * .5f), c = sn * sn, h = halfThick(c, q.thick); return SP{bladePoint(q, c, lerp(-h, h, w)), {0, c * q.chord * (w * 2 - 1)}}; }, true);
    Rung g{&p.m, {}, {1, 0, 0}, 1e9f, -1e9f, .42f, 0, BLADES}; for (auto& v : p.m.v) { const float r = hypotf(v.p.y, v.p.z); if (r < .55f) continue; g.a0 = std::min(g.a0, v.p.x); g.a1 = std::max(g.a1, v.p.x); g.r1 = std::max(g.r1, r); } rungs.push_back(g); }
  { Part& p = s.add("spinner", "Spinner", L_ROTOR, MO_FAN, S_N1, C_ROTOR); sheet(p.m, M_SPINNER, M_GREY, [](float u) { float t = u * u; float x = lerp(-.8049f, -.082f, t); return v2{x, std::max(spinnerR(x), .0005f)}; }, .009f, 240, 360);
    turn(p.m, M_SEAL, {{-.084f, .455f}, {-.076f, .455f}, {-.076f, .4865f}, {-.079f, .479f, .0003f}, {-.082f, .4835f}, {-.084f, .4835f}}, 360); turn(p.m, M_ALU, {{-.12f, .395f}, {-.085f, .395f}, {-.085f, .47f}, {-.10f, .47f}, {-.10f, .41f}, {-.12f, .41f}}, 240);
    for (int k = 0; k < 44; k++) { float a = (k + .5f) / 44 * 2 * PI, x = -.112f, r = spinnerR(x), e = .004f; v3 n = norm(cross(cyl(0, 1, a + PI / 2), cyl(e, spinnerR(x + e), a) - cyl(-e, spinnerR(x - e), a))); if (dot(n, cyl(0, 1, a)) < 0) n = -n; bolt(p.m, cyl(x, r - .0005f, a), n, .0062f, .0055f, M_BOLT); } }
  if (int k = s.find("spinner"); k >= 0) { int n = 0; float x = 0, q = 0; for (auto& v : s.parts[k].m.v) if (v.mat == M_BOLT) { n++; x += v.p.x; q += hypotf(v.p.y, v.p.z); } if (n) rungs.push_back({&s.parts[k].m, {}, {1, 0, 0}, x / n - .012f, x / n + .012f, q / n - .012f, q / n + .012f, 44}); } // its ring of screws, for the smear at speed
  { Part& p = s.add("platforms", "Blade platforms", L_ROTOR, MO_FAN, S_N1, C_ROTOR); sheet(p.m, M_HUB, M_GREY, [](float u) { float x = lerp(-.076f, .70f, u); return v2{x, hubR(x)}; }, .008f, 60, 360); }
  { Part& p = s.add("fandisk", "Fan disk", L_ROTOR, MO_FAN, S_N1, C_ROTOR); // titanium, three webs under a broad rim that holds the blade roots
    turn(p.m, M_TI, {{-.055f, .405f, .004f}, {-.055f, .462f, .004f}, {.44f, .528f, .004f}, {.44f, .47f, .004f}, {.385f, .455f, .006f}, {.372f, .30f, .008f}, {.40f, .27f, .006f}, {.40f, .205f, .006f}, {.32f, .205f, .006f}, {.32f, .27f, .006f}, {.348f, .30f, .008f}, {.342f, .448f, .01f}, {.20f, .428f, .01f}, {.193f, .29f, .008f}, {.225f, .255f, .006f}, {.225f, .185f, .006f}, {.125f, .185f, .006f}, {.125f, .255f, .006f}, {.157f, .29f, .008f}, {.15f, .422f, .01f}, {.045f, .408f, .01f}, {.035f, .30f, .008f}, {.06f, .265f, .006f}, {.06f, .20f, .006f}, {-.03f, .20f, .006f}, {-.03f, .265f, .006f}, {-.005f, .30f, .008f}, {-.012f, .405f, .006f}}, 300);
    Mesh d; prism(d, M_BLADE, at({-.03f, 0, 0}), {{.418f, -.022f}, {.418f, .022f}, {.436f, .034f}, {.458f, .022f}, {.476f, .020f}, {.476f, -.020f}, {.458f, -.022f}, {.436f, -.034f}}, .44f, .002f); for (int k = 0; k < BLADES; k++) p.m.add(d, spinX(k * 2 * PI / BLADES + PI / 2 - 14 * DEG)); }
}
// ---- the lines the air follows ---------------------------------------------------------------------------------------------
// Fan duct and cowl lines are read off photographs; the core path keeps the areas the cycle needs (see docs/MODEL.md). [EST]
extern const float XH = -1.52f, RHL = 1.795f, AI = .56f, BI = .212f, AO = 1.35f, BO = .222f; // inlet highlight and the two lip ellipses
float innerR(float x) { float a = acosf(clampf(1 - (x - XH) / AI, -1, 1)); static Curve back{{XH + AI, RHL - BI}, {-.72f, 1.5915f}, {-.42f, 1.618f}, {-.2f, 1.6335f}, {.2f, 1.636f}}; return x < XH + AI ? RHL - BI * sinf(a) : back(x); }
float outerR(float x) { float a = acosf(clampf(1 - (x - XH) / AO, -1, 1)); static Curve back{{XH + AO, RHL + BO}, {.6f, 2.040f}, {1.4f, 2.040f}, {2.3f, 1.995f}, {3.2f, 1.890f}, {4.05f, 1.735f}}; return x < XH + AO ? RHL + BO * sinf(a) : back(x); }
float ductR(float x) { static Curve c{{.52f, 1.636f}, {1.0f, 1.64f}, {1.7f, 1.66f}, {2.6f, 1.70f}, {3.3f, 1.725f}, {4.05f, 1.705f}}; return c(x); }
float coreCowlR(float x) { static Curve c{{1.075f, .958f}, {1.5f, .975f}, {2.0f, 1.00f}, {2.6f, 1.11f}, {3.2f, 1.195f}, {3.8f, 1.215f}, {4.4f, 1.175f}, {5.2f, 1.03f}, {5.85f, .885f}}; return c(x); }
float caseR(float x) { static Curve c{{.80f, .925f}, {1.6f, .85f}, {1.95f, .80f}, {2.05f, .53f}, {2.4f, .50f}, {2.8f, .455f}, {3.1f, .44f}, {3.25f, .46f}, {3.36f, .60f}, {3.80f, .60f}, {3.88f, .575f}, {4.22f, .585f}, {4.3f, .655f}, {4.6f, .79f}, {4.9f, .895f}, {5.22f, .955f}, {5.5f, .945f}}; return c(x); }
float flowO(float x) { static Curve c{{.80f, .905f}, {1.0f, .893f}, {1.3f, .856f}, {1.6f, .80f}, {1.75f, .725f}, {1.9f, .585f}, {2.05f, .47f}, {2.4f, .447f}, {2.8f, .405f}, {3.22f, .365f}, {3.36f, .385f}, {3.80f, .505f}, {4.18f, .53f}, {4.3f, .60f}, {4.6f, .735f}, {4.9f, .845f}, {5.22f, .92f}, {5.5f, .91f}, {5.85f, .87f}}; return c(x); }
float flowI(float x) { static Curve c{{.80f, .632f}, {1.0f, .655f}, {1.3f, .672f}, {1.6f, .668f}, {1.75f, .60f}, {1.9f, .42f}, {2.05f, .24f}, {2.25f, .29f}, {2.5f, .325f}, {2.8f, .340f}, {3.22f, .342f}, {3.36f, .335f}, {3.80f, .405f}, {4.18f, .40f}, {4.3f, .435f}, {4.6f, .50f}, {4.9f, .545f}, {5.22f, .565f}, {5.5f, .60f}, {5.85f, .655f}}; return c(x); }
void buildGround(Scene& s) {
  auto slab = [&](const char* id, const char* nm, u32 layer, u32 mat, float G, float E) { Part& p = s.add(id, nm, layer, MO_WORLD, S_FIX, C_NONE, false); p.m.v = {{{-E, G, -E}, {0, 1, 0}, {1, 0, 0}, {-E, -E}, mat}, {{E, G, -E}, {0, 1, 0}, {1, 0, 0}, {E, -E}, mat}, {{E, G, E}, {0, 1, 0}, {1, 0, 0}, {E, E}, mat}, {{-E, G, E}, {0, 1, 0}, {1, 0, 0}, {-E, E}, mat}}; p.m.i = {0, 2, 1, 0, 3, 2}; };
  slab("ground", "Ramp", L_WORLD, M_GROUND, -2.98f, 9000); slab("floor", "Studio floor", L_STUDIO, M_FLOOR, -2.98f, 400);
}
void buildScene(Scene& s) { s.parts.reserve(800); buildFan(s); buildNacelle(s); buildCore(s); buildExternals(s); buildAircraft(s); buildGround(s); buildWreckage(s); buildWorld(s); }
