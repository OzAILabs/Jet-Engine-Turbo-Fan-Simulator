#include "mesh.h"
void Mesh::add(const Mesh& o, const M34& x) {
  u32 b = (u32)v.size(); M34 r = x; r.m[0][3] = r.m[1][3] = r.m[2][3] = 0; if (v.capacity() < v.size() + o.v.size()) v.reserve(std::max(v.size() * 2, v.size() + o.v.size()));
  for (Vtx q : o.v) { q.p = xf(x, q.p); q.n = xf(r, q.n); q.t = xf(r, q.t); v.push_back(q); } for (u32 k : o.i) i.push_back(b + k);
}
M34 mul(const M34& a, const M34& b) { M34 r; for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) { r.m[i][j] = j == 3 ? a.m[i][3] : 0; for (int k = 0; k < 3; k++) r.m[i][j] += a.m[i][k] * b.m[k][j]; } return r; }
M34 at(v3 p) { M34 r; r.m[0][3] = p.x; r.m[1][3] = p.y; r.m[2][3] = p.z; return r; }
M34 frameX(v3 p, v3 d, v3 up) { v3 X = norm(d); if (fabsf(dot(X, norm(up))) > .98f) up = fabsf(X.x) < .9f ? v3{1, 0, 0} : v3{0, 0, 1}; v3 Z = norm(cross(X, up)), Y = cross(Z, X); M34 r; v3 c[3] = {X, Y, Z}; for (int j = 0; j < 3; j++) { r.m[0][j] = c[j].x; r.m[1][j] = c[j].y; r.m[2][j] = c[j].z; } r.m[0][3] = p.x; r.m[1][3] = p.y; r.m[2][3] = p.z; return r; }
void patch(Mesh& m, int nu, int nv, u32 mat, const Surf& f, bool flip) {
  u32 b = (u32)m.v.size(); const float e = .25f; m.v.resize(b + size_t(nu + 1) * (nv + 1));
  forAll(int(nu) + 1, nu * nv > 4000 ? std::max(1, nu / 12) : nu + 1, [&](int one) { for (int a = one; a <= one; a++) for (int c = 0; c <= nv; c++) {
    float u = float(a) / nu, w = float(c) / nv, eu = e / nu, ew = e / nv; SP s = f(u, w);
    float u0 = std::max(0.f, u - eu), u1 = std::min(1.f, u + eu), w0 = std::max(0.f, w - ew), w1 = std::min(1.f, w + ew);
    v3 du = f(u1, w).p - f(u0, w).p, dw = f(u, w1).p - f(u, w0).p; v3 n = cross(du, dw);
    if (len(n) < 1e-14f) { // a pole: take the normal a little inside the patch
      float uu = clampf(u, 2 * eu, 1 - 2 * eu), ww = clampf(w, 2 * ew, 1 - 2 * ew); n = cross(f(uu + eu, ww).p - f(uu - eu, ww).p, f(uu, ww + ew).p - f(uu, ww - ew).p); }
    n = norm(n); if (flip) n = -n; m.v[b + size_t(a) * (nv + 1) + c] = {s.p, n, norm(du), s.uv, mat};
  } });
  size_t at = m.i.size(); m.i.resize(at + size_t(nu) * nv * 6);
  for (int a = 0; a < nu; a++) for (int c = 0; c < nv; c++) {
    u32 p = b + u32(a) * (nv + 1) + c, q = p + nv + 1; u32 t[6] = {p, q, p + 1, p + 1, q, q + 1}; if (flip) { std::swap(t[1], t[2]); std::swap(t[4], t[5]); }
    for (int k = 0; k < 6; k++) m.i[at++] = t[k];
  }
}
void lathe(Mesh& m, int nu, int nth, u32 mat, const Prof& prof, bool flip, float s0) {
  std::vector<float> arc(nu + 1); v2 q = prof(0); arc[0] = s0; for (int k = 1; k <= nu; k++) { v2 a = prof(float(k) / nu); arc[k] = arc[k - 1] + hypotf(a.x - q.x, a.y - q.y); q = a; }
  patch(m, nu, nth, mat, [&](float u, float w) { v2 a = prof(u); float f = u * nu; int k = std::min(nu - 1, int(f)); return SP{cyl(a.x, a.y, w * 2 * PI), {lerp(arc[k], arc[k + 1], f - k), w * 2 * PI}}; }, flip);
}
void ring(Mesh& m, int nth, u32 mat, v2 a, v2 b, bool flip, int nu) { lathe(m, nu, nth, mat, [=](float u) { return v2{lerp(a.x, b.x, u), lerp(a.y, b.y, u)}; }, flip); }
void bolt(Mesh& m, v3 p, v3 ax, float r, float h, u32 mat) { // washer, head, drive recess
  turn(m, mat, {{h * .70f, 0, 0}, {h * .70f, r * .46f, 0}, {h * 1.04f, r * .50f, 0}, {h, r * .86f, 0}, {h * .85f, r, 0}, {h * .28f, r, 0}, {h * .28f, r * 1.48f, 0}, {0, r * 1.55f, 0}, {0, 0, 0}}, 12, frameX(p, ax));
}
// ---- solids -----------------------------------------------------------------------------------------------------------------
// Ear clipping; returns triangles of a simple anticlockwise outline.
static std::vector<int> ears(const std::vector<v2>& p) {
  std::vector<int> id(p.size()), out; for (size_t k = 0; k < p.size(); k++) id[k] = int(k); auto cr = [&](int a, int b, int c) { return (p[b].x - p[a].x) * (p[c].y - p[a].y) - (p[b].y - p[a].y) * (p[c].x - p[a].x); };
  int guard = 0; while (id.size() > 3 && guard++ < 20000) { bool cut = false; size_t n = id.size(); for (size_t k = 0; k < n && !cut; k++) { int a = id[(k + n - 1) % n], b = id[k], c = id[(k + 1) % n]; if (cr(a, b, c) <= 1e-14f) continue; bool in = false; for (int q : id) if (q != a && q != b && q != c && cr(a, b, q) > 0 && cr(b, c, q) > 0 && cr(c, a, q) > 0) { in = true; break; } if (in) continue; out.insert(out.end(), {a, b, c}); id.erase(id.begin() + k); cut = true; } if (!cut) { id.erase(id.begin()); } }
  if (id.size() == 3) out.insert(out.end(), {id[0], id[1], id[2]}); return out;
}
struct OP { v2 p, n0, n1; u32 mat; };                       // outline point with the normal of the side before and after it
static std::vector<OP> roundOff(std::vector<PP> q, u32 mat) { // anticlockwise outline with rounded corners
  float A = 0; size_t n = q.size(); for (size_t k = 0; k < n; k++) { auto &a = q[k], &b = q[(k + 1) % n]; A += a.x * b.r - b.x * a.r; } for (auto& c : q) if (!c.mat) c.mat = mat;
  if (A < 0) { std::vector<PP> r(q.rbegin(), q.rend()); for (size_t k = 0; k < n; k++) r[k].mat = q[(2 * n - 2 - k) % n].mat; q = r; } // sides keep their material when the order turns round
  std::vector<OP> o; auto nrm = [](v2 a, v2 b) { float x = b.y - a.y, y = a.x - b.x, l = hypotf(x, y); return l > 0 ? v2{x / l, y / l} : v2{0, 1}; };
  for (size_t k = 0; k < n; k++) {
    v2 a{q[(k + n - 1) % n].x, q[(k + n - 1) % n].r}, b{q[k].x, q[k].r}, c{q[(k + 1) % n].x, q[(k + 1) % n].r}; v2 na = nrm(a, b), nb = nrm(b, c); float la = hypotf(b.x - a.x, b.y - a.y), lb = hypotf(c.x - b.x, c.y - b.y), cs = clampf(na.x * nb.x + na.y * nb.y, -1, 1), ang = acosf(cs); u32 mb = q[k].mat, ma = q[(k + n - 1) % n].mat;
    if (q[k].bev <= 0 && ang < .9f) { v2 s{na.x + nb.x, na.y + nb.y}; float l = hypotf(s.x, s.y); s = {s.x / l, s.y / l}; o.push_back({b, s, s, mb}); continue; } // bev 0: a smooth curve goes on here
    float e = std::min(q[k].bev, .42f * std::min(la, lb)); if (ang < .02f || e < 1e-6f) { o.push_back({b, na, nb, mb}); continue; }
    v2 da{(a.x - b.x) / la, (a.y - b.y) / la}, dc{(c.x - b.x) / lb, (c.y - b.y) / lb}; const int S = 2; for (int j = 0; j <= S; j++) { float t = float(j) / S, w0 = (1 - t) * (1 - t), w2 = t * t; v2 P{b.x + da.x * e * w0 + dc.x * e * w2, b.y + da.y * e * w0 + dc.y * e * w2}; v2 N{lerp(na.x, nb.x, t), lerp(na.y, nb.y, t)}; float l = hypotf(N.x, N.y); if (l < 1e-4f) { N = nb; l = 1; } N = {N.x / l, N.y / l}; o.push_back({P, N, N, j < S ? ma : mb}); }
  }
  return o;
}
void turn(Mesh& m, u32 mat, std::vector<PP> q, int nth, const M34& at, float a0, float a1) {
  auto o = roundOff(q, mat); size_t n = o.size(); M34 R = at; R.m[0][3] = R.m[1][3] = R.m[2][3] = 0; bool part = a1 - a0 < 2 * PI - 1e-4f; if (part) nth = std::max(2, int(nth * (a1 - a0) / (2 * PI))); float s = 0;
  for (size_t k = 0; k < n; k++) { OP &a = o[k], &b = o[(k + 1) % n]; float l = hypotf(b.p.x - a.p.x, b.p.y - a.p.y); if (l < 1e-7f) continue; v3 T{(b.p.x - a.p.x) / l, (b.p.y - a.p.y) / l, 0}; u32 base = (u32)m.v.size(); if (a.p.y < 1e-6f && b.p.y < 1e-6f) continue;
    for (int e = 0; e < 2; e++) for (int j = 0; j <= nth; j++) { float th = a0 + (a1 - a0) * j / nth; const v2& p = e ? b.p : a.p; const v2& N = e ? b.n0 : a.n1; v3 nn = v3{N.x, N.y * sinf(th), N.y * cosf(th)}, tt = v3{T.x, T.y * sinf(th), T.y * cosf(th)}; m.v.push_back({xf(at, cyl(p.x, p.y, th)), xf(R, nn), xf(R, tt), {s + (e ? l : 0), th}, a.mat}); }
    for (int j = 0; j < nth; j++) { u32 p0 = base + j, p1 = p0 + nth + 1; if (a.p.y > 1e-6f) m.i.insert(m.i.end(), {p0, p0 + 1, p1}); if (b.p.y > 1e-6f) m.i.insert(m.i.end(), {p0 + 1, p1 + 1, p1}); } s += l; }
  // the winding above gives outward normals when the outline runs anticlockwise in (x, r) and the angle grows from z to y
  if (part) { std::vector<v2> pl; for (auto& k : o) pl.push_back(k.p); auto t = ears(pl); for (int e = 0; e < 2; e++) { float th = e ? a1 : a0; v3 N = xf(R, v3{0, cosf(th), -sinf(th)} * (e ? 1.f : -1.f)); u32 base = (u32)m.v.size(); for (auto& k : o) m.v.push_back({xf(at, cyl(k.p.x, k.p.y, th)), N, xf(R, {1, 0, 0}), {k.p.x, k.p.y}, k.mat}); for (size_t j = 0; j < t.size(); j += 3) { v3 a = m.v[base + t[j]].p, b = m.v[base + t[j + 1]].p, c = m.v[base + t[j + 2]].p; bool ok = dot(cross(b - a, c - a), N) > 0; m.i.insert(m.i.end(), {base + t[j], base + t[j + (ok ? 1 : 2)], base + t[j + (ok ? 2 : 1)]}); } } }
}
void sheet(Mesh& m, u32 out, u32 in, const Prof& pr, float t, int nu, int nth, float s0, float a0, float a1) {
  std::vector<v2> p(nu + 1), n(nu + 1), q(nu + 1); std::vector<float> arc(nu + 1); for (int k = 0; k <= nu; k++) p[k] = pr(float(k) / nu); arc[0] = s0; for (int k = 1; k <= nu; k++) arc[k] = arc[k - 1] + hypotf(p[k].x - p[k - 1].x, p[k].y - p[k - 1].y);
  for (int k = 0; k <= nu; k++) { v2 a = pr(std::max(0.f, (k - .3f) / nu)), b = pr(std::min(1.f, (k + .3f) / nu)); float dx = b.x - a.x, dy = b.y - a.y, l = std::max(hypotf(dx, dy), 1e-9f); n[k] = {-dy / l, dx / l}; q[k] = {p[k].x - n[k].x * t, p[k].y - n[k].y * t}; } // n: left of travel, the outside
  bool part = a1 - a0 < 2 * PI - 1e-4f; if (part) nth = std::max(2, int(nth * (a1 - a0) / (2 * PI)));
  auto strip = [&](auto P, auto N, auto T, auto S, int cnt, u32 mat, bool flip) { u32 b = (u32)m.v.size(); m.v.resize(b + size_t(cnt + 1) * (nth + 1)); for (int k = 0; k <= cnt; k++) { v2 pp = P(k), nn = N(k), tt = T(k); float s = S(k); for (int j = 0; j <= nth; j++) { float th = a0 + (a1 - a0) * j / nth, sn = sinf(th), cs = cosf(th); m.v[b + size_t(k) * (nth + 1) + j] = {{pp.x, pp.y * sn, pp.y * cs}, {nn.x, nn.y * sn, nn.y * cs}, {tt.x, tt.y * sn, tt.y * cs}, {s, th}, mat}; } }
    for (int k = 0; k < cnt; k++) for (int j = 0; j < nth; j++) { u32 p0 = b + u32(k) * (nth + 1) + j, p1 = p0 + nth + 1; if (flip) m.i.insert(m.i.end(), {p0, p0 + 1, p1, p0 + 1, p1 + 1, p1}); else m.i.insert(m.i.end(), {p0, p1, p0 + 1, p0 + 1, p1, p1 + 1}); } };
  // patch winding (u aft, angle z to y) points inwards for the usual aft-running profile, so the outside is the flipped one
  strip([&](int k) { return p[k]; }, [&](int k) { return n[k]; }, [&](int k) { return v2{n[k].y, -n[k].x}; }, [&](int k) { return arc[k]; }, nu, out, false);
  strip([&](int k) { return q[k]; }, [&](int k) { return v2{-n[k].x, -n[k].y}; }, [&](int k) { return v2{n[k].y, -n[k].x}; }, [&](int k) { return arc[k]; }, nu, in, true);
  v2 e0{-n[0].y, n[0].x}, e1{n[nu].y, -n[nu].x}; strip([&](int k) { return k ? p[0] : q[0]; }, [&](int) { return e0; }, [&](int) { return n[0]; }, [&](int k) { return k * t; }, 1, out, false); strip([&](int k) { return k ? q[nu] : p[nu]; }, [&](int) { return e1; }, [&](int) { return n[nu]; }, [&](int k) { return k * t; }, 1, out, false);
  if (part) for (int e = 0; e < 2; e++) { float th = e ? a1 : a0, sn = sinf(th), cs = cosf(th); v3 N = v3{0, cs, -sn} * (e ? 1.f : -1.f); u32 b = (u32)m.v.size(); for (int k = 0; k <= nu; k++) for (int j = 0; j < 2; j++) { v2 a = j ? q[k] : p[k]; m.v.push_back({cyl(a.x, a.y, th), N, {1, 0, 0}, {arc[k], j * t}, out}); } for (int k = 0; k < nu; k++) { u32 a = b + k * 2; v3 A = m.v[a].p, B = m.v[a + 1].p, C = m.v[a + 2].p; bool ok = dot(cross(B - A, C - A), N) > 0; if (ok) m.i.insert(m.i.end(), {a, a + 1, a + 2, a + 2, a + 1, a + 3}); else m.i.insert(m.i.end(), {a, a + 2, a + 1, a + 2, a + 3, a + 1}); } }
}
void box(Mesh& m, u32 mat, const M34& at, v3 h, float r, int seg) {
  r = std::min(r, std::min(h.x, std::min(h.y, h.z)) * .98f); M34 R = at; R.m[0][3] = R.m[1][3] = R.m[2][3] = 0; std::vector<float> g; for (int k = 0; k <= seg; k++) g.push_back(-1 - tanf((1 - float(k) / seg) * PI / 4)); { size_t n = g.size(); for (size_t k = 0; k < n; k++) g.push_back(-g[n - 1 - k]); } int N = (int)g.size(); v3 in{h.x - r, h.y - r, h.z - r};
  for (int f = 0; f < 6; f++) { int ax = f / 2; float sg = f & 1 ? 1.f : -1.f; u32 b = (u32)m.v.size(); for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) { float c[3], ih[3] = {in.x, in.y, in.z}; float d[3]; int a1 = (ax + 1) % 3, a2 = (ax + 2) % 3; d[ax] = sg; d[a1] = fabsf(g[i]) > 1 ? copysignf(fabsf(g[i]) - 1, g[i]) : 0; d[a2] = fabsf(g[j]) > 1 ? copysignf(fabsf(g[j]) - 1, g[j]) : 0; c[ax] = sg * ih[ax]; c[a1] = copysignf(ih[a1], g[i]); c[a2] = copysignf(ih[a2], g[j]); v3 n = norm({d[0], d[1], d[2]}), p{c[0] + n.x * r, c[1] + n.y * r, c[2] + n.z * r}; float t[3] = {0, 0, 0}; t[a1] = 1; m.v.push_back({xf(at, p), xf(R, n), xf(R, {t[0], t[1], t[2]}), {c[a1], c[a2]}, mat}); }
    for (int i = 0; i + 1 < N; i++) for (int j = 0; j + 1 < N; j++) { u32 p = b + i * N + j, q = p + N; if (sg > 0) m.i.insert(m.i.end(), {p, q, p + 1, p + 1, q, q + 1}); else m.i.insert(m.i.end(), {p, p + 1, q, p + 1, q + 1, q}); } }
}
void rod(Mesh& m, u32 mat, v3 a, v3 b, float r0, float r1, int n) { if (r1 < 0) r1 = r0; float l = len(b - a); if (l > .09f) tubes.push_back({&m, {a, b}, std::max(r0, r1), false}); float e = std::min(.18f * std::min(r0, r1), .002f); turn(m, mat, {{0, 0, -1}, {l, 0, -1}, {l, r1, e}, {0, r0, e}}, n, frameX(a, b - a)); }
void ball(Mesh& m, u32 mat, v3 c, float r, int n) { patch(m, n, n * 2, mat, [=](float u, float w) { float a = u * PI, b = w * 2 * PI; return SP{c + v3{-cosf(a), sinf(a) * sinf(b), sinf(a) * cosf(b)} * r, {a, b}}; }); }
std::vector<PipeEnd> pipeEnds; std::vector<Tube> tubes; std::vector<Rung> rungs; std::map<std::string, std::vector<v3>> courses;
std::vector<v3> pipe(Mesh& m, u32 mat, const std::vector<v3>& p, float r, int n, bool closed, int per) {
  struct Note { Mesh& m; const std::vector<v3>& p; float r; bool on; u32 v0; ~Note() { if (on) for (int e = 0; e < 2; e++) pipeEnds.push_back({&m, v0, (u32)m.v.size(), e ? p.back() : p[0], r}); } } note{m, p, r, !closed, (u32)m.v.size()};
  int K = (int)p.size(), segs = closed ? K : K - 1; std::vector<v3> c; auto P = [&](int k) { if (closed) return p[(k + K * 4) % K]; if (k < 0) return p[0] * 2 - p[1]; if (k >= K) return p[K - 1] * 2 - p[K - 2]; return p[k]; };
  for (int s = 0; s < segs; s++) { v3 a = P(s - 1), b = P(s), d = P(s + 1), e = P(s + 2); float t1 = std::max(sqrtf(len(b - a)), 1e-3f), t2 = std::max(sqrtf(len(d - b)), 1e-3f), t3 = std::max(sqrtf(len(e - d)), 1e-3f); v3 m1 = (b - a) * (1 / t1) - (d - a) * (1 / (t1 + t2)) + (d - b) * (1 / t2), m2 = (d - b) * (1 / t2) - (e - b) * (1 / (t2 + t3)) + (e - d) * (1 / t3); m1 = m1 * t2; m2 = m2 * t2; // centripetal curve: no loops at uneven spacing
    for (int j = 0; j < per; j++) { float t = float(j) / per, q = t * t, w = q * t; c.push_back(b * (2 * w - 3 * q + 1) + m1 * (w - 2 * q + t) + d * (-2 * w + 3 * q) + m2 * (w - q)); } }
  if (!closed) c.push_back(p[K - 1]); int N = (int)c.size(); std::vector<v3> T(N), U(N); for (int k = 0; k < N; k++) { v3 a = closed ? c[(k + N - 1) % N] : c[std::max(0, k - 1)], b = closed ? c[(k + 1) % N] : c[std::min(N - 1, k + 1)]; T[k] = norm(b - a); }
  U[0] = norm(cross(T[0], fabsf(T[0].x) < .9f ? v3{1, 0, 0} : v3{0, 1, 0})); for (int k = 1; k < N; k++) U[k] = norm(U[k - 1] - T[k] * dot(U[k - 1], T[k])); float tw = 0; if (closed) { v3 e = norm(U[N - 1] - T[0] * dot(U[N - 1], T[0])); tw = atan2f(dot(cross(e, U[0]), T[0]), dot(e, U[0])); }
  u32 b = (u32)m.v.size(); int L = closed ? N + 1 : N; float s = 0; for (int k = 0; k < L; k++) { int q = k % N; if (k) s += len(c[q] - c[(k - 1) % N]); float rot = closed ? tw * k / N : 0; v3 V = cross(T[q], U[q]); for (int j = 0; j <= n; j++) { float a = 2 * PI * j / n + rot; v3 d = U[q] * cosf(a) + V * sinf(a); m.v.push_back({c[q] + d * r, d, T[q], {s, a}, mat}); } }
  for (int k = 0; k + 1 < L; k++) for (int j = 0; j < n; j++) { u32 x = b + k * (n + 1) + j, y = x + n + 1; m.i.insert(m.i.end(), {x, x + 1, y, x + 1, y + 1, y}); }
  if (!closed) for (int e = 0; e < 2; e++) { int k = e ? N - 1 : 0; v3 d = e ? T[k] : -T[k]; u32 o = (u32)m.v.size(); m.v.push_back({c[k], d, U[k], {0, 0}, mat}); v3 V = cross(T[k], U[k]); for (int j = 0; j <= n; j++) { float a = 2 * PI * j / n; m.v.push_back({c[k] + (U[k] * cosf(a) + V * sinf(a)) * r, d, U[k], {r, a}, mat}); } for (int j = 0; j < n; j++) if (e) m.i.insert(m.i.end(), {o, o + 1 + j, o + 2 + j}); else m.i.insert(m.i.end(), {o, o + 2 + j, o + 1 + j}); }
  tubes.push_back({&m, c, r, closed}); return c;
}
void prism(Mesh& m, u32 mat, const M34& at, const std::vector<v2>& o0, float depth, float bev) {
  std::vector<v2> o = o0; float A = 0; size_t n = o.size(); for (size_t k = 0; k < n; k++) A += o[k].x * o[(k + 1) % n].y - o[(k + 1) % n].x * o[k].y; if (A < 0) std::reverse(o.begin(), o.end()); M34 R = at; R.m[0][3] = R.m[1][3] = R.m[2][3] = 0; auto t = ears(o); std::vector<v2> N(n), in(n); // N: outward normal at each corner
  for (size_t k = 0; k < n; k++) { v2 a = o[(k + n - 1) % n], b = o[k], c = o[(k + 1) % n]; v2 u{b.y - a.y, a.x - b.x}, w{c.y - b.y, b.x - c.x}; float lu = hypotf(u.x, u.y), lw = hypotf(w.x, w.y); v2 s{u.x / lu + w.x / lw, u.y / lu + w.y / lw}; float l = std::max(hypotf(s.x, s.y), .3f); N[k] = {s.x / l, s.y / l}; in[k] = {b.x - N[k].x * bev, b.y - N[k].y * bev}; }
  for (int e = 0; e < 2; e++) { u32 b = (u32)m.v.size(); float x = e ? depth : 0; for (size_t k = 0; k < n; k++) m.v.push_back({xf(at, {x, in[k].x, in[k].y}), xf(R, {e ? 1.f : -1.f, 0, 0}), xf(R, {0, 1, 0}), in[k], mat}); for (size_t j = 0; j < t.size(); j += 3) if (e) m.i.insert(m.i.end(), {b + t[j], b + t[j + 1], b + t[j + 2]}); else m.i.insert(m.i.end(), {b + t[j], b + t[j + 2], b + t[j + 1]}); }
  const float xs[4] = {0, bev, depth - bev, depth}; for (size_t k = 0; k < n; k++) { size_t q = (k + 1) % n; v2 d{o[q].y - o[k].y, o[k].x - o[q].x}; float l = hypotf(d.x, d.y); if (l < 1e-9f) continue; v3 nn{0, d.x / l, d.y / l}; for (int e = 0; e < 3; e++) { u32 b = (u32)m.v.size(); for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { int c = e + j; const v2& P = (c == 0 || c == 3) ? in[i ? q : k] : o[i ? q : k]; v3 nb = norm(v3{e == 0 ? -.7f : e == 2 ? .7f : 0, nn.y, nn.z}); m.v.push_back({xf(at, {xs[c], P.x, P.y}), xf(R, nb), xf(R, {1, 0, 0}), {xs[c], float(k) + i}, mat}); } m.i.insert(m.i.end(), {b, b + 1, b + 2, b + 1, b + 3, b + 2}); } }
}
void gear(Mesh& m, u32 mat, const M34& at, float pr, int z, float w, float bore, float) {
  float md = 2 * pr / z, ra = pr + md, rf = pr - 1.25f * md; std::vector<v2> o; for (int k = 0; k < z; k++) { float a = 2 * PI * k / z, p = 2 * PI / z; const v2 q[8] = {{-.50f, rf}, {-.30f, rf}, {-.245f, pr - .5f * md}, {-.17f, pr + .4f * md}, {-.09f, ra}, {.09f, ra}, {.17f, pr + .4f * md}, {.245f, pr - .5f * md}}; for (auto& c : q) o.push_back({sinf(a + c.x * p) * c.y, cosf(a + c.x * p) * c.y}); }
  rungs.push_back({&m, xf(at, {0, 0, 0}), norm(xf(at, {1, 0, 0}) - xf(at, {0, 0, 0})), -w / 2 - .001f, w / 2 + .001f, rf * .985f, ra * 1.002f, z}); prism(m, mat, mul(at, ::at({-w / 2, 0, 0})), o, w, md * .12f); float hub = std::max(bore * 1.7f, .012f); turn(m, mat, {{-w * .72f, bore}, {w * .72f, bore}, {w * .72f, hub, .002f}, {-w * .72f, hub, .002f}}, 40, at); // teeth and web in one plate, with a thicker hub
}
void flange(Mesh& m, u32 mat, float x, float r, float h, float w, int nb, float br, int nth) {
  turn(m, mat, {{x - w, r - .003f}, {x + w, r - .003f}, {x + w, r + h, .0012f}, {x + .0006f, r + h, .0009f}, {x, r + h - .002f, .0002f}, {x - .0006f, r + h, .0009f}, {x - w, r + h, .0012f}}, nth);
  for (int k = 0; k < nb; k++) { float a = (k + .5f) / nb * 2 * PI; v3 p = cyl(x, r + h * .52f, a); bolt(m, p + v3{w, 0, 0}, {1, 0, 0}, br, br * 1.5f, M_BOLT); bolt(m, p - v3{w, 0, 0}, {-1, 0, 0}, br, br * 1.2f, M_BOLT); }
}
void blades(Mesh& m, const Row& R) {
  Mesh b; auto sec = [&](float s) { Foil f; const Foil &a = R.root, &c = R.tip; f.r = lerp(a.r, c.r, s); f.x = lerp(a.x, c.x, s); f.chord = lerp(a.chord, c.chord, s); f.stag = lerp(a.stag, c.stag, s) * DEG; f.turnDeg = lerp(a.turnDeg, c.turnDeg, s); f.thick = lerp(a.thick, c.thick, s); f.th = lerp(a.th, c.th, s) + R.bow * 4 * s * (1 - s); return f; };
  auto pt = [&](const Foil& f, float c, float side, float s) { float h = f.thick / .2f * (.2969f * sqrtf(std::max(c, 0.f)) - .1260f * c - .3516f * c * c + .2843f * c * c * c - .1036f * c * c * c * c) * .82f + .004f * sqrtf(c) * (1 - c * c * c * c * c * c), k = tanf(f.turnDeg * .5f * DEG), d = c * f.chord, off = (k * c * (1 - c) + side * h) * f.chord, cz = cosf(f.stag), sz = sinf(f.stag); float X = f.x + d * cz - sz * off, r = R.in ? lerp(R.in(X) + R.gapIn, R.out(X) - R.gapOut, s) : f.r; return cyl(X, r, f.th + (-d * sz - cz * off) / r); };
  patch(b, R.ns, R.nc * 2, R.mat, [&](float u, float w) { Foil f = sec(u); float phi = (w * 2 - 1) * PI, sn = sinf(phi * .5f), c = sn * sn; return SP{pt(f, c, sn < 0 ? -1.f : 1.f, u), {u, c * f.chord * (sn < 0 ? -1.f : 1.f)}}; }, true);
  for (int e = 0; e < (R.caps ? 2 : 0); e++) patch(b, R.nc, 1, R.mat, [&](float u, float w) { Foil f = sec(e ? 1.f : 0.f); float q = sinf(u * PI * .5f), c = q * q; return SP{pt(f, c, w * 2 - 1, float(e)), {float(e), c * f.chord}}; }, e == 0);
  // both caps: the tip looks outwards, the root inwards
  { Rung g{&m, {}, {1, 0, 0}, 1e9f, -1e9f, 1e9f, 0, R.n}; for (auto& v : b.v) { const float r = hypotf(v.p.y, v.p.z); g.a0 = std::min(g.a0, v.p.x); g.a1 = std::max(g.a1, v.p.x); g.r0 = std::min(g.r0, r); g.r1 = std::max(g.r1, r); } rungs.push_back(g); }
  for (int k = 0; k < R.n; k++) m.add(b, spinX((k + R.phase) * 2 * PI / R.n));
}
