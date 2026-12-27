// Where a collar goes: the narrowest slice of a body's neck, measured from its mesh once per model. No client code in here.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "body.h"
#include "tailsim.h"

namespace neck {
using tail::V3; using tail::cross; using tail::dot; using tail::len; using tail::unit;
constexpr int kCols = 24;      // points around the neck; 0 in front, a quarter of the way is the left side
struct Bind { int bone[4] = {}; double w[4] = {}; };
struct Ring {
  bool ok = false; double r = 0;           // r: half the neck's width, which everything on a collar goes by
  V3 mid, up, ahead;                       // the slice, in the body's resting pose
  double out[kCols] = {};                  // how far the collar's inside is from mid in each direction
  Bind bind[kCols];                        // the bones that carry the skin there
  std::array<double, 3> chest[kCols] = {}; // how far out the body is, .5, 1 and 1.5 r below the collar: bells rest on it
  double cone[2] = {1, 1};                 // how much wider and longer than drawn the cone of shame is here, to go round the head
  V3 dir(double col) const { double a = col * 2 * 3.14159265358979 / kCols; return ahead * std::cos(a) + cross(up, ahead) * std::sin(a); }
};

// How far out the cone is at a height, both in half neck widths, as drawn (CONE in dev/tools/make_collar.py); its rim is at 2.48.
constexpr double kConeTop = 2.48;
inline double coneAt(double z) { constexpr double at[][2] = {{0, .02}, {.62, .42}, {1.55, 1.02}, {2.48, 1.62}}; for (int i = 1; i < 4; ++i) if (z <= at[i][0]) return at[i - 1][1] + (at[i][1] - at[i - 1][1]) * (z - at[i - 1][0]) / (at[i][0] - at[i - 1][0]); return 1.62; }
struct Tri { V3 p[3]; uint32_t i[3]; };
struct Hit { double t = 0, u = 0, v = 0; const Tri* tri = nullptr; };
// The first surface (or the last one) from a along d.
inline Hit cast(const std::vector<Tri>& tris, V3 a, V3 d, double most, bool last = false) {
  Hit best;
  for (const Tri& t : tris) {
    V3 e = t.p[1] - t.p[0], f = t.p[2] - t.p[0], h = cross(d, f); double det = dot(e, h); if (std::fabs(det) < 1e-12) continue;
    V3 s = a - t.p[0]; double u = dot(s, h) / det; if (u < -1e-6 || u > 1 + 1e-6) continue;
    V3 q = cross(s, e); double v = dot(d, q) / det, w = dot(f, q) / det; if (v < -1e-6 || u + v > 1 + 1e-6 || w < .004 || w > most) continue;
    if (!best.tri || (last ? w > best.t : w < best.t)) best = {w, u, v, &t};
  }
  return best;
}

// Is this piece of the body a mane? The newer worgen's are in the body piece, with a texture of their own (8: fur), and there is no skin under it.
// A tauren's is thin enough to go around.
inline bool mane(uintptr_t h, uintptr_t skin, uintptr_t base, uint32_t piece) {
  using body::at; if (at<uint16_t>(base + at<uint32_t>(skin + 0x1C) + piece * 0x20 + 10) < 900) return false;
  for (uint32_t i = 0, n = at<uint32_t>(skin + 0x20); i < n && i < 1024; ++i) {
    uintptr_t b = base + at<uint32_t>(skin + 0x24) + i * 24; if (at<uint16_t>(b + 4) != piece) continue;
    uint32_t c = at<uint16_t>(b + 16); if (c >= at<uint32_t>(h + 0x94)) return false;
    uint32_t t = at<uint16_t>(base + at<uint32_t>(h + 0x98) + c * 2); return t < at<uint32_t>(h + 0x5C) && (at<uint32_t>(base + at<uint32_t>(h + 0x60) + t * 16) == 8);
  }
  return false;
}
// shift: higher (or lower) than its usual place, in half neck widths.
inline Ring measure(uintptr_t h, uintptr_t skin, uintptr_t base, double shift = 0) {
  using body::at; using body::P3; Ring o; body::Head hd = body::readHead(h, skin, base); if (hd.bone < 0) return o;
  auto v3 = [](P3 p) { return V3{p.x, p.y, p.z}; };
  uint32_t nv = at<uint32_t>(h + 0x44), nb = at<uint32_t>(h + 0x34); uintptr_t bones = base + at<uint32_t>(h + 0x38), verts = base + at<uint32_t>(h + 0x48), sub = base + at<uint32_t>(skin + 0x1C), list = base + at<uint32_t>(skin + 4), tri = base + at<uint32_t>(skin + 0xC);
  double r = hd.r; V3 p = v3(at<P3>(bones + hd.bone * 0x6C + 0x60)), q = p; int b = hd.bone;
  while (len(p - q) < .4 * r) { b = at<int16_t>(bones + b * 0x6C + 8); if (b < 0 || b >= (int)nb) return o; q = v3(at<P3>(bones + b * 0x6C + 0x60)); }
  const double my = std::abs(p.y) > .02 ? p.y : 0; p.y = q.y = my; V3 axis = unit(p - q, {0, 0, 1});
  std::vector<Tri> tris, skinned; bool maned = false;      // skinned: without the mane
  for (uint32_t s = 0, ns = at<uint32_t>(skin + 0x18); s < ns && s < 512; ++s) {
    uintptr_t g = sub + s * 0x20; int id = at<uint16_t>(g); if (id != 0 && !(hd.faces && id == 102)) continue;
    const bool hair = mane(h, skin, base, s); maned = maned || hair;
    for (uint32_t k = at<uint16_t>(g + 8), e = k + at<uint16_t>(g + 10); k + 2 < e; k += 3) {
      Tri t; bool ok = true; for (int j = 0; j < 3; ++j) { uint32_t i = at<uint16_t>(list + at<uint16_t>(tri + (k + j) * 2) * 2); if (i >= nv) { ok = false; break; } t.i[j] = i; t.p[j] = v3(at<P3>(verts + i * 0x30)); }
      if (ok && len((t.p[0] + t.p[1] + t.p[2]) * (1 / 3.) - p) < 6 * r) { tris.push_back(t); if (!hair) skinned.push_back(t); }
    }
  }
  auto frame = [](Ring& g, V3 mid, V3 up) { g.mid = mid; g.up = up; g.ahead = unit(V3{1, 0, 0} - up * up.x, {1, 0, 0}); };
  // The length of the outline there; 0 if it isn't closed. Gaps of up to a third (under a tauren's mane) are bridged.
  auto around = [&](Ring& g, double* d, double most) {
    double sum = 0; int none = 0; for (int c = 0; c < kCols; ++c) { Hit x = cast(tris, g.mid, g.dir(c), most); d[c] = x.tri ? x.t : 0; none += !x.tri; }
    if (none > kCols / 3) return 0.;
    double f[kCols]; for (int c = 0; c < kCols; ++c) { int a = 0, b = 0; while (!d[(c + kCols - a) % kCols]) ++a; while (!d[(c + b) % kCols]) ++b; double x = d[(c + kCols - a) % kCols], y = d[(c + b) % kCols]; f[c] = a + b ? x + (y - x) * a / (a + b) : x; }
    for (int c = 0; c < kCols; ++c) d[c] = f[c]; for (int c = 0; c < kCols; ++c) sum += len(g.dir(c) * f[c] - g.dir(c + 1) * f[(c + 1) % kCols]);
    return sum * (1 + .03 * none);
  };
  // With a mane the outline is that of the hair. The neck is round and sits in front: as far back from the throat as it is wide to the sides. From there on
  // the collar closes inside the hair.
  auto throat = [&](Ring& g, double* d) {
    Hit f = cast(tris, g.mid, g.ahead, 4.5 * r); if (!f.tri) return 0.;
    V3 front = g.mid + g.ahead * f.t, side = cross(g.up, g.ahead);
    for (double s = 3 * r; s > .8 * r; s -= .05 * r) {
      Hit a = cast(tris, front - g.ahead * s, side, 4.5 * r), b = cast(tris, front - g.ahead * s, side * -1., 4.5 * r); if (!a.tri || !b.tri || std::min(a.t, b.t) < s) continue;
      g.mid = front - g.ahead * s; g.mid.y = my; if (g.mid.x > p.x - .4 * r) return 0.;      // around the jaw
      double sum = 0;
      for (int c = 0; c < kCols; ++c) { d[c] = s; if (std::abs((c + kCols / 2) % kCols - kCols / 2) <= kCols / 4) { Hit x = cast(tris, g.mid, g.dir(c), 4.5 * r); if (!x.tri) return 0.; d[c] = std::min(x.t, 1.25 * s); } sum += d[c]; }
      return sum;
    }
    return 0.;
  };
  // All rays of a ring lie in its slice: only what crosses that is worth trying.
  const std::vector<Tri> all = tris;
  auto slice = [&](const Ring& g) { tris.clear(); for (const Tri& t : all) { double a = dot(t.p[0] - g.mid, g.up), b = dot(t.p[1] - g.mid, g.up), c = dot(t.p[2] - g.mid, g.up); if (std::min({a, b, c}) < 1e-4 && std::max({a, b, c}) > -1e-4) tris.push_back(t); } };
  // How many of the band's sides, from beside the throat to behind the shoulders, touch the body or nearly do.
  auto touches = [&](const Ring& g, const double* d, double s) {
    int n = 0; for (int c = 3; c <= 10; ++c) for (int k : {c, kCols - c}) { Hit x = cast(skinned, g.mid + g.dir(k) * (d[k] + .1 * s) + g.up * (.3 * s), g.up * -1., .75 * s); n += x.tri != nullptr; }
    return n;
  };
  double best = 1e9, d[kCols], hard[kCols]; Ring pick; r = std::clamp(r, .07, .1);
  const double lean = std::atan2(axis.x, axis.z);
  for (int down = 0; down <= 16; ++down) for (int turn = -5; turn <= 5; ++turn) {
    if (lean + turn * .1745 > 1.2 || lean + turn * .1745 < -.1) continue;      // never upright like a dinner plate, never leaning back
    Ring g; frame(g, p - axis * (down * .12 * r), tail::rotate(axis, {0, 1, 0}, turn * 10 * .0174533)); slice(g);
    double sum = maned ? throat(g, d) : around(g, d, 4.5 * r); if (sum <= 0) continue;
    if (!maned) {
    V3 c{}; for (int k = 0; k < kCols; ++k) c = c + g.dir(k) * (d[k] / kCols); g.mid = g.mid + c; g.mid.y = my;
    sum = around(g, d, 4.5 * r); if (sum <= 0) continue;
    }
    sum *= (1 + .012 * std::abs(turn)) * (1 - .022 * down); if (maned && sum < best) sum *= 1 + .05 * touches(g, d, d[kCols / 2]);
    if (sum < best) best = sum, pick = g;      // rather low on the neck than under the jaw
  }
  if (best > 1e8) return o;
  o = pick; slice(o); if (maned) throat(o, hard); else around(o, hard, 4.5 * r);
  double R = 0; for (double x : hard) R += x / kCols;
  for (int n = 0; n < 8 && shift != 0; ++n) {      // step by step, as far as there is a neck
    Ring g = o; g.mid = g.mid + g.up * (shift * R / 8); slice(g); if ((maned ? throat(g, d) : around(g, d, 4.5 * r)) <= 0) break;
    if (!maned) { V3 c{}; for (int k = 0; k < kCols; ++k) c = c + g.dir(k) * (d[k] / kCols); g.mid = g.mid + c * .5; g.mid.y = my; if (around(g, d, 4.5 * r) <= 0) break; }
    double w = 0; for (double x : d) w += x / kCols; if (w > 1.7 * R) break;
    o = g; std::copy(d, d + kCols, hard);
  }
  r = o.r = R;
  // A band is stiff and has some height: it goes round the widest of three slices, without dents.
  double most[kCols] = {};
  for (int s = -1; s <= 1; ++s) { Ring g = o; g.mid = g.mid + g.up * (s * .16 * r); slice(g); if (around(g, d, 4.5 * r) > 0) for (int c = 0; c < kCols; ++c) most[c] = std::max(most[c], std::min(d[c], hard[c] * (maned ? std::abs((c + kCols / 2) % kCols - kCols / 2) < kCols / 4 ? 1.12 : 1 : 1.3))); }
  tris = all; for (int c = 0; c < kCols; ++c) most[c] = std::max(most[c], hard[c]);
  for (int c = 0; c < kCols; ++c) {        // bridge dents: the straight line between any two points on either side
    double w = most[c]; const double step = 2 * 3.14159265358979 / kCols;
    for (int a = 1; a < kCols / 2; ++a) for (int e = 1; a + e < kCols / 2; ++e) { double x = most[(c + kCols - a) % kCols], y = most[(c + e) % kCols]; w = std::max(w, x * y * std::sin((a + e) * step) / (x * std::sin(a * step) + y * std::sin(e * step))); }
    o.out[c] = w;
  }
  for (int c = 0; c < kCols; ++c) {
    Hit x; for (int k = 0; !x.tri; ++k) x = cast(tris, o.mid, o.dir(c + (k % 2 ? 1 : -1) * ((k + 1) / 2)), 9 * r); double w[3] = {1 - x.u - x.v, x.u, x.v}; Bind& n = o.bind[c]; double sum = 0; int k = 0; std::array<double, 256> all{};
    for (int j = 0; j < 3; ++j) for (int i = 0; i < 4; ++i) all[at<uint8_t>(verts + x.tri->i[j] * 0x30 + 16 + i)] += w[j] * at<uint8_t>(verts + x.tri->i[j] * 0x30 + 12 + i) / 255.;
    for (; k < 4; ++k) { int m = (int)(std::max_element(all.begin(), all.end()) - all.begin()); if (all[m] <= 0) break; n.bone[k] = m; n.w[k] = all[m]; sum += all[m]; all[m] = 0; }
    for (double& y : n.w) y /= sum;
    for (int s = 0; s < 3; ++s) { V3 a = o.mid + o.dir(c) * (o.out[c] + 4 * r) - V3{0, 0, 1} * ((s + 1) * .5 * r); Hit y = cast(tris, a, o.dir(c) * -1., 4.6 * r); o.chest[c][s] = y.tri ? 4 * r - y.t : -.5 * r; }
  }
  if (maned) {      // hair moves by itself: all of the collar goes with the throat
    std::array<double, 256> sums{}; Bind n; double sum = 0; int k = 0; for (int c = -4; c <= 4; ++c) for (int j = 0; j < 4; ++j) if (o.bind[(c + kCols) % kCols].w[j] > 0) sums[o.bind[(c + kCols) % kCols].bone[j]] += o.bind[(c + kCols) % kCols].w[j];
    for (; k < 4; ++k) { int m = (int)(std::max_element(sums.begin(), sums.end()) - sums.begin()); if (sums[m] <= 0) break; n.bone[k] = m; n.w[k] = sums[m]; sum += sums[m]; sums[m] = 0; }
    for (double& y : n.w) y /= sum;
    for (Bind& b : o.bind) b = n;
  }
  // The cone: long enough to reach most of the way up the head, and wide enough for nearly all of it. Not the nose or the snout, they may look out.
  std::vector<double> high, over; auto part = [](std::vector<double>& v, double t) { if (v.empty()) return 0.; auto k = v.begin() + (size_t)(t * (v.size() - 1)); std::nth_element(v.begin(), k, v.end()); return *k; };
  const V3 side = cross(o.up, o.ahead);
  for (int pass = 0; pass < 2; ++pass) {
    for (const Tri& t : skinned) for (V3 x : t.p) {
      const V3 d = x - o.mid; const double z = dot(d, o.up) / r, a = dot(d, o.ahead) / r, s = dot(d, side) / r, from = std::hypot(a, s); if (z < .3 || from > 3.5) continue;
      if (!pass) { high.push_back(z); continue; }
      const double at = std::atan2(s, a) / (2 * 3.14159265358979) * kCols; if (std::fabs(at) < 2.5 || z > kConeTop * o.cone[1]) continue;
      over.push_back((from - o.out[((int)std::lround(at) + kCols) % kCols] / r + .06) / coneAt(z / o.cone[1]));
    }
    if (!pass) o.cone[1] = std::clamp(part(high, .97) * .85 / kConeTop, 1., 1.8); else o.cone[0] = std::clamp(part(over, .93), 1., 1.6);
  }
  o.ok = true; return o;
}
}  // namespace neck
