// Small vector maths. Engine space: +X aft, +Y up, +Z to the viewer's right when looking into the inlet. Metres.
#pragma once
#include <atomic>
#include <thread>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
typedef uint32_t u32;
const float PI = 3.14159265358979f, DEG = PI / 180.f;
struct v2 { float x = 0, y = 0; };
struct v3 { float x = 0, y = 0, z = 0; };
struct v4 { float x = 0, y = 0, z = 0, w = 0; };
inline v3 operator+(v3 a, v3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline v3 operator-(v3 a, v3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline v3 operator-(v3 a) { return {-a.x, -a.y, -a.z}; }
inline v3 operator*(v3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline v3 operator*(float s, v3 a) { return a * s; }
inline v3 operator*(v3 a, v3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline float dot(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline v3 cross(v3 a, v3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(v3 a) { return sqrtf(dot(a, a)); }
inline v3 norm(v3 a) { float l = len(a); return l > 1e-20f ? a * (1 / l) : v3{0, 1, 0}; }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline v3 lerp(v3 a, v3 b, float t) { return a + (b - a) * t; }
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sat(float x) { return clampf(x, 0, 1); }
inline float smooth(float a, float b, float x) { float t = sat((x - a) / (b - a)); return t * t * (3 - 2 * t); }
// 3x4 row-major affine transform, the layout D3D12 instance descriptors use.
struct M34 { float m[3][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}}; };
inline v3 xf(const M34& a, v3 p) { return {a.m[0][0] * p.x + a.m[0][1] * p.y + a.m[0][2] * p.z + a.m[0][3], a.m[1][0] * p.x + a.m[1][1] * p.y + a.m[1][2] * p.z + a.m[1][3], a.m[2][0] * p.x + a.m[2][1] * p.y + a.m[2][2] * p.z + a.m[2][3]}; }
// Rotation about the engine axis: angle runs from +Z towards +Y, anticlockwise seen from the front, the way the fan turns.
inline M34 spinX(float a) { M34 r; float c = cosf(a), s = sinf(a); r.m[1][1] = c; r.m[1][2] = s; r.m[2][1] = -s; r.m[2][2] = c; return r; }
// Point on a cylinder about the engine axis.
inline v3 cyl(float x, float r, float th) { return {x, r * sinf(th), r * cosf(th)}; }
// Smooth curve through points with increasing x (monotone cubic: never overshoots).
struct Curve {
  std::vector<v2> p; std::vector<float> m;
  Curve(std::initializer_list<v2> l) : p(l) { set(); }
  Curve(const v2* a, size_t n) : p(a, a + n) { set(); }
  void set() {
    size_t n = p.size(); std::vector<float> d(n - 1); m.resize(n);
    for (size_t i = 0; i + 1 < n; i++) d[i] = (p[i + 1].y - p[i].y) / (p[i + 1].x - p[i].x);
    m[0] = d[0]; m[n - 1] = d[n - 2];
    for (size_t i = 1; i + 1 < n; i++) { float h0 = p[i].x - p[i - 1].x, h1 = p[i + 1].x - p[i].x; m[i] = d[i - 1] * d[i] <= 0 ? 0 : 3 * (h0 + h1) / ((2 * h1 + h0) / d[i - 1] + (h1 + 2 * h0) / d[i]); }
  }
  float operator()(float x) const {
    if (x <= p.front().x) return p.front().y; if (x >= p.back().x) return p.back().y;
    size_t i = 0; while (x > p[i + 1].x) i++;
    float h = p[i + 1].x - p[i].x, t = (x - p[i].x) / h, t2 = t * t, t3 = t2 * t;
    return (2 * t3 - 3 * t2 + 1) * p[i].y + (t3 - 2 * t2 + t) * h * m[i] + (-2 * t3 + 3 * t2) * p[i + 1].y + (t3 - t2) * h * m[i + 1];
  }
};
// Calls f(0) .. f(n - 1), spread over the processor's cores in helpings of piece.
template <class F> void forAll(int n, int piece, F f) { std::atomic<int> next{0}; auto work = [&] { for (int a; (a = next.fetch_add(piece)) < n;) for (int k = a; k < std::min(n, a + piece); k++) f(k); }; const int m = std::min({int(std::thread::hardware_concurrency()), (n + piece - 1) / piece, 24}); std::vector<std::thread> t; for (int k = 1; k < m; k++) t.emplace_back(work); work(); for (auto& q : t) q.join(); }
