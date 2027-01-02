// How the cone of shame goes around a head: where its rim is, worked out from what the body shows (hairstyle, beard, helmet). No client code in here.
// The wall is straight from the collar to the rim. The collar's end moves with the neck and the rim with the head, so a head that turns takes the rim along.
#pragma once
#include <unordered_set>

#include "neck.h"

namespace conefit {
using tail::V3; using tail::dot; using tail::cross; using tail::len; using tail::unit; using neck::kCols;
constexpr double kPi = 3.14159265358979, kClear = .08, kLow = .28, kEar = 1.3, kOpen = .17;      // kClear: room between head and wall, in half head widths; kLow: how far up the wall hair may go through it, from 0 at the collar to 1 at the rim; kEar: what is further from the middle than this is an ear or a horn
struct Cone { bool ok = false; int head = -1; double half = 0, middle = 0; V3 rim[kCols]; double tilt = 0, high = 0, a = 0, b = 0, out = 0; };      // rim: in the body's resting pose; the rest is for tests. out: part of the hair that stays outside

constexpr double kTipX = 1.60, kTipZ = 2.48;      // the rim as drawn in the collar model (CONE in dev/tools/make_collar.py), which starts at 0, 0

// The axes for one strip of the wall, drawn from 0, 0 to the tip, so that it runs from `from` straight to `rim`. out: away from the neck there, length 1. wide: 1 reaches just to the rim.
inline void strip(const V3& from, const V3& rim, const V3& out, double wide, V3& X, V3& Z) {
  V3 d = rim - from; const double l = len(d), t = std::sqrt(kTipX * kTipX + kTipZ * kTipZ), c = kTipX / t, z = kTipZ / t, k = l / t * wide; d = unit(d, out);
  const V3 away = unit(out - d * dot(out, d), out); X = (d * c + away * z) * k; Z = (d * z - away * c) * k;
}

// The points of another model on the head, a helmet, moved by `by` to where it sits in the body's resting pose.
inline std::vector<V3> pointsOf(uintptr_t h, uintptr_t skin, uintptr_t base, const V3& by) {
  using body::at; using body::P3; std::vector<V3> out; const uint32_t nv = at<uint32_t>(h + 0x44), nt = at<uint32_t>(skin + 8); const uintptr_t verts = base + at<uint32_t>(h + 0x48), list = base + at<uint32_t>(skin + 4), tri = base + at<uint32_t>(skin + 0xC);
  for (uint32_t k = 0; k + 2 < nt && k < 60000; k += 3) {
    V3 p[3]; bool ok = true; for (int j = 0; j < 3 && ok; ++j) { const uint32_t i = at<uint16_t>(list + at<uint16_t>(tri + (k + j) * 2) * 2); ok = i < nv; if (ok) { const P3 q = at<P3>(verts + i * 0x30); p[j] = V3{q.x, q.y, q.z} + by; } }
    if (ok) { for (const V3& q : p) out.push_back(q); out.push_back((p[0] + p[1] + p[2]) * (1 / 3.)); }
  }
  return out;
}

// on(piece, geoset): is this piece of the body shown? more: other things on the head (a helmet), in the body's resting pose.
// soft: those need not be inside, they may go through the wall as hair does.
template <typename On> Cone fitOnce(uintptr_t h, uintptr_t skin, uintptr_t base, const neck::Ring& ring, On on, const std::vector<V3>& more, bool soft) {
  using body::at; using body::P3; Cone best; const body::Head hd = body::readHead(h, skin, base); if (hd.bone < 0 || !ring.ok) return best;
  const uint32_t nv = at<uint32_t>(h + 0x44), nb = at<uint32_t>(h + 0x34); const uintptr_t bones = base + at<uint32_t>(h + 0x38), verts = base + at<uint32_t>(h + 0x48), sub = base + at<uint32_t>(skin + 0x1C), list = base + at<uint32_t>(skin + 4), tri = base + at<uint32_t>(skin + 0xC);
  std::vector<char> ours(nb, 0); for (uint32_t i = 0; i < nb; ++i) { const int p = at<int16_t>(bones + i * 0x6C + 8); ours[i] = (int)i == hd.bone || (p >= 0 && p < (int)i && ours[p]); }
  int jaw = -1; std::vector<char> chews(nb, 0); for (uint32_t i = 0; i < nb; ++i) { const int p = at<int16_t>(bones + i * 0x6C + 8); if (at<int32_t>(bones + i * 0x6C) == 7 && ours[i]) jaw = i; chews[i] = (int)i == jaw || (p >= 0 && p < (int)i && chews[p]); }
  const P3 hinge = jaw < 0 ? P3{} : at<P3>(bones + jaw * 0x6C + 0x60); const V3 hang{hinge.x, hinge.y, hinge.z};      // the jaw: room for an open mouth too
  const double R = hd.r, r = ring.r;
  struct Dot { V3 p; int kind; };      // 0 the head, 1 hair, 2 ears and horns
  auto eared = [&](const V3& p, int id) { return id / 100 == 7 || std::fabs(p.y - hd.middle.y) > kEar * R; };
  std::vector<Dot> dots;
  for (const V3& p : more) dots.push_back({p, eared(p, 0) ? 2 : soft ? 1 : 0});
  for (uint32_t s = 0, ns = at<uint32_t>(skin + 0x18); s < ns && s < 512; ++s) {
    const uintptr_t g = sub + s * 0x20; const int id = at<uint16_t>(g); if (!on((int)s, id)) continue; const bool hair = (id > 0 && id < 400 && !(hd.faces && id > 100)) || neck::mane(h, skin, base, s);
    auto add = [&](const V3& p) { dots.push_back({p, hair ? 1 : eared(p, id) ? 2 : 0}); };
    for (uint32_t k = at<uint16_t>(g + 8), e = k + at<uint16_t>(g + 10); k + 2 < e; k += 3) {
      V3 p[3]; int held = 0, talks = 0; bool ok = true;
      for (int j = 0; j < 3 && ok; ++j) { const uint32_t i = at<uint16_t>(list + at<uint16_t>(tri + (k + j) * 2) * 2); if (i >= nv) { ok = false; break; } const uintptr_t v = verts + i * 0x30; const P3 q = at<P3>(v); p[j] = {q.x, q.y, q.z}; int m = 0; for (int w = 1; w < 4; ++w) if (at<uint8_t>(v + 12 + w) > at<uint8_t>(v + 12 + m)) m = w; const uint32_t b = at<uint8_t>(v + 16 + m); held += b < nb && ours[b]; talks += b < nb && chews[b]; }
      if (!ok || held < 2) continue;
      for (int open = 0; open < (talks >= 2 ? 2 : 1); ++open) {
        if (open) for (V3& q : p) q = hang + tail::rotate(q - hang, {0, 1, 0}, kOpen);
        add((p[0] + p[1] + p[2]) * (1 / 3.)); for (int j = 0; j < 3; ++j) { add(p[j]); if (len(p[j] - p[(j + 1) % 3]) > .25 * R) add((p[j] + p[(j + 1) % 3]) * .5); }
      }
    }
  }
  if (dots.size() < 20) return best;
  { std::unordered_set<uint64_t> seen; size_t n = 0; const double cell = 1 / (.08 * R);      // one of those that are all but in the same place
    for (const Dot& d : dots) { uint64_t key = d.kind; for (double x : {d.p.x, d.p.y, d.p.z}) key = key << 20 | ((uint64_t)(int64_t)std::floor(x * cell) & 0xFFFFF); if (seen.insert(key).second) dots[n++] = d; }
    dots.resize(n); }
  const V3 side = cross(ring.up, ring.ahead); double tall = 0; int count[3] = {}; for (const Dot& d : dots) if (!d.kind) tall = std::max(tall, dot(d.p - ring.mid, ring.up));
  for (const Dot& d : dots) count[d.kind] += dot(d.p - ring.mid, ring.up) > .25 * tall;      // what hangs lower is outside anyway
  static constexpr int N = 48, W = 40; double flat[kCols], cs[N], sn[N], least = 1e9; for (int k = 0; k < kCols; ++k) flat[k] = ring.out[k] + .02 * r; for (int n = 0; n < N; ++n) cs[n] = std::cos(n * 2 * kPi / N), sn[n] = std::sin(n * 2 * kPi / N);
  // One lean and height of the rim: how far out it must be in every direction, and the smallest rim that is.
  struct Try { double cost; int kinds; Cone c; }; std::vector<Try> tries;      // the best of each lean and height
  auto attempt = [&](double tilt, double part) {
    const double high = tall * part, ct = std::cos(tilt), st = std::sin(tilt); const V3 U = ring.up * ct + ring.ahead * st, E = ring.ahead * ct - ring.up * st, M = ring.mid + U * high, E2 = (E + ring.ahead) * .5;
    double need[3][N] = {}, mine = 1e9; float hang[2][N][W + 1] = {};      // hang: how much hair is further out than this
    for (const Dot& d : dots) {
      const V3 q = d.p - ring.mid; const double h0 = dot(q, ring.up), h1 = dot(M - d.p, U); if (h1 < 0 || h0 <= 0) continue;      // above the rim, or below the collar
      const double c0 = dot(q, E2), c = c0 / std::max(1e-9, std::hypot(c0, dot(q, side))), A = std::max(.2 * high, high * ct - c * 1.5 * R * st), B = std::max(.2 * high, high - c * r * st), f = h0 / A / (h0 / A + h1 / B); if (f < (d.kind == 1 ? kLow : .1)) continue;
      const V3 x = q - U * (high * f); const double ax = dot(x, E), ay = dot(x, side); const int n = ((int)std::lround(std::atan2(ay, ax) / (2 * kPi) * N) + N) % N;
      const double w = (std::hypot(ax, ay) + kClear * R - (1 - f) * flat[n / 2]) / f; need[d.kind][n] = std::max(need[d.kind][n], w); if (d.kind) hang[d.kind - 1][n][std::clamp((int)std::ceil(w / R * 8), 0, W)] += (float)(d.kind == 1 ? .3 + 1.4 * f : 1);
    }
    for (auto& g : hang) for (auto& h : g) for (int i = W; i-- > 0;) h[i] += h[i + 1];
    for (int o = -4; o <= 6; ++o) for (int q = 0; q < 5; ++q) for (int all = 0; all < 4; ++all) {      // the rim's middle, its shape, and around the head, all of the hair (1), the ears (2)
      const double off = o * .2 * R, wide = .8 + .1 * q; double most = (1.6 * R) * (1.6 * R);      // wide: across, against front to back
      for (int j = 0; j < 3; ++j) if (!j || all & j) for (int n = 0; n < N; ++n) if (need[j][n] > 0) { const double x = need[j][n] * cs[n] - off, y = need[j][n] * sn[n] / wide; most = std::max(most, x * x + y * y); }
      const double size = std::sqrt(most) * 1.01; if (size > 4.5 * R || std::fabs(off) > .8 * size) continue;
      double out = 0;
      for (int j = 1; j < 3; ++j) if (!(all & j) && count[j]) {
        double more = 0; for (int n = 0; n < N; ++n) if (hang[j - 1][n][0]) { const double b = sn[n] / wide, a2 = cs[n] * cs[n] + b * b, ab = cs[n] * off, e = (ab + std::sqrt(std::max(0., ab * ab - a2 * (off * off - size * size)))) / a2; more += hang[j - 1][n][std::clamp((int)std::floor(e / R * 8) + 1, 0, W)]; }
        out += more / count[j];
      }
      const double cost = size * (1 + wide) / 2 / R + 1.2 * std::fabs(wide - 1) + .25 * tilt + 9 * std::max(0., .9 - high * std::cos(tilt * .5) / tall) + 6 * out
        + 3.5 * std::pow(std::max(0., size / R - 2.4), 2) + 8 * std::max(0., .2 - (high * ct - (off + size) * st) / size);      // not huge, and the front not down on the chest
      if (cost < mine) { if (mine > 1e8) tries.emplace_back(); mine = cost; Cone& best = tries.back().c; tries.back().cost = cost; tries.back().kinds = all; best.ok = true; best.head = hd.bone; best.tilt = tilt; best.high = part; best.a = size; best.b = size * wide; best.out = out; for (int k = 0; k < kCols; ++k) best.rim[k] = M + E * (off + size * cs[2 * k]) + side * (size * wide * sn[2 * k]); }
    }
  };
  for (int t = 0; t <= 4; ++t) for (int e = 0; e <= 4; ++e) attempt(t * .22, .4 + .15 * e);
  for (double step : {.5, .25}) { const Try* top = nullptr; for (const Try& x : tries) if (!top || x.cost < top->cost) top = &x; if (!top) break; const double t0 = top->c.tilt, h0 = top->c.high; for (int t = -1; t <= 1; ++t) for (int e = -1; e <= 1; ++e) if (t || e) attempt(std::max(0., t0 + t * step * .22), std::clamp(h0 + e * step * .15, .35, 1.05)); }
  // The heights above are good guesses. Now the best few with the real wall: wider until all of the head is inside. What had to grow much, or is down on the chest then, loses.
  auto norm = [](const V3& v) { return unit(v, {0, 0, 1}); };
  std::sort(tries.begin(), tries.end(), [](const Try& a, const Try& b) { return a.cost < b.cost; }); if (tries.size() > 8) tries.resize(8);
  for (Try& one : tries) {
  Cone& c = one.c; const int kinds = one.kinds; const double before = c.a; V3 from[kCols], mid; for (int k = 0; k < kCols; ++k) from[k] = ring.mid + ring.dir(k) * (ring.out[k] + .04 * r), mid = mid + c.rim[k] * (1. / kCols);
  for (int turn = 0; turn < 5 && c.ok; ++turn) {
    double more = 0;
    for (int k = 0; k < kCols; ++k) {
      const V3 d = c.rim[k] - from[k], along = (c.rim[(k + 1) % kCols] - c.rim[(k + kCols - 1) % kCols]) + (from[(k + 1) % kCols] - from[(k + kCols - 1) % kCols]), out = norm(cross(along, d)), a = norm(along), grow = norm(c.rim[k] - mid); const double l2 = dot(d, d), wide = len(along) / 4;
      for (const Dot& x : dots) { if (x.kind && !(kinds & x.kind)) continue; const V3 q = x.p - from[k]; const double f = dot(q, d) / l2; if (f > 1 || f < (x.kind == 1 ? kLow : .1) || std::fabs(dot(q, a)) > wide || dot(x.p - (ring.mid + (mid - ring.mid) * f), grow) < 0) continue; more = std::max(more, (dot(q, out) + kClear * R * .7) / f / std::max(.4, dot(out, grow))); }
    }
    if (more <= 1e-4) break;
    more = std::min(more, .5 * R); c.a += more; c.b += more; for (V3& q : c.rim) q = q + norm(q - mid) * more;
  }
  double low = 1e9; for (const V3& q : c.rim) low = std::min(low, dot(q - ring.mid, ring.up)); const double grown = (c.a - before) / R;
  const double cost = one.cost + 2 * grown + 8 * std::max(0., .2 - low / c.a) + 3.5 * (std::pow(std::max(0., c.a / R - 2.4), 2) - std::pow(std::max(0., before / R - 2.4), 2)); if (cost < least) least = cost, best = c;
  }
  best.half = R; best.middle = hd.middle.y; best.tilt *= 180 / kPi; best.high *= tall;
  return best;
}
// The whole helmet inside if a cone of a sensible size can do that, otherwise only the head.
template <typename On> Cone fit(uintptr_t h, uintptr_t skin, uintptr_t base, const neck::Ring& ring, On on, const std::vector<V3>& more = {}) {
  const Cone c = fitOnce(h, skin, base, ring, on, more, false); if (more.empty() || (c.ok && c.a < 2.8 * c.half)) return c;
  const Cone s = fitOnce(h, skin, base, ring, on, more, true); return s.ok ? s : c;
}
}  // namespace conefit
