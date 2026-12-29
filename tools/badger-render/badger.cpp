// A honey badger, modelled, furred and path traced in plain C++. No libraries except zlib for the PNG file.
//
// Shapes are signed distance fields turned into triangles. Fur is real geometry: every hair is a curved,
// tapering strand. Both live in one BVH and are lit by softboxes and a dim studio, with several light bounces.
//
//   ./build.sh
//   ./badger out.png [--size 1200] [--spp 128] [--layer full|head|tail|paw] [--yaw 0] [--pitch 0] [--blink 0] [--hairs 1]
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#include <zlib.h>

// ───────────────────────── maths ─────────────────────────
constexpr float PI = 3.14159265f;
struct V { float x = 0, y = 0, z = 0; };
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, V b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline V operator/(V a, V b) { return {a.x / b.x, a.y / b.y, a.z / b.z}; }
inline V operator-(V a) { return {-a.x, -a.y, -a.z}; }
inline V &operator+=(V &a, V b) { a = a + b; return a; }
inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V a) { return std::sqrt(dot(a, a)); }
inline V norm(V a) { float l = len(a); return l > 1e-12f ? a * (1 / l) : V{0, 1, 0}; }
inline V mix(V a, V b, float t) { return a * (1 - t) + b * t; }
inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
inline float clampf(float x, float a = 0, float b = 1) { return x < a ? a : x > b ? b : x; }
inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline float maxc(V a) { return std::max(a.x, std::max(a.y, a.z)); }
inline V rotY(V p, float a) { float c = std::cos(a), s = std::sin(a); return {c * p.x + s * p.z, p.y, -s * p.x + c * p.z}; }
inline V rotX(V p, float a) { float c = std::cos(a), s = std::sin(a); return {p.x, c * p.y - s * p.z, s * p.y + c * p.z}; }
inline V rotZ(V p, float a) { float c = std::cos(a), s = std::sin(a); return {c * p.x - s * p.y, s * p.x + c * p.y, p.z}; }

struct Rng {
  uint64_t s;
  explicit Rng(uint64_t seed) : s(seed * 0x9E3779B97F4A7C15ull + 0x1234567ull) { u(); u(); }
  float u() { s ^= s >> 12; s ^= s << 25; s ^= s >> 27; return float((s * 2685821657736338717ull) >> 40) * (1.f / 16777216.f); }
  float n() { return u() + u() + u() + u() - 2.f; }  // roughly normal, about -1..1
};
inline float hash(int x, int y, int z) {
  uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(z) * 2147483647u;
  h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
  return (h & 0xffffff) / 16777216.f;
}
float noise(V p) {
  int X = (int)std::floor(p.x), Y = (int)std::floor(p.y), Z = (int)std::floor(p.z);
  float fx = p.x - X, fy = p.y - Y, fz = p.z - Z;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); fz = fz * fz * (3 - 2 * fz);
  float r = 0;
  for (int i = 0; i < 8; i++) {
    int a = i & 1, b = i >> 1 & 1, c = i >> 2;
    r += hash(X + a, Y + b, Z + c) * (a ? fx : 1 - fx) * (b ? fy : 1 - fy) * (c ? fz : 1 - fz);
  }
  return r * 2 - 1;
}
void basis(V n, V &t, V &b) { t = norm(std::fabs(n.y) < .9f ? cross(n, {0, 1, 0}) : cross(n, {1, 0, 0})); b = cross(n, t); }

// ───────────────────────── shapes ─────────────────────────
float ell(V p, V c, V r) { V q = p - c; float a = len(q / r), b = len(q / (r * r)); return b < 1e-6f ? -std::min(r.x, std::min(r.y, r.z)) : a * (a - 1) / b; }
float smin(float a, float b, float k) { float h = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }
float smax(float a, float b, float k) { return -smin(-a, -b, k); }
float cone(V p, V a, V b, float ra, float rb) { V u = b - a; float t = clampf(dot(p - a, u) / dot(u, u)); return len(p - a - u * t) - mixf(ra, rb, t); }

float gBlink = 0;
const float EYE_R = .172f;
inline V eyeC(float side) { return {side * .375f, .070f, .765f}; }
V eyeLocal(V p, float side) { V q = p - eyeC(side); q = rotY(q, -side * .34f); q = rotX(q, .06f); return rotZ(q, side * .13f); }

float headSDF(V p) {
  V q{std::fabs(p.x), p.y, p.z};
  float d = ell(q, {0, .12f, -.10f}, {.93f, .74f, .88f});
  d = smin(d, ell(q, {.46f, -.22f, .22f}, {.44f, .42f, .52f}), .28f);      // cheeks
  d = smin(d, ell(q, {0, .20f, .52f}, {.42f, .30f, .40f}), .30f);          // brow to bridge
  d = smin(d, ell(q, {0, -.17f, .88f}, {.33f, .27f, .47f}), .22f);         // muzzle
  d = smin(d, ell(q, {.155f, -.285f, 1.07f}, {.205f, .165f, .235f}), .09f);// lips
  float jaw = ell(q, {0, -.47f, .74f}, {.29f, .135f, .47f});
  d = smin(d, jaw, .035f);
  d = smin(d, ell(q, {.42f, .235f, .66f}, {.24f, .085f, .13f}), .20f);     // brow ridge
  // Mouth line, turned up at the corners.
  float my = -.405f + .30f * q.x * q.x + (q.x > .18f ? (q.x - .18f) * .50f : 0);
  float groove = std::max(std::max(std::fabs(p.y - my) - .010f, q.x - .36f), .60f - p.z);
  d = smax(d, -groove, .022f);
  float phil = std::max(std::max(q.x - .006f, std::fabs(p.y + .285f) - .10f), 1.f - p.z);
  d = smax(d, -phil, .03f);
  // Eyelids: a slightly bigger ball with an almond cut out of it.
  float s = p.x < 0 ? -1.f : 1.f;
  V e = eyeLocal(p, s);
  d = smax(d, -(len(e) - EYE_R * 1.03f), .03f);
  float lid = len(e) - EYE_R * 1.13f;
  float open = 1 - gBlink, R = .190f, k = R - EYE_R * mixf(.02f, .68f, open);
  float yy = e.y + EYE_R * .20f * open + (1 - open) * EYE_R * .35f;
  float almond = std::max(len({e.x, yy + k, 0}) - R, len({e.x, yy - k, 0}) - R);
  if (gBlink < .97f) lid = smax(lid, -std::max(almond, -e.z), .016f);
  lid = std::max(lid, -(len(e) - EYE_R * 1.02f));
  d = smin(d, lid, .035f);
  // Ears: small cups set low on the head.
  V a = q - V{.845f, .215f, -.10f}; a = rotZ(a, .55f); a = rotY(a, -.35f);
  float ear = ell(a, {0, .07f, 0}, {.17f, .20f, .10f});
  ear = smax(ear, -ell(a, {0, .09f, .09f}, {.115f, .145f, .095f}), .03f);
  return smin(d, ear, .06f);
}
float noseSDF(V p) {
  V q{std::fabs(p.x), p.y, p.z};
  float d = ell(q, {0, -.085f, 1.285f}, {.185f, .120f, .110f});
  d = smin(d, ell(q, {.105f, -.095f, 1.270f}, {.095f, .092f, .105f}), .05f);
  d = smax(d, -ell(q, {.088f, -.108f, 1.392f}, {.036f, .030f, .055f}), .025f);
  d = smax(d, -ell(q, {.165f, -.120f, 1.345f}, {.050f, .013f, .060f}), .018f);
  d = smax(d, -(std::max(q.x - .003f, p.y + .10f)), .018f);
  return d;
}
float bodySDF(V p) {
  float d = ell(p, {0, -1.28f, -.62f}, {1.16f, 1.02f, 1.05f});
  return smin(d, ell(p, {0, -.62f, -.42f}, {.86f, .72f, .78f}), .4f);
}
float toothSDF(V p) { V q{std::fabs(p.x), p.y, p.z}; return cone(q, {.205f, -.375f, 1.165f}, {.213f, -.470f, 1.190f}, .026f, .004f); }

// One paw, hanging over an edge: top at y = 0, toes to the front.
const float TOE_X[4] = {-.225f, -.078f, .078f, .225f};
float pawSDF(V p) {
  float d = ell(p, {0, .02f, -.22f}, {.31f, .20f, .42f});
  for (int i = 0; i < 4; i++) {
    float o = std::fabs(TOE_X[i]) > .1f ? .0f : .045f;
    d = smin(d, ell(p, {TOE_X[i], -.055f, .115f + o}, {.092f, .125f, .165f}), .045f);
  }
  return d;
}
// A smooth tapering tube along a curve.
template <class C, class R> float tube(V p, int n, C at, R radius) {
  float d = 1e9f; V a = at(0.f);
  for (int i = 1; i <= n; i++) { V b = at(float(i) / n); d = std::min(d, cone(p, a, b, radius(float(i - 1) / n), radius(float(i) / n))); a = b; }
  return d;
}
float clawSDF(V p) {
  float d = 1e9f;
  for (int i = 0; i < 4; i++) {
    float o = std::fabs(TOE_X[i]) > .1f ? .0f : .045f, x = TOE_X[i];
    const float grown[4] = {.90f, 1.06f, 1.f, .84f}, lean[4] = {-.012f, .006f, -.004f, .014f};
    float g = grown[i];
    V a{x, -.045f, .150f + o}, b{x * 1.02f + lean[i], -.070f, .150f + o + .235f * g}, c{x * 1.05f + lean[i] * 2, -.070f - .185f * g, .165f + o + .175f * g};
    d = std::min(d, tube(p, 14, [&](float t) { return a * ((1 - t) * (1 - t)) + b * (2 * t * (1 - t)) + c * (t * t); },
                         [](float t) { return .005f + .043f * std::pow(1 - t, .55f); }));
  }
  return d;
}
V tailPoint(float t) { return {.20f * std::sin(t * 2.2f) + .30f * t, 1.55f * t, .0f}; }
float tailSDF(V p) { return tube(p, 28, tailPoint, [](float t) { return .13f - .06f * t; }); }

// ───────────────────────── scene ─────────────────────────
enum Mat : uint8_t { SKIN, NOSE, CLAW, TOOTH, HAIR };
struct Mesh { std::vector<V> p, n; Mat mat; };  // three entries per triangle
struct Prim { V a, b, c; V na, nb, nc; V col; Mat mat; };  // hair: a→b, radii in na.x / na.y, tangent nb
struct Strand { std::vector<V> pts; float r; V root, tip; };

template <class F> void parallel(int n, F f) {
  std::atomic<int> next{0}; std::vector<std::thread> ts;
  int c = std::max(1u, std::thread::hardware_concurrency());
  for (int i = 0; i < c; i++) ts.emplace_back([&] { for (int k; (k = next++) < n;) f(k); });
  for (auto &t : ts) t.join();
}
template <class F> V grad(F &f, V p, float e = .002f) {
  return norm({f(p + V{e, 0, 0}) - f(p - V{e, 0, 0}), f(p + V{0, e, 0}) - f(p - V{0, e, 0}), f(p + V{0, 0, e}) - f(p - V{0, 0, e})});
}
// Marching tetrahedra.
template <class F> Mesh meshOf(F f, V lo, V hi, float h, Mat mat) {
  int nx = int((hi.x - lo.x) / h) + 2, ny = int((hi.y - lo.y) / h) + 2, nz = int((hi.z - lo.z) / h) + 2;
  std::vector<float> g(size_t(nx) * ny * nz);
  auto at = [&](int x, int y, int z) -> float & { return g[(size_t(z) * ny + y) * nx + x]; };
  auto pos = [&](int x, int y, int z) { return V{lo.x + x * h, lo.y + y * h, lo.z + z * h}; };
  parallel(nz, [&](int z) { for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) at(x, y, z) = f(pos(x, y, z)); });
  static const int T[6][4] = {{0, 5, 1, 6}, {0, 1, 2, 6}, {0, 2, 3, 6}, {0, 3, 7, 6}, {0, 7, 4, 6}, {0, 4, 5, 6}};
  static const int C[8][3] = {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}, {0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}};
  std::vector<std::vector<V>> parts(nz);
  parallel(nz - 1, [&](int z) {
    auto &out = parts[z];
    for (int y = 0; y < ny - 1; y++) for (int x = 0; x < nx - 1; x++) {
      float d[8]; V p[8]; int in = 0;
      for (int i = 0; i < 8; i++) { d[i] = at(x + C[i][0], y + C[i][1], z + C[i][2]); in += d[i] < 0; }
      if (!in || in == 8) continue;
      for (int i = 0; i < 8; i++) p[i] = pos(x + C[i][0], y + C[i][1], z + C[i][2]);
      for (auto &t : T) {
        int I[4], O[4], ni = 0, no = 0;
        for (int k : t) (d[k] < 0 ? I[ni++] : O[no++]) = k;
        auto cut = [&](int i, int o) { return mix(p[i], p[o], d[i] / (d[i] - d[o])); };
        if (ni == 1) for (int k = 0; k < 3; k++) out.push_back(cut(I[0], O[k]));
        else if (ni == 3) for (int k = 0; k < 3; k++) out.push_back(cut(I[k], O[0]));
        else if (ni == 2) {
          V a = cut(I[0], O[0]), b = cut(I[0], O[1]), c = cut(I[1], O[1]), e = cut(I[1], O[0]);
          for (V v : {a, b, c, a, c, e}) out.push_back(v);
        }
      }
    }
  });
  Mesh m; m.mat = mat;
  for (auto &q : parts) m.p.insert(m.p.end(), q.begin(), q.end());
  m.n.resize(m.p.size());
  parallel(int(m.p.size() / 4096) + 1, [&](int k) { for (size_t i = size_t(k) * 4096; i < std::min(m.p.size(), size_t(k + 1) * 4096); i++) m.n[i] = grad(f, m.p[i]); });
  return m;
}

// ───────────────────────── fur ─────────────────────────
const V SILVER{.80f, .775f, .73f}, GREY{.34f, .325f, .31f}, DARK{.030f, .026f, .025f}, BROWN{.075f, .055f, .043f};
struct Groom { float length = 0, lift = .4f, radius = .0021f, bend = .5f, clump = .5f, density = 1; V flow, root, tip; };

template <class F, class G> void grow(std::vector<Strand> &out, F f, const Mesh &m, int count, G groom, uint64_t seed) {
  size_t nt = m.p.size() / 3; std::vector<float> cdf(nt); float sum = 0;
  for (size_t i = 0; i < nt; i++) { sum += len(cross(m.p[i * 3 + 1] - m.p[i * 3], m.p[i * 3 + 2] - m.p[i * 3])); cdf[i] = sum; }
  const int B = 256; std::vector<std::vector<Strand>> parts(B);
  parallel(B, [&](int bi) {
    Rng r(seed * 1000 + bi);
    for (int i = 0; i < count / B; i++) {
      size_t t = std::min<size_t>(nt - 1, std::lower_bound(cdf.begin(), cdf.end(), r.u() * sum) - cdf.begin());
      float a = std::sqrt(r.u()), b = r.u();
      V p = m.p[t * 3] * (1 - a) + m.p[t * 3 + 1] * (a * (1 - b)) + m.p[t * 3 + 2] * (a * b), n = grad(f, p);
      Groom g = groom(p, n, r);
      if (g.length < .004f || r.u() > g.density) continue;
      float L = g.length * (.72f + .5f * r.u());
      V flow = g.flow - n * dot(g.flow, n); flow = norm(flow + V{1e-5f, 0, 0});
      // Low waves so that neighbours lie together, then a little of its own mind.
      V wave{noise(p * 5.f), noise(p * 5.f + V{31, 0, 0}), noise(p * 5.f + V{0, 57, 0})};
      V own{r.n(), r.n(), r.n()};
      V dir = norm(n * g.lift + flow * (1 - g.lift) + wave * .20f + own * .075f);
      if (dot(dir, n) < .10f) dir = norm(dir + n * (.12f - dot(dir, n)));
      // Tufts: tips lean towards the centre of a small cell.
      float cs = std::max(.030f, g.length * .30f);
      V c{std::floor(p.x / cs), std::floor(p.y / cs), std::floor(p.z / cs)};
      V centre = (c + V{hash(c.x, c.y, c.z), hash(c.x + 7, c.y, c.z), hash(c.x, c.y + 9, c.z)}) * cs;
      V pull = centre - p; pull = pull - n * dot(pull, n);
      int S = L > .12f ? 6 : L > .05f ? 4 : 3;
      Strand s; s.r = g.radius * (.75f + .5f * r.u()); s.root = g.root; s.tip = g.tip;
      V q = p - n * .006f; s.pts.push_back(q);
      V side = norm(cross(dir, n) + V{1e-5f, 0, 0}); float curl = r.n() * .16f;
      for (int k = 1; k <= S; k++) {
        float u = float(k) / S;
        V d = norm(dir + (flow * .9f + V{0, -.35f, 0} - n * .25f) * (g.bend * u) + side * (curl * u));
        q = q + d * (L / S);
        s.pts.push_back(q + pull * (g.clump * u * u));
      }
      // Never let a hair dive back under the skin.
      for (size_t k = 1; k < s.pts.size(); k++) { float dd = f(s.pts[k]); if (dd < .004f) s.pts[k] += n * (.004f - dd); }
      parts[bi].push_back(std::move(s));
    }
  });
  for (auto &q : parts) for (auto &s : q) out.push_back(std::move(s));
}

Groom headGroom(V p, V n, Rng &r) {
  Groom g; V q{std::fabs(p.x), p.y, p.z};
  float s = p.x < 0 ? -1.f : 1.f; V e = eyeLocal(p, s);
  float eye = len(e) - EYE_R, nose = noseSDF(p);
  float muzzle = smooth(.55f, 1.00f, p.z), back = smooth(.25f, -.5f, p.z);
  g.length = mixf(.215f, .058f, muzzle);
  g.length = mixf(g.length, .30f, back);
  g.length *= mixf(.32f, 1.f, smooth(.02f, .30f, eye));
  if (eye < .022f && e.z > 0) g.length = std::min(g.length, .020f);
  g.length *= smooth(.004f, .10f, nose);
  if (nose < .006f) g.length = 0;
  float my = -.405f + .30f * q.x * q.x + (q.x > .18f ? (q.x - .18f) * .50f : 0);
  float lip = std::fabs(p.y - my);
  if (p.z > .4f && q.x < .34f && lip < .05f) g.length *= smooth(.004f, .05f, lip);
  float ear = len(q - V{.86f, .28f, -.10f});
  float inEar = smooth(.27f, .19f, ear);
  g.length = mixf(g.length, .062f, inEar);
  g.lift = mixf(.27f, .22f, muzzle); g.lift = mixf(g.lift, .5f, inEar);
  g.bend = .55f; g.clump = mixf(.68f, .2f, muzzle);
  g.flow = V{p.x * .75f, .10f + (p.y - .05f) * .55f, -.85f};
  g.flow += norm(p - eyeC(s)) * (.55f * smooth(.10f, .01f, eye));
  if (p.y < -.1f) g.flow += V{clampf(p.x * 3.f, -1, 1) * .25f, -.45f, -.35f} * smooth(.0f, -.45f, p.y);
  g.radius = mixf(.0029f, .0021f, muzzle);
  // The silver mantle: starts just over the eyes, passes above the ears.
  float edge = .325f + .05f * noise(p * 7.f) + .035f * r.n() - .05f * smooth(.15f, .0f, q.x) + .03f * smooth(.4f, .8f, q.x);
  float mantle = smooth(-.015f, .035f, p.y - edge);
  float tone = .5f + .5f * noise(p * 9.f);
  V dark = mix(DARK, BROWN, .45f * tone + .15f * r.u());
  V light = mix(SILVER, GREY, clampf(.30f * back + .12f * r.u() * r.u() + .30f * tone * tone));
  g.root = mix(dark, light * .82f, mantle); g.tip = mix(dark * 1.5f, light, mantle);
  if (inEar > .5f) { g.root = mix(g.root, DARK, .6f); g.tip = mix(g.tip, GREY * .55f, .5f); }
  g.length *= mixf(1.f, 1.12f, mantle);
  return g;
}
Groom bodyGroom(V p, V n, Rng &r) {
  Groom g; g.length = .30f; g.lift = .32f; g.bend = .7f; g.clump = .6f; g.radius = .0026f;
  g.flow = V{p.x * .5f, -1.f, -.15f};
  float edge = -.30f - .55f * std::fabs(p.x) * smooth(0, -1.2f, p.z) + .06f * noise(p * 5.f) + .04f * r.n() + smooth(-.55f, .1f, p.z) * 1.6f;
  float mantle = smooth(-.04f, .05f, p.y - edge);
  V dark = mix(DARK, BROWN, .25f + .35f * r.u()), light = mix(SILVER, GREY, .25f + .4f * r.u());
  g.root = mix(dark, light * .8f, mantle); g.tip = mix(dark * 1.4f, light, mantle);
  return g;
}
Groom pawGroom(V p, V n, Rng &r) {
  Groom g; g.length = mixf(.13f, .070f, smooth(-.2f, .2f, p.z)); g.lift = .36f; g.bend = .5f; g.clump = .5f; g.radius = .0024f;
  float claw = clawSDF(p); g.length *= mixf(.45f, 1.f, smooth(-.02f, .05f, claw));
  g.flow = V{p.x * .4f, -.35f, 1.f};
  V dark = mix(DARK, BROWN, .25f + .35f * r.u()); g.root = dark; g.tip = dark * 1.6f; return g;
}
Groom tailGroom(V p, V n, Rng &r) {
  Groom g; float t = clampf(p.y / 1.55f);
  g.length = mixf(.24f, .46f, smooth(.05f, .55f, t)); g.lift = .36f; g.bend = .15f; g.clump = .55f; g.radius = .0026f;
  g.flow = norm(tailPoint(t + .05f) - tailPoint(t - .05f)) * 1.2f + V{0, .5f, 0};
  float mantle = smooth(.10f, .0f, std::fabs(p.x - tailPoint(t).x + .05f) - .05f + .05f * r.n()) * smooth(.75f, .45f, t) + smooth(.62f, .80f, t + .06f * r.n());
  V dark = mix(DARK, BROWN, .2f + .35f * r.u()), light = mix(SILVER, GREY, .15f + .35f * r.u());
  g.root = mix(dark, light * .8f, clampf(mantle)); g.tip = mix(dark * 1.4f, light, clampf(mantle)); return g;
}

// ───────────────────────── ray tracing ─────────────────────────
struct Hit { float t = 1e9f; bool head = false; int prim = -1; float u = 0, v = 0; int eye = -1; };
struct Node { V lo; int left; V hi; int count; };
struct Bvh {
  std::vector<Prim> prims; std::vector<Node> nodes;
  static void bounds(const Prim &p, V &lo, V &hi) {
    auto mn = [](V a, V b) { return V{std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}; };
    auto mx = [](V a, V b) { return V{std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}; };
    lo = mn(p.a, p.b); hi = mx(p.a, p.b);
    if (p.mat == HAIR) { float r = std::max(p.na.x, p.na.y); lo = lo - V{r, r, r}; hi = hi + V{r, r, r}; }
    else { lo = mn(lo, p.c); hi = mx(hi, p.c); }
  }
  void build() {
    struct Ref { V lo, hi, c; int id; }; std::vector<Ref> R(prims.size());
    for (size_t i = 0; i < prims.size(); i++) { bounds(prims[i], R[i].lo, R[i].hi); R[i].c = (R[i].lo + R[i].hi) * .5f; R[i].id = int(i); }
    nodes.clear(); nodes.reserve(prims.size()); nodes.push_back({});
    auto g = [](V &lo, V &hi, V a, V b) {
      lo = {std::min(lo.x, a.x), std::min(lo.y, a.y), std::min(lo.z, a.z)}; hi = {std::max(hi.x, b.x), std::max(hi.y, b.y), std::max(hi.z, b.z)}; };
    auto area = [](V lo, V hi) { V d = hi - lo; return d.x < 0 ? 0.f : d.x * d.y + d.y * d.z + d.z * d.x; };
    std::function<void(int, int, int)> split = [&](int ni, int b, int e) {
      V lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}, cl = lo, ch = hi;
      for (int i = b; i < e; i++) { g(lo, hi, R[i].lo, R[i].hi); g(cl, ch, R[i].c, R[i].c); }
      nodes[ni].lo = lo; nodes[ni].hi = hi;
      V ex = ch - cl; int ax = ex.x > ex.y ? (ex.x > ex.z ? 0 : 2) : (ex.y > ex.z ? 1 : 2);
      auto get = [&](V v) { return ax == 0 ? v.x : ax == 1 ? v.y : v.z; };
      float c0 = get(cl), cw = get(ex);
      if (e - b <= 3 || cw < 1e-9f) { nodes[ni].left = b; nodes[ni].count = e - b; return; }
      const int K = 16; V bl[K], bh[K]; int bc[K] = {};
      for (int i = 0; i < K; i++) { bl[i] = {1e9f, 1e9f, 1e9f}; bh[i] = {-1e9f, -1e9f, -1e9f}; }
      auto bin = [&](const Ref &r) { return std::min(K - 1, int((get(r.c) - c0) / cw * K)); };
      for (int i = b; i < e; i++) { int k = bin(R[i]); bc[k]++; g(bl[k], bh[k], R[i].lo, R[i].hi); }
      float ra[K]; int rc[K]; V l = {1e9f, 1e9f, 1e9f}, h = {-1e9f, -1e9f, -1e9f}; int c = 0;
      for (int i = K - 1; i > 0; i--) { g(l, h, bl[i], bh[i]); c += bc[i]; ra[i] = area(l, h); rc[i] = c; }
      l = {1e9f, 1e9f, 1e9f}; h = {-1e9f, -1e9f, -1e9f}; c = 0; float best = 1e30f; int bi = K / 2;
      for (int i = 0; i < K - 1; i++) { g(l, h, bl[i], bh[i]); c += bc[i]; if (!c || !rc[i + 1]) continue; float cost = area(l, h) * c + ra[i + 1] * rc[i + 1]; if (cost < best) { best = cost; bi = i; } }
      int m = int(std::partition(R.begin() + b, R.begin() + e, [&](const Ref &r) { return bin(r) <= bi; }) - R.begin());
      if (m == b || m == e) m = (b + e) / 2;
      int L = int(nodes.size()); nodes.push_back({}); nodes.push_back({});
      nodes[ni].left = L; nodes[ni].count = 0; split(L, b, m); split(L + 1, m, e);
    };
    split(0, 0, int(prims.size()));
    std::vector<Prim> sorted(prims.size()); for (size_t i = 0; i < R.size(); i++) sorted[i] = prims[R[i].id]; prims.swap(sorted);
  }
  static bool test(const Prim &p, V o, V d, float tmin, Hit &h, int id) {
    if (p.mat == HAIR) {
      V u = p.b - p.a, w = o - p.a; float B = dot(d, u), C = dot(u, u), D = dot(d, w), E = dot(u, w), den = C - B * B;
      float s = den > 1e-12f ? clampf((E - B * D) / den) : 0, t = s * B - D;
      if (t < tmin || t >= h.t) return false;
      V q = o + d * t - (p.a + u * s); float r = mixf(p.na.x, p.na.y, s);
      if (dot(q, q) > r * r) return false;
      h.t = t; h.prim = id; h.u = s; h.v = 0; return true;
    }
    V e1 = p.b - p.a, e2 = p.c - p.a, q = cross(d, e2); float det = dot(e1, q); if (std::fabs(det) < 1e-14f) return false;
    float inv = 1 / det; V s = o - p.a; float u = dot(s, q) * inv; if (u < 0 || u > 1) return false;
    V r = cross(s, e1); float v = dot(d, r) * inv; if (v < 0 || u + v > 1) return false;
    float t = dot(e2, r) * inv; if (t < tmin || t >= h.t) return false;
    h.t = t; h.prim = id; h.u = u; h.v = v; return true;
  }
  bool trace(V o, V d, float tmin, Hit &h, bool any) const {
    if (nodes.empty()) return false;
    V inv{1 / d.x, 1 / d.y, 1 / d.z}; int st[96], sp = 0, n = 0; bool found = false;
    auto box = [&](const Node &b) {
      float x1 = (b.lo.x - o.x) * inv.x, x2 = (b.hi.x - o.x) * inv.x, y1 = (b.lo.y - o.y) * inv.y, y2 = (b.hi.y - o.y) * inv.y, z1 = (b.lo.z - o.z) * inv.z, z2 = (b.hi.z - o.z) * inv.z;
      float a = std::max(std::max(std::min(x1, x2), std::min(y1, y2)), std::max(std::min(z1, z2), tmin));
      float c = std::min(std::min(std::max(x1, x2), std::max(y1, y2)), std::min(std::max(z1, z2), h.t));
      return a <= c ? a : 1e30f;
    };
    if (box(nodes[0]) > 1e29f) return false;
    for (;;) {
      const Node &N = nodes[n];
      if (N.count) {
        for (int i = 0; i < N.count; i++) if (test(prims[N.left + i], o, d, tmin, h, N.left + i)) { found = true; if (any) return true; }
        if (!sp) break; n = st[--sp];
      } else {
        float a = box(nodes[N.left]), b = box(nodes[N.left + 1]); int l = N.left, r = l + 1;
        if (b < a) { std::swap(a, b); std::swap(l, r); }
        if (a > 1e29f) { if (!sp) break; n = st[--sp]; } else { n = l; if (b < 1e29f) st[sp++] = r; }
      }
    }
    return found;
  }
};

// ───────────────────────── light ─────────────────────────
struct Softbox { V dir, rad; float w, h; V t, b; };
struct Scene {
  Bvh bvh; const Bvh *head = nullptr; std::vector<Softbox> lights; std::vector<float> pick;
  bool eyes = false, plain = false; float yaw = 0, pitch = 0;
  static constexpr float PIVOT_Y = -.25f, PIVOT_Z = -.25f;
  V toWorld(V p) const { V q = p - V{0, PIVOT_Y, PIVOT_Z}; return rotY(rotX(q, pitch), yaw) + V{0, PIVOT_Y, PIVOT_Z}; }
  V turn(V d) const { return rotY(rotX(d, pitch), yaw); }
  V unturn(V d) const { return rotX(rotY(d, -yaw), -pitch); }
  float pawY = 0; float clawY(V p) const { return p.y - pawY; }
  void light(V d, V rad, float w, float h) { Softbox s; s.dir = norm(d); s.rad = rad; s.w = w; s.h = h; basis(s.dir, s.t, s.b); lights.push_back(s); }
  void finish() { float s = 0; for (auto &l : lights) { s += maxc(l.rad) * l.w * l.h; pick.push_back(s); } for (auto &p : pick) p /= s; }
  static V ambient(V d) { float t = d.y * .5f + .5f; return mix({.10f, .10f, .115f}, {.36f, .39f, .46f}, t * t) ; }
  V env(V d, float soften = .02f) const {
    V c = ambient(d);
    for (auto &l : lights) { float k = dot(d, l.dir); if (k <= 0) continue; float a = std::fabs(dot(d, l.t) / k) - l.w, b = std::fabs(dot(d, l.b) / k) - l.h;
      c += l.rad * ((1 - smooth(-soften, soften, a)) * (1 - smooth(-soften, soften, b))); }
    return c;
  }
  bool trace(V o, V d, float tmin, Hit &h, bool any = false) const {
    bool f = bvh.trace(o, d, tmin, h, any); if (f && any) return true;
    if (head) { V lo = unturn(o - V{0, PIVOT_Y, PIVOT_Z}) + V{0, PIVOT_Y, PIVOT_Z}; if (head->trace(lo, unturn(d), tmin, h, any)) { if (any) return true; h.head = f = true; } }
    if (eyes) for (int i = 0; i < 2; i++) {
      V c = toWorld(eyeC(i ? 1.f : -1.f)), w = o - c; float b = dot(w, d), q = b * b - dot(w, w) + EYE_R * EYE_R; if (q < 0) continue;
      float t = -b - std::sqrt(q); if (t > tmin && t < h.t) { h.t = t; h.eye = i; h.prim = -1; f = true; if (any) return true; }
    }
    return f;
  }
  Prim prim(const Hit &h) const {
    if (!h.head) return bvh.prims[h.prim];
    Prim p = head->prims[h.prim]; p.nb = turn(p.nb); if (p.mat != HAIR) { p.na = turn(p.na); p.nc = turn(p.nc); } return p;
  }
  bool sample(Rng &r, V &d, V &L) const {
    float x = r.u(); size_t i = 0; while (i + 1 < pick.size() && x > pick[i]) i++;
    const Softbox &l = lights[i]; float p = pick[i] - (i ? pick[i - 1] : 0);
    V v = l.dir + l.t * ((r.u() * 2 - 1) * l.w) + l.b * ((r.u() * 2 - 1) * l.h); float d2 = dot(v, v); d = v * (1 / std::sqrt(d2));
    float solid = 4 * l.w * l.h / (d2 * std::sqrt(d2)); L = l.rad * (solid / p); return true;
  }
};

// Light scattered by one hair: surface shine, light passing through, a coloured second shine, and a soft body.
V hairBsdf(V T, V wi, V wo, V c) {
  float si = clampf(dot(wi, T), -1, 1), so = clampf(dot(wo, T), -1, 1), ti = std::asin(si), to = std::asin(so);
  V a = wi - T * si, b = wo - T * so; float la = len(a), lb = len(b); float cp = la * lb > 1e-6f ? clampf(dot(a, b) / (la * lb), -1, 1) : 1, phi = std::acos(cp);
  auto G = [](float x, float s) { return std::exp(-x * x / (2 * s * s)) / (s * 2.5066f); };
  float cd = std::cos((ti - to) * .5f), F = .046f + .954f * std::pow(1 - clampf(cd * std::cos(phi * .5f)), 5.f);
  float R = G(ti + to + .10f, .13f) * .25f * std::cos(phi * .5f) * F;
  float TT = G(ti + to - .05f, .20f) * G(PI - phi, .55f) * .36f;
  float TRT = G(ti + to - .16f, .26f) * .055f * (.5f + .5f * cp);
  V c2{std::sqrt(c.x), std::sqrt(c.y), std::sqrt(c.z)};
  V s = V{R, R, R} * (1 / std::max(cd * cd, .2f)) + c * TT + c * c2 * TRT + c * ((.40f + .12f * cp) / (PI * PI));
  return s * std::sqrt(std::max(0.f, 1 - si * si));
}
V cosine(V n, Rng &r) { V t, b; basis(n, t, b); float u = r.u(), a = 2 * PI * r.u(), q = std::sqrt(u); return norm(t * (q * std::cos(a)) + b * (q * std::sin(a)) + n * std::sqrt(1 - u)); }
float ggx(V n, V l, V v, float a) {
  V h = norm(l + v); float nh = clampf(dot(n, h)), nl = clampf(dot(n, l)), nv = std::max(dot(n, v), .02f), a2 = a * a, d = nh * nh * (a2 - 1) + 1;
  float k = a * .5f, g = 1 / ((nl * (1 - k) + k) * (nv * (1 - k) + k)); return a2 / (PI * d * d) * g * .25f;
}

V radiance(const Scene &S, V o, V d, Rng &r, float &alpha) {
  V sum, thr{1, 1, 1}; bool spec = false; alpha = 1;
  for (int depth = 0; depth < 7; depth++) {
    Hit h; if (!S.trace(o, d, 1e-4f, h)) { if (!depth) alpha = 0; else sum += thr * (spec ? S.env(d) : S.ambient(d)); break; }
    V p = o + d * h.t, v = -d;
    const Prim q = h.prim >= 0 ? S.prim(h) : Prim{};
    if (h.prim >= 0 && q.mat == HAIR) {
      V T = q.nb, c = mix(q.col, q.nc, h.u), l, L; S.sample(r, l, L);
      V start = p + v * .0009f; Hit sh;
      V f = hairBsdf(T, l, v, c); if (maxc(f * L) > 1e-5f && !S.trace(start, l, .004f, sh, true)) sum += thr * f * L;
      float z = 2 * r.u() - 1, a = 2 * PI * r.u(), s = std::sqrt(1 - z * z); V nd{s * std::cos(a), s * std::sin(a), z};
      thr = thr * hairBsdf(T, nd, v, c) * (4 * PI); o = p + nd * .003f; d = nd; spec = false;
    } else {
      V n, base; float rough, f0 = .04f;
      if (h.eye >= 0) {
        float side = h.eye ? 1.f : -1.f; n = norm(p - S.toWorld(eyeC(side)));
        V m = S.unturn(n); m = rotY(m, -side * .10f);                       // where the eye looks
        float rr = std::sqrt(m.x * m.x + m.y * m.y), ang = std::atan2(m.y, m.x); if (m.z < 0) rr = 2;
        float fib = .5f + .5f * noise({ang * 9.f, rr * 5.f, side * 9.f}), fib2 = .5f + .5f * noise({ang * 26.f, rr * 9.f, side * 3.f});
        V iris = mix({.030f, .011f, .005f}, {.235f, .088f, .026f}, smooth(.32f, .72f, rr) * (.45f + .55f * fib * fib2 + .25f * fib2));
        iris = iris * (1 - .9f * smooth(.68f, .84f, rr));
        base = mix({.004f, .003f, .003f}, iris, smooth(.37f, .41f, rr));
        base = mix(base, {.20f, .16f, .145f}, smooth(.84f, .93f, rr));
        base = base * (1.f + .9f * smooth(.1f, -.5f, m.y) * smooth(.3f, .5f, rr));  // light gathering in the lower iris
        rough = .02f; if (S.plain) base = {.5f, .5f, .5f};  // the web page paints the iris itself
      } else {
        n = norm(q.na * (1 - h.u - h.v) + q.nb * h.u + q.nc * h.v); if (dot(n, v) < 0) n = n + v * (-1.02f * dot(n, v)); n = norm(n);
        V lp = p; if (q.mat == NOSE || q.mat == SKIN || q.mat == TOOTH) lp = S.unturn(p - V{0, S.PIVOT_Y, S.PIVOT_Z}) + V{0, S.PIVOT_Y, S.PIVOT_Z};
        base = q.col; rough = .5f;
        if (q.mat == NOSE) {  // pebbled, wet
          auto bump = [&](V x) { return .0022f * noise(x * 48.f); }; float e = .003f, b0 = bump(lp);
          V g{bump(lp + V{e, 0, 0}) - b0, bump(lp + V{0, e, 0}) - b0, bump(lp + V{0, 0, e}) - b0}; g = S.turn(g * (1 / e)); n = norm(n - (g - n * dot(g, n)) * .8f); rough = .34f; f0 = .05f;
        } else if (q.mat == CLAW) { // dark horn at the root, paler towards the worn tip, fine lines along it
          float tip = smooth(-.08f, -.26f, S.clawY(p)); base = mix({.115f, .080f, .058f}, {.47f, .375f, .265f}, tip) * (.9f + .14f * noise({p.x * 85, p.y * 6, p.z * 20})); rough = .26f; f0 = .05f; }
        else if (q.mat == TOOTH) rough = .15f;
      }
      float nv = clampf(dot(n, v)), F = f0 + (1 - f0) * std::pow(1 - nv, 5.f); V start = p + n * .0012f;
      if (h.eye >= 0 && !S.plain) {  // clear cornea: a sharp mirror over the iris
        V rd = d - n * (2 * dot(d, n)); Hit rh; if (!S.trace(start, rd, 1e-3f, rh, true)) sum += thr * S.env(rd) * std::min(1.f, F * 1.1f);
      }
      V l, L; S.sample(r, l, L); float nl = dot(n, l); Hit sh;
      if (nl > 0 && !S.trace(start, l, 1e-3f, sh, true)) {
        float sp = h.eye >= 0 ? 0 : ggx(n, l, v, rough * rough + .01f) * (f0 + (1 - f0) * std::pow(1 - clampf(dot(norm(l + v), v)), 5.f));
        sum += thr * L * (base * ((1 - F) / PI) + V{sp, sp, sp}) * nl;
      }
      if (h.eye < 0 && r.u() < .35f) {  // glossy bounce for the reflections of fur and room
        V hh = norm(n + V{r.n(), r.n(), r.n()} * (rough * rough * .8f)), rd = d - hh * (2 * dot(d, hh)); if (dot(rd, n) <= 0) break;
        thr = thr * (F / .35f); d = rd; o = start; spec = false;
      } else { thr = thr * base * ((1 - F) / (h.eye < 0 ? .65f : 1.f)); d = cosine(n, r); o = start; spec = false; }
    }
    if (depth > 1) { float q = clampf(maxc(thr), .05f, .96f); if (r.u() > q) break; thr = thr * (1 / q); }
  }
  float m = maxc(sum); if (!(m < 1e6f)) return {}; if (m > 2.6f) sum = sum * (2.6f / m); return sum;
}

// ───────────────────────── picture ─────────────────────────
float film(float x) { x *= .92f; float y = (x * (2.51f * x + .03f)) / (x * (2.43f * x + .59f) + .14f); y = clampf(y); return y <= .0031308f ? 12.92f * y : 1.055f * std::pow(y, 1 / 2.4f) - .055f; }
void png(const std::string &file, int w, int h, const std::vector<uint8_t> &px) {
  std::vector<uint8_t> raw; raw.reserve(size_t(h) * (w * 4 + 1)); for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), px.begin() + size_t(y) * w * 4, px.begin() + size_t(y + 1) * w * 4); }
  uLongf n = compressBound(raw.size()); std::vector<uint8_t> z(n); compress2(z.data(), &n, raw.data(), raw.size(), 7);
  FILE *f = fopen(file.c_str(), "wb"); if (!f) { perror(file.c_str()); exit(1); } fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
  auto be = [](uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; };
  auto chunk = [&](const char *t, const uint8_t *d, uint32_t l) { uint8_t b[4]; be(b, l); fwrite(b, 1, 4, f); fwrite(t, 1, 4, f); if (l) fwrite(d, 1, l, f); uint32_t c = crc32(0, (const Bytef *)t, 4); if (l) c = crc32(c, d, l); be(b, c); fwrite(b, 1, 4, f); };
  uint8_t ih[13] = {}; be(ih, w); be(ih + 4, h); ih[8] = 8; ih[9] = 6; chunk("IHDR", ih, 13); chunk("IDAT", z.data(), uint32_t(n)); chunk("IEND", nullptr, 0); fclose(f);
}

struct Model { Mesh head, nose, body, tooth, paw, claw, tail; std::vector<Strand> headFur, bodyFur, pawFur, tailFur; };
void addMesh(Bvh &b, const Mesh &m, V col, const std::function<V(V)> &pt, const std::function<V(V)> &dr) {
  for (size_t i = 0; i + 2 < m.p.size(); i += 3) b.prims.push_back({pt(m.p[i]), pt(m.p[i + 1]), pt(m.p[i + 2]), dr(m.n[i]), dr(m.n[i + 1]), dr(m.n[i + 2]), col, m.mat});
}
void addFur(Bvh &b, const std::vector<Strand> &fur, const std::function<V(V)> &pt, float wide) {
  float owed = 0;
  for (auto &s : fur) { if (s.pts.size() < 9 && (owed += 1 / wide) < 1) continue; owed -= s.pts.size() < 9;  int n = int(s.pts.size()) - 1; V a = pt(s.pts[0]);
    for (int i = 0; i < n; i++) { V c = pt(s.pts[i + 1]); float u = float(i) / n, w = float(i + 1) / n; auto rad = [&](float t) { return s.r * wide * (1 - .82f * t * t); };
      Prim p; p.a = a; p.b = c; p.na = {rad(u), rad(w), 0}; p.nb = norm(c - a); p.col = mix(s.root, s.tip, u); p.nc = mix(s.root, s.tip, w); p.mat = HAIR; b.prims.push_back(p); a = c; } }
}

int main(int argc, char **argv) {
  if (argc < 2) { puts("badger out.png [--size N] [--spp N] [--layer full|head|tail|paw] [--yaw deg] [--pitch deg] [--blink 0..1] [--hairs x]\n"
                       "badger folder --sheet COLSxROWS ... renders every head turn, eyes open and shut (--only open|shut for one half)"); return 1; }
  std::string out = argv[1], layer = "full", sheet; int size = 800, spp = 64, only = -1; bool plain = false; float yaw = 0, pitch = 0, hairs = 1, bandLo = 0, bandHi = 1, maxYaw = 26, maxPitch = 12;
  for (int i = 2; i + 1 < argc; i += 2) { std::string k = argv[i]; const char *v = argv[i + 1];
    if (k == "--size") size = atoi(v); else if (k == "--spp") spp = atoi(v); else if (k == "--layer") layer = v; else if (k == "--yaw") yaw = atof(v); else if (k == "--pitch") pitch = atof(v);
    else if (k == "--blink") gBlink = atof(v); else if (k == "--hairs") hairs = atof(v); else if (k == "--sheet") sheet = v; else if (k == "--only") only = !strcmp(v, "shut"); }
  auto now = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
  bool wantHead = layer == "full" || layer == "head" || layer == "face", wantBody = wantHead && layer != "face";
  bool wantPaw = layer == "full" || layer == "paw", wantTail = layer == "full" || layer == "tail";
  auto build = [&](Model &M) {
    if (wantHead) {
      M.head = meshOf(headSDF, {-1.25f, -1.f, -1.2f}, {1.25f, 1.1f, 1.5f}, .0125f, SKIN); M.nose = meshOf(noseSDF, {-.3f, -.3f, 1.05f}, {.3f, .1f, 1.5f}, .005f, NOSE); M.tooth = meshOf(toothSDF, {-.3f, -.56f, 1.05f}, {.3f, -.3f, 1.3f}, .005f, TOOTH);
      M.headFur.clear(); grow(M.headFur, headSDF, M.head, int(520000 * hairs), headGroom, 1);
      Rng r(77); for (int i = 0; i < 46; i++) {  // whiskers
        float s = i & 1 ? 1.f : -1.f; V p{s * (.20f + .12f * r.u()), -.21f - .13f * r.u(), 1.10f + .10f * r.u()}; V d = norm({s * (1.f + .3f * r.n()), .10f * r.n() - .05f, .30f + .3f * r.n()});
        Strand w; w.r = .0030f; w.root = {.05f, .045f, .04f}; w.tip = {.5f, .48f, .45f}; float L = .30f + .38f * r.u(); for (int k = 0; k <= 8; k++) { float u = k / 8.f; w.pts.push_back(p + d * (L * u) + V{0, -.14f, -.20f} * (u * u * L)); } M.headFur.push_back(w); }
    }
    if (wantBody && M.body.p.empty()) { M.body = meshOf(bodySDF, {-1.4f, -2.5f, -1.9f}, {1.4f, .4f, .7f}, .03f, SKIN); grow(M.bodyFur, bodySDF, M.body, int(330000 * hairs), bodyGroom, 2); }
    if (wantPaw && M.paw.p.empty()) { M.paw = meshOf(pawSDF, {-.45f, -.35f, -.8f}, {.45f, .35f, .45f}, .012f, SKIN); M.claw = meshOf(clawSDF, {-.35f, -.55f, .1f}, {.35f, .05f, .5f}, .006f, CLAW); grow(M.pawFur, pawSDF, M.paw, int(110000 * hairs), pawGroom, 3); }
    if (wantTail && M.tail.p.empty()) { M.tail = meshOf(tailSDF, {-.3f, -.3f, -.3f}, {.9f, 1.8f, .3f}, .015f, SKIN); grow(M.tailFur, tailSDF, M.tail, int(150000 * hairs), tailGroom, 4); }
  };
  // Framing: the middle of the view and how much of it is seen, in head units.
  V aim{.18f, -.20f, 0}; float view = 3.2f, aspect = 1;
  if (layer == "head") { aim = {0, .00f, 0}; view = 2.62f; aspect = .84f; }
  if (layer == "face") { aim = {0, .00f, 0}; view = 2.5f; aspect = .84f; }
  if (layer == "tail") { aim = {.28f, .92f, 0}; view = 2.55f; }
  if (layer == "paw") { aim = {0, -.12f, 0}; view = 1.0f; aspect = .92f; }

  Bvh headBvh;
  auto prepareHead = [&](const Model &M) {
    if (!wantHead) return; float wide = clampf(.42f * view / size / .0026f, 1, 2); auto id = [](V p) { return p; }; headBvh = Bvh();
    addMesh(headBvh, M.head, {.030f, .024f, .023f}, id, id); addMesh(headBvh, M.nose, {.016f, .013f, .014f}, id, id); addMesh(headBvh, M.tooth, {.80f, .74f, .62f}, id, id); addFur(headBvh, M.headFur, id, wide); headBvh.build();
  };
  auto render = [&](const Model &M, float yawDeg, float pitchDeg, const std::string &file) {
    double t0 = now(); float wide = clampf(.42f * view / size / .0026f, 1, 2); Scene S; S.yaw = yawDeg * PI / 180; S.pitch = pitchDeg * PI / 180; S.eyes = wantHead; S.plain = plain; S.pawY = layer == "paw" ? 0 : -1.04f;
    S.head = wantHead ? &headBvh : nullptr; auto id = [](V p) { return p; };
    if (wantBody) { addMesh(S.bvh, M.body, {.03f, .025f, .025f}, id, id); addFur(S.bvh, M.bodyFur, id, wide); }
    if (wantPaw) for (float s : {-1.f, 1.f}) { bool alone = layer == "paw"; if (alone && s > 0) break;
      auto pp = [=](V p) { return alone ? p : rotY(p, s * -.10f) + V{s * .70f, -1.04f, .95f}; }; auto pd = [=](V p) { return alone ? p : rotY(p, s * -.10f); };
      addMesh(S.bvh, M.paw, {.035f, .028f, .027f}, pp, pd); addMesh(S.bvh, M.claw, {.62f, .52f, .37f}, pp, pd); addFur(S.bvh, M.pawFur, pp, wide); }
    if (wantTail) { bool alone = layer == "tail"; auto tp = [=](V p) { return alone ? p : rotZ(p, -.20f) + V{.72f, -1.15f, -1.3f}; }; auto td = [=](V p) { return alone ? p : rotZ(p, -.20f); };
      addMesh(S.bvh, M.tail, {.03f, .025f, .025f}, tp, td); addFur(S.bvh, M.tailFur, tp, wide); }
    if (!S.bvh.prims.empty()) S.bvh.build();
    S.light({-.75f, .75f, 1.0f}, V{1.f, .955f, .90f} * 8.5f, .42f, .42f);    // key, warm, upper left
    S.light({1.0f, .10f, .85f}, V{.80f, .90f, 1.f} * 2.6f, .5f, .6f);         // fill, cool
    S.light({1.0f, .55f, -.85f}, V{.86f, .93f, 1.f} * 21.f, .26f, .60f);      // rims, so dark fur reads on black
    S.light({-1.0f, .45f, -.95f}, V{.92f, .95f, 1.f} * 17.f, .26f, .60f);
    S.light({0, 1.f, -.35f}, V{1, 1, 1} * 5.f, .5f, .4f); S.finish();
    double t1 = now(); int w = size, h = int(size * aspect + .5f); std::vector<uint8_t> px(size_t(w) * h * 4);
    const float dist = 8.5f; int side = std::max(1, int(std::sqrt(float(spp))));
    parallel(h, [&](int y) { if (y < int(bandLo * h) || y >= int(bandHi * h)) return; for (int x = 0; x < w; x++) { Rng r(uint64_t(y) * 100003 + x + 1); V c; float a = 0;
      for (int s = 0; s < side * side; s++) { float jx = ((s % side) + r.u()) / side, jy = ((s / side) + r.u()) / side;
        jx = x + .5f + (jx - .5f) * 1.25f; jy = y + .5f + (jy - .5f) * 1.25f;
        V t{aim.x + (jx / w - .5f) * view, aim.y - (jy / h - .5f) * view * aspect, .4f}, o{aim.x, aim.y + .25f, dist}; float al; c += radiance(S, o, norm(t - o), r, al); a += al; }
      float n = float(side * side); if (a > 0) c = c * (1 / a); a /= n; uint8_t *q = &px[(size_t(y) * w + x) * 4];
      q[0] = uint8_t(film(c.x) * 255 + .5f); q[1] = uint8_t(film(c.y) * 255 + .5f); q[2] = uint8_t(film(c.z) * 255 + .5f); q[3] = uint8_t(a * 255 + .5f); } });
    png(file, w, h, px);
    if (plain && bandLo == 0) {  // red: depth, green: part of the turning head, blue: eyeball
      std::vector<uint8_t> mp(size_t(w) * h * 4); const int G = 6;
      parallel(h, [&](int y) { for (int x = 0; x < w; x++) { float z = 0, hd = 0, ey = 0; int n = 0;
        for (int s = 0; s < G * G; s++) { V t{aim.x + ((x + (s % G + .5f) / G) / w - .5f) * view, aim.y - ((y + (s / G + .5f) / G) / h - .5f) * view * aspect, .4f}, o{aim.x, aim.y + .25f, dist}, d = norm(t - o); Hit q;
          if (!S.trace(o, d, 1e-4f, q)) continue; n++; z += (o + d * q.t).z; hd += q.head || q.eye >= 0; ey += q.eye >= 0; }
        uint8_t *q = &mp[(size_t(y) * w + x) * 4]; if (n) { q[0] = uint8_t(clampf((z / n + 1.5f) / 3.2f) * 255 + .5f); q[1] = uint8_t(hd / n * 255 + .5f); q[2] = uint8_t(ey / (G * G) * 255 + .5f); q[3] = 255; } } });
      std::string mf = file; mf.replace(mf.rfind("open"), 4, "maps"); png(mf, w, h, mp);
    } printf("%s  %dx%d  %d spp  %zu pieces  build %.1fs  render %.1fs\n", file.c_str(), w, h, side * side, S.bvh.prims.size(), t1 - t0, now() - t1); fflush(stdout);
  };
  Model M;
  if (sheet.empty()) { build(M); prepareHead(M); render(M, yaw, pitch, out); return 0; }
  plain = true; int cols = 0, rows = 0; if (sscanf(sheet.c_str(), "%dx%d", &cols, &rows) != 2 || cols < 2 || rows < 2) { puts("--sheet needs COLSxROWS"); return 1; }
  for (int shut = 0; shut < 2; shut++) { if (only >= 0 && shut != only) continue; gBlink = float(shut); build(M); prepareHead(M); if (shut) { bandLo = .25f; bandHi = .65f; }
    for (int y = 0; y < rows; y++) for (int x = 0; x < cols; x++) { char f[64]; snprintf(f, sizeof f, "/%s-%02d-%02d.png", shut ? "shut" : "open", y, x);
      render(M, mixf(-maxYaw, maxYaw, x / float(cols - 1)), mixf(-maxPitch, maxPitch, y / float(rows - 1)), out + f); } }
}
