// What every surface is made of. Coordinates are metres on the real part, so scratches, screws and seams keep their true size.
static const uint M_BLADE = 1, M_SPINNER = 2, M_HUB = 3, M_LIP = 4, M_BARREL = 5, M_DARKRING = 6, M_ABRADE = 7, M_COWL = 8, M_GROUND = 9, M_OGV = 10, M_BOLT = 11, M_SLAT = 12, M_WING = 13, M_FUSELAGE = 14, M_SEAL = 15, M_DARK = 16, M_CORE = 17, M_BRASS = 18, M_EDGESEAL = 19, M_GREY = 20,
  M_TI = 21, M_STEEL = 22, M_NICKEL = 23, M_HOTNI = 24, M_TBC = 25, M_ALU = 26, M_ALUDARK = 27, M_KEVLAR = 28, M_PRIMER = 29, M_HONEY = 30, M_SHAFT = 31, M_BALL = 32, M_BRONZE = 33, M_GEAR = 34, M_HOSE = 35, M_BRAID = 36, M_SLEEVE = 37, M_BLACKBOX = 38, M_YELLOW = 39, M_BLUEBAND = 40, M_ORANGEBAND = 41, M_REDBAND = 42, M_CONDUIT = 43, M_DUCT = 44, M_FOIL = 45, M_GLASS = 46, M_LINERHOT = 47, M_FLOOR = 48, M_EXIT = 49,
  M_TAIL = 50, M_TIRE = 51, M_GEARLEG = 52, M_BRACE = 53, M_LAMP = 54, M_PYLON = 55, M_DISC = 56, M_GLASSWALL = 57, M_CLAD = 58, M_CONCRETE = 59, M_ROOF = 60, M_FACADE = 61, M_JET = 62, M_LEAF = 63, M_BARK = 64, M_VEHICLE = 65, M_LIGHT = 66, M_SIGN = 67, M_BLADEGRASS = 68;
struct Hit { float3 p, n, t, o; float2 uv; uint mat; float dist, pix; }; // p world, o object space, pix: metres one pixel covers here
float3 bump(float3 n, float3 g, float amp) { return normalize(n - amp * (g - n * dot(g, n))); }
float line1(float d, float w, float pix) { float e = max(pix * .5, w * .15); return saturate((w * .5 + e - abs(d)) / (2 * e)) * min(1, w / max(pix, 1e-6)); } // a line of width w that fades, not flickers, when it is thinner than a pixel
// A row of flush fasteners: along = distance along the row, across = distance from it.
float dots(float along, float across, float step, float r, float pix) { float a = (frac(along / step) - .5) * step, d = sqrt(a * a + across * across), e = max(pix * .5, r * .15); return saturate((r + e - d) / (2 * e)); }
float wrapA(float a) { return a - 2 * PI * floor((a + PI) / (2 * PI)); }
Mat base0(Hit h) { Mat m = (Mat)0; m.base = .5; m.rough = .5; m.rough2 = .5; m.f0 = .04; m.coatRough = .05; m.n = h.n; m.t = h.t; return m; }

void mBlade(Hit h, inout Mat m) {
  float s = h.uv.x, d = abs(h.uv.y); bool front = h.uv.y >= 0; float w = front ? lerp(.024, .074, pow(saturate(s), .85)) + .012 * smoothstep(.75, 1, s) : lerp(.018, .042, s); w += .0012 * noise(float3(s * 9, 3, 1));
  float e = max(h.pix * .5, .0004), ti = saturate((w - d + e) / (2 * e)); float4 big = noised(h.o * 5.5), mid = noised(h.o * 34 + 9);
  // carbon composite under a smooth satin polyurethane skin
  float film = saturate(.5 + fbm(h.o * float3(3, 7, 7) + 4, 4)); m.base = float3(.0052, .0056, .0064) + film * .004; m.f0 = .04; m.rough = .55; m.coat = 1; m.coatRough = .16 + .07 * film; m.n = bump(m.n, big.yzw * 5.5, .00055); m.n = bump(m.n, mid.yzw * 34, .000018); m.n = bump(m.n, noised(h.o * 420).yzw * 420, .0000022);
  if (ti > 0 && rnd() < ti) { // titanium front edge, rubbed along the span
    float g = noise(float3(h.uv.y * 2600, s * 22, 5)) * .5 + noise(float3(h.uv.y * 900, s * 9, 8)) * .5, st = fbm(h.o * 9 + 30, 4), wear = smoothstep(.012, 0, d);
    m.base = float3(.40, .355, .305) * (.90 + .16 * st) + wear * .10; m.metal = 1; m.coat = 0; m.rough = .33 + .05 * g + .07 * st - .07 * wear; m.rough2 = .52; m.mix2 = .4; m.aniso = .35; m.n = bump(h.n, big.yzw * 5.5, .0009); m.n = bump(m.n, noised(h.o * 60).yzw * 60, .00001);
  }
  float glue = line1(d - w, .0011, h.pix); m.base = lerp(m.base, .015, glue); m.metal *= 1 - glue;
}
uint paintOf(); // which copy of a thing this is (outside.hlsli)
float swirl(float r, float a, float2 o, float e) { // the white comma on the nose, clockwise from the top, seen from the front
  a -= floor(a / (2 * PI)) * 2 * PI; const float R = a < PI * .5 ? lerp(.058, .150, smoothstep(0, 1, a / (PI * .5))) : a < PI ? lerp(.150, .156, a / (PI * .5) - 1) : lerp(.156, .208, pow(saturate((a - PI) / (PI * .87)), 1.35)), wd = lerp(.013, .033, smoothstep(.0, 1.5, a));
  const float sw = saturate((wd - abs(r - R) + e) / (2 * e)) * step(a, PI * 1.87); return max(sw, saturate((.024 - length(o - float2(.052, -.004)) + e) / (2 * e))); }
void mSpinner(Hit h, inout Mat m) {
  const float r = length(h.o.yz), a = atan2(h.o.z, h.o.y), e = max(h.pix * .6, .0004), blur = paintOf() == 0 ? spare0.y : 0; const float n = fbm(h.o * 6, 4), pit = (smoothstep(.62, .80, noise(h.o * 260)) * smoothstep(-.35, -.75, h.o.x) + smoothstep(.8, .9, noise(h.o * 120 + 7)) * .6) * saturate(1 - blur * 8); float w = 0;
  if (blur < .01) w = rnd() < swirl(r, a, h.o.yz, e) * (1 - pit * .75) ? 1 : 0; else [loop] for (int i = 0; i < 40; i++) { const float b = a + ((i + .5) / 40 - .5) * blur; w += swirl(r, b, r * float2(cos(b), sin(b)), e + blur * .002) / 40; } // turning: the mean over the arc it covers while one frame is shown
  m.base = lerp(float3(.016, .0165, .018) + .004 * n + pit * .035, float3(.74, .735, .71) * (.95 + .05 * n), w); m.f0 = .045; m.rough = lerp(.36 + .06 * n, .33, w); m.n = bump(m.n, noised(h.o * 7).yzw * 7, .0004); m.n = bump(m.n, noised(h.o * 380).yzw * 380, .000006);
}
void metalDull(Hit h, inout Mat m, float3 c, float r, float r2, float grain) { float st = fbm(h.o * 7 + 3, 4); m.base = c * (.93 + .14 * st); m.metal = 1; m.rough = r + .08 * st; m.rough2 = r2; m.mix2 = .4; m.aniso = grain; m.n = bump(m.n, noised(h.o * 9).yzw * 9, .0006); m.n = bump(m.n, noised(h.o * 90).yzw * 90, .00001); }
void mLip(Hit h, inout Mat m) {
  float r = length(h.o.yz), th = h.uv.y, along = th * r; bool inside = h.uv.x >= 0; float dj = inside ? h.o.x + 1.075 : h.o.x + 1.245; // distance to the joint with the paint
  float st = fbm(h.o * 4 + 11, 5), fine = noise(float3(h.uv.x * 1500, th * 26, 2)) * .6 + noise(float3(h.uv.x * 420, th * 11, 7)) * .4;
  m.base = float3(.545, .55, .555) * (.94 + .07 * st); m.metal = 1; m.rough = .335 + .025 * fine + .06 * st; m.rough2 = .56; m.mix2 = .45; m.aniso = .30; m.t = normalize(cross(h.n, normalize(cross(float3(1, 0, 0), h.o)))); m.t = normalize(cross(m.t, h.n)); // the grain runs round the ring
  m.n = bump(m.n, noised(h.o * 3.1).yzw * 3.1, .0011); m.n = bump(m.n, noised(h.o * 14).yzw * 14, .00012); m.n = bump(m.n, noised(float3(h.uv.x * 210, th * 9, 0)).x * h.t * 210, .0000035);
  float smear = smoothstep(.12, .55, fbm(float3(h.uv.x * 6, th * 30, 4), 4)) * smoothstep(-.16, 0, dj); m.base *= 1 - .16 * smear; m.rough += .07 * smear; // handling marks and run-off beside the joint
  float seg = abs(wrapA(th * 1) ); float s0 = min(min(abs(wrapA(th - .02)), abs(wrapA(th - PI + .03))), abs(wrapA(th - PI * .5 - .9))) * r; // three skin splices
  float dk = dots(along, dj + .013, .0235, .0023, h.pix) + dots(along, s0 - .012, 1e3, 0, h.pix) + (s0 < .03 ? dots(h.uv.x, s0 - .011, .022, .0022, h.pix) : 0) + line1(s0, .0009, h.pix) * .9 + line1(dj + .0006, .0016, h.pix); dk = saturate(dk);
  m.base *= 1 - .82 * dk; m.rough += .15 * dk;
}
void mBarrel(Hit h, inout Mat m) {
  float r = length(h.o.yz), al = h.uv.y * r, st = fbm(h.o * 3 + 21, 5), sm = fbm(float3(h.o.x * 3, h.uv.y * 24, 1), 4); m.base = float3(.165, .166, .163) * (1 + .13 * st + .07 * sm); m.rough = .52; m.f0 = .04; m.coat = .35; m.coatRough = .42;
  float k = .0034, z = floor(h.o.x / (k * .866)); float2 q = float2((frac(al / k + .5 * fmod(abs(z), 2)) - .5) * k, (frac(h.o.x / (k * .866)) - .5) * k * .866); float cover = PI * sq(.00062) / (k * k * .866), e = max(h.pix * .5, .0001); // drainage and sound-absorbing perforations
  float hole = lerp(saturate((.00062 + e - length(q)) / (2 * e)), cover, saturate(h.pix / k * 1.4 - .3)); m.base *= 1 - .92 * hole;
  float sp = min(min(abs(wrapA(h.uv.y - .35)), abs(wrapA(h.uv.y - 2.45))), abs(wrapA(h.uv.y + 1.75))) * r; m.base = lerp(m.base, .22, .5 * smoothstep(.013, .010, sp)); m.base *= 1 - .5 * line1(sp - .012, .0008, h.pix); m.base *= 1 - .35 * line1(h.o.x + .80, .0008, h.pix);
  m.n = bump(m.n, noised(h.o * 5).yzw * 5, .0007); float dj = -1.075 - h.o.x; m.base *= 1 - .5 * dots(al, h.o.x + 1.075 - .012, .0235, .002, h.pix); m.base *= .92 + .08 * smoothstep(0, .05, -dj);
}
// Lettering, readable from both sides of the engine. at: centre (x, height angle from level), size: metres; part: place in the sheet (u0, v0, u1, v1).
float decal(Hit h, float x0, float up, float2 size, float4 part) { float r = length(h.o.yz), th = atan2(h.o.y, h.o.z); bool far = h.o.z < 0; float lift = (far ? wrapA(PI - th) : th) - up; float2 q = float2((h.o.x - x0) * (far ? -1 : 1) / size.x + .5, .5 - lift * r / size.y); if (any(q < 0) || any(q > 1)) return 0; Texture2D<float> L = ResourceDescriptorHeap[dnA]; part.yw *= .25; float2 uv = lerp(part.xy, part.zw, q); float2 e = h.pix / size * (part.zw - part.xy) * .5; float s = 0; for (int k = 0; k < 4; k++) s += L.SampleLevel(sClamp, uv + e * float2(k & 1 ? .5 : -.5, k & 2 ? .5 : -.5), 0); return s * .25; }
void mCowl(Hit h, inout Mat m) {
  float r = length(h.o.yz), th = h.uv.y, al = th * r, x = h.o.x; bool py = h.uv.x > 30; float st = fbm(h.o * 1.7 + 5, 5), dirt = fbm(float3(x * .9, th * 13, 3), 5);
  m.base = float3(.78, .785, .78) * (1 + .02 * st); m.rough = .5; m.coat = 1; m.coatRough = .055 + .02 * saturate(st + .3); m.n = bump(m.n, noised(h.o * 2.3).yzw * 2.3, .0010); m.n = bump(m.n, noised(h.o * 9).yzw * 9, .00011); m.n = bump(m.n, noised(h.o * 330).yzw * 330, .0000032);
  if (py) { m.base *= .97; float hs = smoothstep(.02, 0, h.o.y - 1.52 - .10 * (x - 4.2)) * step(3.6, x); m.base = lerp(m.base, float3(.075, .062, .056) * (1 + .4 * dirt), hs); m.coat *= 1 - hs; float g = min(abs(frac((x - .55) / 1.35) - .5) * 1.35, 9); m.base *= 1 - .6 * line1(g, .0022, h.pix); return; }
  float ln = 0, sc = 0; const float jx[3] = {-.13, 1.30, 2.95}; for (int i = 0; i < 3; i++) { ln = max(ln, line1(x - jx[i], i < 2 ? .0065 : .005, h.pix)); sc = max(sc, max(dots(al, x - jx[i] + .022, .042, .0026, h.pix), dots(al, x - jx[i] - .022, .042, .0026, h.pix))); }
  float bot = wrapA(th + PI * .5) * r; if (x > -.13) ln = max(ln, line1(bot, .004, h.pix)); sc = max(sc, dots(al, x + 1.245 - .013, .0235, .0022, h.pix));
  // access doors: rounded outlines at real places round the cowl
  const float4 door[6] = {float4(-.62, 1.17, .16, .085), float4(-.62, 1.97, .16, .085), float4(.55, 3.55, .21, .15), float4(.45, -.42, .21, .15), float4(.95, -1.05, .13, .13), float4(1.9, .42, .17, .10)};
  for (int j = 0; j < 6; j++) { float2 q = abs(float2(x - door[j].x, wrapA(th - door[j].y) * r)) - door[j].zw + .05; float d = length(max(q, 0)) + min(max(q.x, q.y), 0) - (j < 2 ? .05 + .035 : .05); ln = max(ln, line1(d, .0036, h.pix) * .9); sc = max(sc, j >= 2 && abs(d + .02) < .004 && h.pix < .003 ? dots(al + x, d + .02, .05, .0024, h.pix) : 0); }
  float strk = saturate(dirt * 1.6 - .1) * (exp(-max(x + .13, 0) * 2.2) * step(-.13, x) + .9 * exp(-max(x - 1.3, 0) * 1.8) * step(1.3, x) + .25) * smoothstep(.2, -1, sin(th)) ; m.base *= 1 - float3(.10, .115, .14) * strk; m.coatRough += .12 * strk;
  float red = line1(x + .02, .022, h.pix) * step(abs(wrapA(th + .62)), .16) + line1(x + .02, .022, h.pix) * step(abs(wrapA(th - PI - .62)), .16); m.base = lerp(m.base, float3(.55, .03, .03), saturate(red));
  const float4 port[5] = {float4(.42, 3.32, .021, 1), float4(1.05, 3.46, .030, 0), float4(1.62, 2.95, .036, 1), float4(.42, -.18, .021, 1), float4(1.62, .19, .036, 1)}; for (int n5 = 0; n5 < 5; n5++) { float d = length(float2(x - port[n5].x, wrapA(th - port[n5].y) * r)); ln = max(ln, max(line1(d - port[n5].z, .004, h.pix) * .8, port[n5].w > 0 ? saturate((port[n5].z * .42 - d) / max(h.pix, .001) + .5) * .85 : 0)); }
  for (int k = 0; k < 5; k++) { float2 c = float2(x - (.38 + .3 * k), wrapA(th - (k % 2 ? -.50 : 3.62) - k * .03) * r); if (all(abs(c) < float2(.05, .018))) { float2 g = float2(c.x / .0052, (c.y + .018) / .009); float t = h21(int2(floor(g)) + k * 37); m.base = lerp(m.base, float3(.06, .06, .07), 0); } } // (places of the old stand-in stencils)
  float tx = decal(h, .58, .24, float2(1.16, .218), float4(0, 0, 1, .75)) * .92; tx = max(tx, decal(h, .16, -.42, float2(.22, .048), float4(0, .78, .25, 1)) * .8); tx = max(tx, decal(h, .95, -.62, float2(.30, .066), float4(.25, .78, .5, 1)) * .8); tx = max(tx, decal(h, .42, -1.0, float2(.30, .066), float4(.5, .78, .75, 1)) * .8); tx = max(tx, decal(h, 1.62, .95, float2(.22, .048), float4(.75, .78, 1, 1)) * .8); m.base = lerp(m.base, float3(.045, .055, .075), tx);
  m.base *= 1 - .88 * ln; m.coat *= 1 - ln; m.base *= 1 - .33 * sc;
}
// ---- the airfield. Distances are to the edge of the paving, negative inside.
float rectD(float2 p, float4 r) { float2 q = abs(p - (r.xy + r.zw) * .5) - (r.zw - r.xy) * .5; return length(max(q, 0)) + min(max(q.x, q.y), 0); }
float paving(float2 p) { float d = rectD(p, float4(-90, -300, 132, 330)); d = min(d, rectD(p, float4(185, -2400, 208, 2400))); d = min(d, min(rectD(p, float4(120, -170, 530, -147)), rectD(p, float4(120, 225, 530, 248)))); d = min(d, rectD(p, float4(520, -1700, 565, 1900))); d = min(d, rectD(p, float4(200, 185, 356, 410))); d = min(d, rectD(p, float4(-420, 330, 200, 338))); return min(d, rectD(p, float4(-130, -2000, -122, 2000))); }
void mField(Hit h, inout Mat m) { // grass: mown strips, dry and lush patches, clover, bare spots, and beyond the fence farmland
  const float2 p = h.p.xz; const float pix = h.pix, big = fbm(float3(p * .011, 2), 4), mid = fbm(float3(p * .075, 7), 4), small = pix < .5 ? fbm(float3(p * .9, 5), 4) : 0, tuft = pix < .06 ? fbm(float3(p * 9, 8), 4) : 0; const float r = length(p - float2(150, 0)); float3 c = lerp(float3(.050, .066, .026), float3(.100, .094, .044), smoothstep(-.25, .55, big * .8 + mid * .7)); c = lerp(c, float3(.030, .056, .020), smoothstep(.15, .6, mid - big) * .7); c *= 1 + .07 * sign(sin(p.x * 2 * PI / 13)) * saturate(1.5 - pix / 3) * step(r, 900); c *= 1 + .30 * small + .35 * tuft; c = lerp(c, float3(.125, .100, .070), smoothstep(.62, .80, mid + .35 * small) * .7);
  if (r > 980) { const float a = .35; const float2 q = float2(cos(a) * p.x + sin(a) * p.y, -sin(a) * p.x + cos(a) * p.y) + 60 * float2(noise(float3(p * .004, 1)), noise(float3(p * .004, 9))), g = q / float2(260, 170), k = floor(g); const float t = h21(int2(k) + 40), e = min(abs(frac(g.x) - .5) * -260 + 130, abs(frac(g.y) - .5) * -170 + 85); const float3 crop[6] = {float3(.075, .085, .030), float3(.130, .115, .055), float3(.045, .062, .022), float3(.110, .085, .055), float3(.090, .100, .040), float3(.060, .072, .030)}; c = lerp(c, crop[uint(t * 5.99)] * (1 + .14 * mid + .10 * sin(q.x * (t > .5 ? 1.2 : .7)) * saturate(1 - pix)), smoothstep(980, 1020, r)); c = lerp(c, float3(.030, .042, .017), smoothstep(5, 3, e) * smoothstep(1000, 1040, r)); }
  m.base = c; m.rough = .95; m.f0 = 0; m.coat = 0; float3 n = float3(0, 1, 0); if (pix < .8) { const float3 a = noised(float3(p * 1.3, 3)).yzw, b = noised(float3(p * 7, 6)).yzw; n = normalize(float3(-a.x * .22 - b.x * .35 * saturate(1 - pix * 8), 1, -a.y * .22 - b.y * .35 * saturate(1 - pix * 8))); } m.n = n; }
// Paint on the paving away from our own stand: taxi lines, stand lines, the runway.
void airfieldPaint(float2 p, float pix, inout float3 col, inout float tar) { float y = 0, w = 0; const float worn = .75 + .25 * noise(float3(p * 1.7, 4));
  if (p.x > 170) { if (p.x < 222) { y = max(line1(p.x - 196.5, .45, pix), max(line1(abs(p.x - 196.5) - 11.1, .15, pix), line1(abs(p.x - 196.5) - 10.8, .15, pix))); tar = 1; } else if (p.x > 512 && p.x < 572) { tar = 1; const float c = p.x - 542.5; w = max(line1(abs(c) - 21.6, .9, pix), line1(c, .9, pix) * step(frac(p.y / 50), .6)); if (abs(p.y) > 60 && abs(p.y) < 105) w = max(w, line1(abs(c) - 9, 6, pix)); const float skid = exp(-sq((abs(c) - 5) / 3.2)) * smoothstep(-.3, .5, fbm(float3(p * float2(.5, .02), 3), 4)); col *= 1 - .5 * skid; } else { tar = p.x < 520 ? 1 : 0; y = max(line1(p.y + 158.5, .45, pix), line1(p.y - 236.5, .45, pix)); } }
  else { y = line1(p.x - 92, .45, pix); const float s[4] = {9.66, 87.7, 165.7, -146}; for (int k = 0; k < 4; k++) { const float c = p.y - s[k] - .03 * p.x; if (p.x > -26 && p.x < 92) y = max(y, line1(c, .32, pix) * (k ? 1 : step(20, p.x))); if (p.x > -30 && p.x < 42 && k) y = max(y, max(line1(abs(c) - 36, .12, pix), 0) * step(frac(p.x / 3), .55)); } w = max(line1(p.x + 60, .20, pix), line1(p.x + 71, .20, pix)) * step(p.x, -50); if (p.x > -72 && p.x < -59) w = max(w, line1(p.x + 65.5, .12, pix) * step(frac(p.y / 6), .5)); }
  col = lerp(col, float3(.52, .37, .05), y * worn * .9); col = lerp(col, .50, w * worn * .9); }
void mGround(Hit h, inout Mat m) {
  const float edgeD = dot(h.p.xz, h.p.xz) < 6400 ? -9 : paving(h.p.xz) + (h.pix < .3 ? .09 * fbm(float3(h.p.xz * 4, 6), 3) : 0); if (edgeD > 0) { mField(h, m); return; }
  float ca = cos(-.07), sa = sin(-.07); float2 q = float2(ca * h.p.x + sa * h.p.z, -sa * h.p.x + ca * h.p.z), g = (q + float2(.8, 1.1)) / 7.1, c = floor(g), f = (frac(g) - .5) * 7.1; float slab = h21(int2(c) + 500), pix = h.pix; float edge = 3.55 - max(abs(f.x), abs(f.y));
  float mott = fbm(float3(q * .8, slab * 9), 5), fine = fbm(float3(q * 7, 3), 4), agg = noise(float3(q * 160, 1)) * saturate(1 - pix * 90), broom = noise(float3(q.x * 1.5, q.y * 260, 4)) * saturate(1 - pix * 120);
  const float g1 = noise(float3(q * 42, 11)) * saturate(1.15 - pix * 22), g2 = noise(float3(q * 95, 12)) * saturate(1.15 - pix * 48), pit = smoothstep(.56, .80, noise(float3(q * 57, 13))) * saturate(1.2 - pix * 34); // sand and gravel in the surface, down to what the eye can still tell apart, and small pits
  float3 col = lerp(float3(.208, .182, .150), float3(.315, .288, .250), saturate(.5 + mott * .8)) * (.86 + .28 * slab) * (1 + .10 * fine + .12 * agg + .04 * broom + .20 * g1 + .22 * g2) * (1 - .22 * pit);
  if (slab < .34) { const float4 k = noised(float3(q * .62 + .16 * float2(noise(float3(q * 3.1, 21)), noise(float3(q * 3.1, 22))), slab * 90)); const float d = abs(k.x) / max(length(k.yz) * .62, .05); col *= 1 - .62 * line1(d, .007 + .006 * g1, pix) * smoothstep(-.25, .1, noise(float3(q * .5, 23))); } // hairline cracks, in some of the slabs
  float oil = smoothstep(.34, .62, fbm(float3(q * .42, 9), 5)) * .55 + smoothstep(.55, .75, fbm(float3(q * 1.9, 14), 4)) * .3; col *= 1 - .55 * oil;
  // painted lines, placed where the ramp photograph has them
  float red = line1(q.y - 1.65, .24, pix) * step(11.4, q.x), wht = line1(q.y - 11.4, .15, pix) * smoothstep(5, 5.4, q.x), yel = line1(q.y - 15.9, .30, pix), wornP = saturate(1.05 + .9 * fine - .5 * smoothstep(.3, .6, fbm(float3(q * 3, 40), 4))), tyre = smoothstep(.2, .6, fbm(float3(q.x * .15, q.y * 3.2, 2), 4)) * smoothstep(3, 1, abs(q.y - 14)); col *= 1 - .4 * tyre; col = lerp(col, float3(.42, .032, .030), red * wornP); col = lerp(col, .46, wht * wornP * .8); col = lerp(col, float3(.55, .40, .09), yel * wornP * .8);
  float jt = line1(edge, .022, pix); col = lerp(col, .018, jt);
  col *= lerp(1, float3(.20, .22, .25), asphalt);
  if (length(h.p.xz) > 45) { float tar = 0; airfieldPaint(h.p.xz, pix, col, tar); col *= lerp(1, float3(.36, .38, .42), tar); }
  // water: film where the slab is low, mirror puddles where it is lowest, dry islands between
  float strk = noise(float3(q.x * .9, q.y * 26, 5)) * .6 + noise(float3(q.x * 2.3, q.y * 71, 6)) * .4 * saturate(1 - pix * 30); // lines left by the finishing broom: they hold water
  float2 wq = q + .55 * float2(fbm(float3(q * .9, 60), 3), fbm(float3(q * .9, 70), 3)); float low = fbm(float3(wq * lerp(float2(.24, .38), float2(.50, .15), asphalt), 31), 6) + .24 * fbm(float3(q * float2(.8, 1.5), 8), 5) + .20 * (slab - .5) + .08 * fine + .035 * g1 + .012 * strk + .16 * exp(-edge * 5) - .10 * exp(-abs(edge - .9) * 2);
  if (dry > .001) { const float2 q2 = h.p.xz - float2(-2.6, .1); const float a2 = atan2(q2.y, q2.x), r2 = length(q2 * float2(1, 1.15)) * (1 + .13 * sin(a2 * 3 + 1) + .22 * fbm(float3(h.p.xz * 1.6, 77), 4)); low -= dry * 1.15 * smoothstep(1.75, .55, r2 / (.45 + .75 * dry)); } // the spot the inlet whirl has drunk dry
  float damp = smoothstep(-.50, .10, low + (wet - .5) * 1.6), film = smoothstep(.095, .150, low + (wet - .5) * 1.2), pud = smoothstep(.228, .252, low + (wet - .5) * 1.1);
  m.base = col * lerp(1, .40, damp) * (1 + .03 * strk * (1 - pud)); m.rough = lerp(.88, .62, damp); m.f0 = .04; m.coat = saturate(.10 * damp + .45 * film + .45 * pud); m.coatRough = lerp(lerp(.46, .24, film), .032, pud); float3 gr = noised(float3(q * 55, 6)).yzw * 55; float2 b = gr.xy * lerp(.00055, 0, pud) * saturate(1 - pix * 40) + noised(float3(q * 9, 2)).yz * 9 * lerp(.0011, .00005, pud);
  if (edgeD > -.8) { m.base *= 1 - .35 * smoothstep(-.8, 0, edgeD); m.coat *= smoothstep(0, -.8, edgeD); }
  m.n = normalize(float3(-(ca * b.x - sa * b.y), 1, -(sa * b.x + ca * b.y)));
}
// ---- the inside of the engine -------------------------------------------------------------------------------------------
// Rough temperature of the metal at a place along the engine, from the gas temperatures the simulation gives (kelvin).
float metalK(float x) { float k = x < 3.95 ? lerp(.74, .68, saturate((x - 3.80) / .15)) : x < 4.2 ? lerp(.68, .60, (x - 3.95) * 4) : x < 4.4 ? lerp(.60, .57, (x - 4.2) * 5) : lerp(.57, .43, saturate((x - 4.4) / .8)); return x < 3.32 ? lerp(290, tt3K, saturate((x - 2.05) / 1.2)) : max(290, k * heatK); }
float3 oxide(float t) { t = saturate(t); float3 a = lerp(float3(1, 1, 1), float3(1.0, .84, .58), smoothstep(0, .30, t)); a = lerp(a, float3(.78, .56, .50), smoothstep(.30, .50, t)); a = lerp(a, float3(.52, .50, .66), smoothstep(.50, .70, t)); return lerp(a, float3(.62, .57, .52), smoothstep(.70, 1, t)); } // colours heat leaves on bare metal: straw, bronze, blue, grey
void metal(Hit h, inout Mat m, float3 c, float r, float r2, float an, float grain) { float st = fbm(h.o * 11 + 3, 3); m.base = c * (.95 + .10 * st); m.metal = 1; m.rough = r + .05 * st; m.rough2 = r2; m.mix2 = .3; m.aniso = an; if (h.pix < .002) m.n = bump(m.n, noised(h.o * 60).yzw * 60, .000012 * grain); }
void aero(Hit h, inout Mat m, float3 c, float r, float ox) { // a compressor or turbine blade; uv: height 0..1, distance from the front edge
  metal(h, m, c, r, .5, .15, 1); float edge = smoothstep(.006, 0, abs(h.uv.y)); m.rough -= .06 * edge; m.base *= oxide(ox) * (1 - .22 * smoothstep(.10, 0, h.uv.x) - .10 * smoothstep(.94, 1, h.uv.x)); }
Mat cutFace(Hit h, uint flags) { // where the saw went: painted, as in a museum, blue for what stands still and red for what turns
  Mat m = base0(h); m.base = flags & 64 ? float3(.62, .115, .055) : float3(.085, .235, .56); m.rough = .42; m.f0 = .045;
  if (h.mat == M_HONEY || h.mat == M_BARREL || h.mat == M_OGV) { float k = .0085; float2 q = float2(h.o.x, length(h.o.yz)); float a = line1((abs(frac(q.x / k) - .5)) * k, .0012, h.pix); m.base = lerp(m.base * float3(1.5, 1.35, 1.12), float3(.05, .13, .33), a); }
  if (h.mat == M_KEVLAR) { float a = frac(length(h.o.yz) / .004); m.base = lerp(float3(.60, .50, .13), float3(.38, .30, .07), smoothstep(.3, .7, abs(a - .5) * 2)); m.rough = .75; } return m; }
void hotGlow(Hit h, inout Mat m, float T) { m.emit = glowOf(T) * glow; }
Mat inner(Hit h) {
  Mat m = base0(h); const float x = h.o.x; float T = metalK(x), r = length(h.o.yz), th = atan2(h.o.y, h.o.z); float hot = saturate((x - 2.6) / 1.2);
  switch (h.mat) {
    case M_TI: if (h.uv.x <= 1.0001 && abs(h.uv.y) < .2 && x > .9 && x < 2.6 && r > .24) aero(h, m, float3(.47, .455, .435), .30, 0); else metal(h, m, float3(.44, .425, .405), .36, .55, .35, 1); break;
    case M_STEEL: metal(h, m, float3(.50, .505, .515), .30, .5, .25, 1); break;
    case M_NICKEL: { float ox = x > 3.3 ? saturate(.16 + .55 * saturate((metalK(x) - 600) / 700) + .12 * fbm(h.o * 5, 3)) : .10; metal(h, m, float3(.60, .555, .48) * oxide(ox), .32, .52, .3, 1); hotGlow(h, m, T); break; }
    case M_HOTNI: { aero(h, m, float3(.55, .50, .44), .36, .25 + .30 * saturate(h.uv.x * 1.3) + .1 * fbm(h.o * 14, 3)); float zz = h.uv.x * .11, d = abs(h.uv.y); float holes = dots(zz, d - .004, .0048, .00065, h.pix) + dots(zz + .0024, d - .012, .0048, .00065, h.pix); m.base *= 1 - .85 * saturate(holes) * step(x, 4.2); hotGlow(h, m, T * lerp(.93, 1.03, saturate(1 - abs(h.uv.x - .55) * 2))); break; }
    case M_TBC: { m.base = float3(.60, .56, .46) * (1 + .10 * fbm(h.o * 12, 4)); float soot = smoothstep(.1, .5, fbm(h.o * float3(9, 26, 26) + 5, 4)); m.base *= 1 - .35 * soot; m.rough = .72; m.f0 = .045; float zz = h.uv.x * .11, d = abs(h.uv.y); if (abs(h.uv.y) < .14 && h.uv.x < 1.001 && x > 3.81 && x < 4.1) m.base *= 1 - .85 * saturate(dots(zz, d - .003, .005, .0007, h.pix) + dots(zz + .0025, d - .010, .005, .0007, h.pix) + dots(zz, d - .024, .005, .0007, h.pix)); hotGlow(h, m, T * 1.02); break; }
    case M_LINERHOT: { float s = x; m.base = float3(.55, .51, .42) * (1 + .12 * fbm(h.o * 14, 4)); m.rough = .75; float al = th * r; float row1 = (abs(frac((s - 3.46) / .013) - .5)) * .013; float hl = dots(al + floor((s - 3.46) / .013) * .0035, row1 - .0065, .0070, .0011, h.pix); hl += dots(al, s - 3.575, .0585, .0085, h.pix) + dots(al + .029, s - 3.665, .0585, .0065, h.pix); float lit = saturate((heatK - 900) / 500); float streak = smoothstep(-.2, .5, fbm(float3(s * 6, al * 24, 3), 4)); m.base *= 1 - .55 * streak * smoothstep(3.46, 3.6, s); m.base *= 1 - .92 * saturate(hl); hotGlow(h, m, max(290, lerp(tt3K, heatK, .40 + .05 * streak))); break; }
    case M_EXIT: { metal(h, m, float3(.50, .455, .40) * oxide(.30 + .22 * fbm(h.o * 2.2, 4) + .1 * saturate((x - 5.5) / 1.2)), .38, .58, .3, 1); float ln = line1(abs(frac(th * 6 / PI) - .5) * PI / 6 * r, .0012, h.pix) * step(5.55, x) * .6; m.base *= 1 - .6 * ln; hotGlow(h, m, T); break; }
    case M_ALU: metal(h, m, float3(.60, .605, .61), .40, .6, .1, 1.5); break;
    case M_ALUDARK: metal(h, m, float3(.20, .205, .215), .42, .6, .1, 1.5); break;
    case M_KEVLAR: { float al = th * r; float2 q = float2(x, al) / .0065; float w = sin(q.x * PI) * sin(q.y * PI); float k = saturate(h.pix / .004 - .5); m.base = lerp(float3(.50, .40, .10) * (1 + .28 * sign(w) * abs(sin(q.x * PI))), float3(.46, .37, .10), k) * (1 + .1 * fbm(h.o * 6, 3)); m.rough = .62; m.coat = .4; m.coatRough = .35; m.base *= 1 - .5 * line1(abs(frac(x / .125) - .5) * .125, .0012, h.pix); break; }
    case M_PRIMER: { m.base = float3(.235, .285, .105) * (1 + .10 * fbm(h.o * 5, 4)); m.rough = .58; m.f0 = .045; float al = th * r; float rv = dots(al, x - .02 - round((x - .02) / .28) * .28 - .013, .032, .0030, h.pix); m.base *= 1 - .35 * rv; break; }
    case M_HONEY: { float k = .0075; float al = h.uv.y * r, z = floor(x / (k * .866)); float2 q = float2((frac(al / k + .5 * fmod(abs(z), 2)) - .5) * k, (frac(x / (k * .866)) - .5) * k * .866); float e = max(h.pix, .0004); float wallK = saturate((length(q) - .0031) / e); m.base = lerp(float3(.05, .048, .045), float3(.42, .40, .36), lerp(wallK, .45, saturate(h.pix / k - .3))); m.metal = 0; m.rough = .5; break; }
    case M_SHAFT: metal(h, m, float3(.56, .555, .55), .16, .38, .5, .4); break;
    case M_BALL: metal(h, m, float3(.62, .62, .63), .06, .2, 0, 0); break;
    case M_BRONZE: metal(h, m, float3(.58, .40, .17), .30, .5, .2, 1); break;
    case M_GEAR: metal(h, m, float3(.46, .455, .45), .20, .42, .2, .7); m.coat = .5; m.coatRough = .08; break; // oily
    case M_HOSE: m.base = .018; m.rough = .55; m.coat = .3; m.coatRough = .4; break;
    case M_BRAID: { float2 q = float2(h.uv.x / .0042, h.uv.y * 8 / PI); float w = sin((q.x + q.y) * PI) * sin((q.x - q.y) * PI); metal(h, m, float3(.52, .52, .53) * (1 + .5 * w * saturate(1.6 - h.pix / .0016)), .36, .55, 0, 0); break; }
    case M_SLEEVE: m.base = float3(.46, .105, .03); m.rough = .6; break;
    case M_BLACKBOX: m.base = float3(.022, .024, .028) * (1 + .2 * fbm(h.o * 30, 2)); m.rough = .5; m.coat = .5; m.coatRough = .28; break;
    case M_YELLOW: m.base = float3(.72, .47, .02); m.rough = .45; break; case M_BLUEBAND: m.base = float3(.03, .10, .46); m.rough = .45; break; case M_ORANGEBAND: m.base = float3(.72, .20, .02); m.rough = .45; break; case M_REDBAND: m.base = float3(.55, .025, .02); m.rough = .45; break;
    case M_CONDUIT: metal(h, m, float3(.42, .41, .40), .40, .6, 0, 1); break;
    case M_DUCT: { float ox = lerp(.06, .22, smoothstep(3.15, 3.6, x)); metal(h, m, float3(.58, .57, .555) * oxide(ox + .12 * fbm(h.o * 4, 3)), .27, .5, .2, 1); break; }
    case M_FOIL: { metal(h, m, float3(.62, .60, .56), .30, .5, 0, 0); m.n = bump(m.n, noised(h.o * 26).yzw * 26, .0011); m.n = bump(m.n, noised(h.o * 70).yzw * 70, .0002); break; }
    case M_GLASS: m.base = float3(.55, .36, .05); m.rough = .1; m.coat = 1; m.coatRough = .03; break;
    case M_FLOOR: { float n = fbm(float3(h.p.xz * .8, 3), 4); m.base = float3(.017, .018, .020) * (1 + .15 * n); m.rough = .6; m.coat = .35; m.coatRough = .22 + .05 * n; m.n = float3(0, 1, 0); break; }
  }
  return m;
}
#include "aircraft.hlsli"
#include "outside.hlsli"
Mat material(Hit h) {
  Mat m; if (h.mat >= M_GLASSWALL) m = outside(h); else if (h.mat > M_EXIT || h.mat == M_WING || h.mat == M_FUSELAGE) m = plane(h); else if (h.mat > M_GREY) m = inner(h); else m = base0(h);
  switch (h.mat) {
    case M_BLADE: mBlade(h, m); break; case M_SPINNER: mSpinner(h, m); break; case M_LIP: mLip(h, m); break; case M_BARREL: mBarrel(h, m); break; case M_COWL: mCowl(h, m); break; case M_GROUND: mGround(h, m); break;
    case M_HUB: { if (h.o.x < -.012) metalDull(h, m, float3(.36, .33, .30), .36, .58, .3); else { m.base = float3(.022, .022, .023); m.rough = .5; m.coat = .6; m.coatRough = .33; } float r = length(h.o.yz), a = atan2(h.o.y, h.o.z) * 22 / (2 * PI), d = (abs(frac(a) - .5)) * 2 * PI / 22 * r; m.base *= 1 - .9 * line1(d, .0022, h.pix); break; }
    case M_DARKRING: { float n = fbm(h.o * 6, 4); m.base = float3(.0085, .0115, .0165) * (1 + .5 * n); m.rough = .45; m.coat = .7; m.coatRough = .32 + .08 * n; break; }
    case M_EDGESEAL: { float n = fbm(h.o * 8, 4); m.base = .15 * (1 + .1 * n); m.rough = .5; break; }
    case M_ABRADE: { float n = noise(float3(h.o.x * 900, h.uv.y * 3, 1)), g = fbm(h.o * 5, 4); bool rub = h.o.x > -.055 && h.o.x < .33; m.base = (rub ? float3(.088, .080, .070) * (1 + .22 * n) : float3(.045, .042, .039)) * (1 + .3 * g); m.rough = .62; break; }
    case M_OGV: { float n = fbm(h.o * 4, 4); m.base = float3(.10, .094, .086) * (1 + .15 * n); m.rough = .42; m.coat = .5; m.coatRough = .25; break; }
    case M_CORE: metalDull(h, m, float3(.50, .475, .44), .38, .6, .2); break; case M_BOLT: metalDull(h, m, float3(.40, .39, .375), .34, .5, 0); break; case M_BRASS: metalDull(h, m, float3(.33, .25, .15), .42, .6, 0); break; case M_SLAT: metalDull(h, m, .8, .2, .4, .2); break;
    case M_SEAL: m.base = .012; m.rough = .6; break; case M_DARK: m.base = .006; m.rough = .7; break; case M_GREY: m.base = float3(.30, .305, .31); m.rough = .5; break; default: break;
  }
  m.rough = clamp(m.rough, .03, 1); m.rough2 = clamp(m.rough2, .03, 1); m.coatRough = clamp(m.coatRough, .028, 1); return m;
}
