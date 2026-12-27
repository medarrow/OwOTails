// What the tail needs to know about a character model: where it starts, and the legs and hips it collides with.
// Read from the mesh and skeleton (a version 256 M2), so every race, and every model patch, is covered without a
// table. `base` is added to the offsets: 0 for a model the client has loaded (they are pointers by then), or the
// address of the file's bytes in the offline test.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace body {

struct P3 { float x, y, z; };
template <typename T> T at(uintptr_t p) { return *reinterpret_cast<const T*>(p); }

struct Limb { int bone = -1; P3 a{}, b{}; float r = 0; };   // moves with `bone`; a, b in model space
struct Leg { int hip = -1, knee = -1, ankle = -1; };

struct Info {
  bool ok = false;
  int waist = 0;
  P3 anchor{};
  float size = 1;
  Limb limb[6];     // thigh and shin per side, the hips, the torso
  int hips = -1, torso = -1;   // their places in limb
  int limbs = 0;
  int turn = -1; float lift = 0, lowest = -9; // the bone that says where the tail points, if not the waist; and higher by this, in radians
  std::vector<int> fold; P3 foldAt{};   // bones of a tail of its own to fold away, and where to (beasts.h)
  std::vector<char> arm;   // per bone: part of an arm
};

inline float dist(P3 a, P3 b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }
inline float toSegment(P3 p, P3 a, P3 b, float* where = nullptr) {
  P3 d{b.x - a.x, b.y - a.y, b.z - a.z}; float l = d.x * d.x + d.y * d.y + d.z * d.z;
  float t = l > 1e-9f ? ((p.x - a.x) * d.x + (p.y - a.y) * d.y + (p.z - a.z) * d.z) / l : 0;
  if (where) *where = t;
  t = std::clamp(t, 0.f, 1.f);
  return dist(p, {a.x + d.x * t, a.y + d.y * t, a.z + d.z * t});
}

// place: how high the tail starts, as a part of the waist's height
inline Info read(uintptr_t h, uintptr_t skin, uintptr_t base, float place = .95f) {
  Info o;
  int nb = (int)at<uint32_t>(h + 0x34); uint32_t nv = at<uint32_t>(h + 0x44);
  uintptr_t bones = base + at<uint32_t>(h + 0x38), verts = base + at<uint32_t>(h + 0x48);
  if (nb <= 0 || nb > 1024) return o;
  auto pivot = [&](int i) { return at<P3>(bones + i * 0x6C + 0x60); };
  auto parent = [&](int i) { return (int)at<int16_t>(bones + i * 0x6C + 8); };
  int w = -1;
  for (int i = 0; i < nb && w < 0; ++i) if (at<int32_t>(bones + i * 0x6C) == 5) w = i;   // key bone 5
  // Creatures may not name it: then the lowest bone in the middle that a left and a right leg hang from.
  auto foot = [&](int top) { for (int i = top + 1; i < nb; ++i) if (pivot(i).z < .2f * pivot(top).z) for (int k = parent(i), n = 0; k >= 0 && k < nb && n < 32; k = parent(k), ++n) if (k == top) return true; return false; };
  const bool named = w >= 0;   // else the 2004 worgen: its belt sits lower
  if (!named) for (int i = 0; i < nb; ++i) {
    P3 p = pivot(i); if (std::fabs(p.y) > .03f * p.z || p.z < .1f || (w >= 0 && p.z >= pivot(w).z)) continue;
    bool side[2] = {};
    for (int k = i + 1; k < nb; ++k) if (parent(k) == i && std::fabs(pivot(k).y) > .05f * p.z && foot(k)) side[pivot(k).y > 0] = true;
    if (side[0] && side[1]) w = i;
  }
  if (w < 0 || pivot(w).z < .1f) return o;
  const P3 wp = pivot(w); const float H = wp.z, my = named ? wp.y : 0;   // the female gnome stands beside the middle of her model

  // Vertices of the bare body (geoset 0) and of the standard hair, boot, glove... pieces (x01).
  struct Vert { P3 p; int bone; bool bare; };
  std::vector<Vert> body;
  uint32_t ns = at<uint32_t>(skin + 0x18); uintptr_t sub = base + at<uint32_t>(skin + 0x1C), list = base + at<uint32_t>(skin + 4);
  for (uint32_t s = 0; s < ns && s < 512; ++s) {
    uintptr_t r = sub + s * 0x20; int id = at<uint16_t>(r);
    if (id != 0 && id % 100 != 1) continue;
    for (uint32_t v = at<uint16_t>(r + 4), e = v + at<uint16_t>(r + 6); v < e; ++v) {
      uint32_t i = at<uint16_t>(list + v * 2); if (i >= nv) continue;
      uintptr_t q = verts + i * 0x30; int best = 0;
      for (int k = 1; k < 4; ++k) if (at<uint8_t>(q + 12 + k) > at<uint8_t>(q + 12 + best)) best = k;
      body.push_back({at<P3>(q), at<uint8_t>(q + 16 + best), id == 0});
    }
  }

  o.arm.assign(nb, 0);
  for (int i = 0; i < nb; ++i) { int key = at<int32_t>(bones + i * 0x6C), p = parent(i); o.arm[i] = (key >= 0 && key <= 3) || (p >= 0 && p < i && o.arm[p]); }

  // The tail starts on the back, a little below the waist.
  float z0 = H * (named ? place : place - .03f), back = 1e9f;
  for (auto& v : body)
    if (v.bare && (named || v.bone <= w) && std::fabs(v.p.y - my) < .08f * H &&   // a creature's loincloth hangs on bones after the hip
        std::fabs(v.p.z - z0) < .08f * H) back = std::min(back, v.p.x);
  if (back > 1e8f) back = wp.x - .12f * H;
  o.waist = w; o.anchor = {back + .035f * H, my, z0}; o.size = .35f + .45f * H; o.ok = true;

  // Legs: from a low bone up to the last one that is still off to the side.
  Leg legs[2];
  for (int side = 0; side < 2; ++side) {
    float sg = side ? 1.f : -1.f, bestZ = -1;
    for (int i = 0; i < nb; ++i) {
      P3 p = pivot(i);
      if ((p.y - my) * sg < .03f * H || p.z > .3f * H || p.z <= bestZ) continue;
      int top = i, n = 0;
      for (int k = parent(i); k >= 0 && k < nb && n < 32 && (pivot(k).y - my) * sg > .03f * H; k = parent(k), ++n) top = k;
      float hz = pivot(top).z;
      if (hz < .6f * H || hz > 1.25f * H) continue;
      int knee = -1; float mid = (hz + p.z) / 2;
      for (int k = parent(i); k >= 0 && k != top; k = parent(k))
        if (knee < 0 || std::fabs(pivot(k).z - mid) < std::fabs(pivot(knee).z - mid)) knee = k;
      if (knee < 0) continue;
      bestZ = p.z; legs[side] = {top, knee, i};
    }
  }
  auto radius = [&](int bone, P3 a, P3 b) {
    std::vector<float> d;
    for (auto& v : body) { float t; if (v.bone != bone) continue; float r = toSegment(v.p, a, b, &t); if (t > .1f && t < .95f) d.push_back(r); }
    if (d.size() < 4) return .09f * H;
    std::nth_element(d.begin(), d.begin() + d.size() * 3 / 4, d.end());
    return std::clamp(d[d.size() * 3 / 4], .04f * H, .2f * H);
  };
  for (auto& g : legs) {
    if (g.hip < 0) continue;
    P3 a = pivot(g.hip), k = pivot(g.knee), f = pivot(g.ankle);
    o.limb[o.limbs++] = {g.hip, a, k, radius(g.hip, a, k)};
    o.limb[o.limbs++] = {g.knee, k, f, radius(g.knee, k, f)};
  }
  if (legs[0].hip >= 0 && legs[1].hip >= 0) {
    P3 a = pivot(legs[0].hip), b = pivot(legs[1].hip);
    o.hips = o.limbs;
    o.limb[o.limbs++] = {w, a, b, std::clamp((a.x + b.x) / 2 - back, .06f * H, .25f * H)};
  }
  // The torso: along the back, from above the waist to the shoulders.
  int spine = -1; float top = 0; int arms = 0;
  for (int i = 0; i < nb; ++i) {
    int key = at<int32_t>(bones + i * 0x6C);
    if (key == 4) spine = i;
    if (key == 2 || key == 3) top += pivot(i).z, ++arms;
  }
  if (spine >= 0 && arms == 2) {
    top /= 2;
    float lo = H * 1.12f, hi = std::max(top - .02f * H, lo + .1f * H), bx[2] = {1e9f, 1e9f};
    for (auto& v : body)
      if (v.bare && std::fabs(v.p.y - my) < .1f * H)
        for (int e = 0; e < 2; ++e) if (std::fabs(v.p.z - (e ? hi : lo)) < .1f * H) bx[e] = std::min(bx[e], v.p.x);
    if (bx[0] < 1e8f && bx[1] < 1e8f) {
      float r = .17f * H; o.torso = o.limbs;
      o.limb[o.limbs++] = {spine, {bx[0] + r, my, lo + r * .5f}, {bx[1] + r, my, hi - r * .5f}, r};
    }
  }
  return o;
}

// A tail the model already has (tauren): its mesh pieces (submesh numbers), so they can be hidden under ours. A small
// separate piece in the middle, behind and below the waist, on bones that hang there. Cloaks reach higher.
inline std::vector<int> ownTail(uintptr_t h, uintptr_t skin, uintptr_t base) {
  std::vector<int> out; int nb = (int)at<uint32_t>(h + 0x34); uint32_t nv = at<uint32_t>(h + 0x44);
  uintptr_t bones = base + at<uint32_t>(h + 0x38), verts = base + at<uint32_t>(h + 0x48);
  if (nb <= 0 || nb > 1024) return out;
  auto pivot = [&](int i) { return at<P3>(bones + i * 0x6C + 0x60); };
  int w = -1; for (int i = 0; i < nb && w < 0; ++i) if (at<int32_t>(bones + i * 0x6C) == 5) w = i;
  if (w < 0 || pivot(w).z < .1f) return out;
  const P3 wp = pivot(w); const float H = wp.z;
  uint32_t ns = at<uint32_t>(skin + 0x18); uintptr_t sub = base + at<uint32_t>(skin + 0x1C), list = base + at<uint32_t>(skin + 4);
  for (uint32_t s = 0; s < ns && s < 512; ++s) {
    uintptr_t r = sub + s * 0x20; int n = at<uint16_t>(r + 6), id = at<uint16_t>(r) / 100, behind = 0; float hi = -1e9f, lo = 1e9f, wide = 0;
    if (n < 12 || (id != 0 && id != 15 && id != 19)) continue;
    for (uint32_t v = at<uint16_t>(r + 4), e = v + n; v < e; ++v) {
      uint32_t i = at<uint16_t>(list + v * 2); if (i >= nv) continue;
      uintptr_t q = verts + i * 0x30; P3 p = at<P3>(q); int best = 0;
      for (int k = 1; k < 4; ++k) if (at<uint8_t>(q + 12 + k) > at<uint8_t>(q + 12 + best)) best = k;
      int b = at<uint8_t>(q + 16 + best); hi = std::max(hi, p.z); lo = std::min(lo, p.z); wide = std::max(wide, std::fabs(p.y));
      if (b < nb && b != w && std::fabs(pivot(b).y) < .12f * H && pivot(b).x < wp.x - .1f * H && pivot(b).z < 1.2f * H) ++behind;
    }
    if (hi < 1.35f * H && lo < .75f * H && wide < .37f * H && behind * 3 > n) out.push_back((int)s);
  }
  return out;
}
// The male tauren has his tail six times, once for every length of cape. For each piece of ownTail: the piece of the cape
// it belongs to, which is on when this tail should be; -1 always on, -2 never (a copy with nothing to go by).
inline std::vector<int> tailTwins(uintptr_t skin, uintptr_t base, const std::vector<int>& tail) {
  std::vector<int> out; uint32_t ns = at<uint32_t>(skin + 0x18); uintptr_t sub = base + at<uint32_t>(skin + 0x1C);
  for (int t : tail) {
    int id = at<uint16_t>(sub + t * 0x20), twin = id % 100 > 1 ? -2 : -1;
    if (id) for (uint32_t s = 0; s < ns && s < 512; ++s) if (at<uint16_t>(sub + s * 0x20) == id && std::find(tail.begin(), tail.end(), (int)s) == tail.end()) { twin = (int)s; break; }
    out.push_back(twin);
  }
  return out;
}

// ---- the head, for ears
struct Head { bool faces = false; int bone = -1; P3 middle{}, top{}; float r = 0; };   // r: half its width, top: where helmets are attached

// Casts a line in the y-z plane from `from` through the head's surface; how far away it comes out. pieces: which submeshes
// count. outer: the last surface (hair), otherwise the first one (skull). 0: nothing hit.
template <typename F> float through(uintptr_t h, uintptr_t skin, uintptr_t base, P3 from, float dy, float dz, float most, bool outer, F pieces) {
  uint32_t nv = at<uint32_t>(h + 0x44), ns = at<uint32_t>(skin + 0x18), ni = at<uint32_t>(skin + 8);
  uintptr_t verts = base + at<uint32_t>(h + 0x48), sub = base + at<uint32_t>(skin + 0x1C), list = base + at<uint32_t>(skin + 4), tris = base + at<uint32_t>(skin + 0xC);
  float best = 0;
  for (uint32_t s = 0; s < ns && s < 512; ++s) {
    uintptr_t r = sub + s * 0x20; if (at<uint16_t>(r) >= 100 || !pieces((int)s, (int)at<uint16_t>(r))) continue;
    for (uint32_t k = at<uint16_t>(r + 8), e = std::min<uint32_t>(ni, k + at<uint16_t>(r + 10)); k + 2 < e; k += 3) {
      P3 p[3]; bool ok = true;
      for (int j = 0; j < 3; ++j) { uint32_t i = at<uint16_t>(list + at<uint16_t>(tris + (k + j) * 2) * 2); if (i >= nv) { ok = false; break; } p[j] = at<P3>(verts + i * 0x30); }
      if (!ok) continue;
      // in the line's own frame: x, across, along
      float q[3][3]; for (int j = 0; j < 3; ++j) { float y = p[j].y - from.y, z = p[j].z - from.z; q[j][0] = p[j].x - from.x; q[j][1] = y * dz - z * dy; q[j][2] = y * dy + z * dz; }
      float a = q[1][0] * q[2][1] - q[2][0] * q[1][1], b = q[2][0] * q[0][1] - q[0][0] * q[2][1], c = q[0][0] * q[1][1] - q[1][0] * q[0][1], d = a + b + c;
      if (std::fabs(d) < 1e-12f || !((a >= 0 && b >= 0 && c >= 0) || (a <= 0 && b <= 0 && c <= 0))) continue;
      float t = (a * q[0][2] + b * q[1][2] + c * q[2][2]) / d;
      if (t > .005f && t < most && (best == 0 || (outer ? t > best : t < best))) best = t;
    }
  }
  return best;
}

// The back of a mount behind its rider, as a row of rounded pieces, so that a tail lies on it instead of hanging into it.
inline Info mountBack(uintptr_t h, uintptr_t skin, uintptr_t base) {
  Info o; P3 seat{}; int bone = -1; uintptr_t marks = base + at<uint32_t>(h + 0x108);
  for (uint32_t i = 0, n = at<uint32_t>(h + 0x104); i < n && i < 256; ++i) if (at<uint32_t>(marks + i * 0x30) == 0) bone = at<uint16_t>(marks + i * 0x30 + 4), seat = at<P3>(marks + i * 0x30 + 8);
  if (bone < 0) return o;
  auto all = [](int, int) { return true; };
  P3 last{}; float wide = 0; bool any = false;
  for (int k = 0; k < 7; ++k) {
    P3 p{seat.x + .15f - k * .25f, seat.y, seat.z + .6f}; float d = through(h, skin, base, p, 0, -1, 1.6f, false, all); if (d <= 0) break;
    p.z -= d; if (any && last.z - p.z > .45f) break;      // over the edge
    float w = .6f; for (float side : {-1.f, 1.f}) { float best = 0; for (float below : {.12f, .22f, .32f}) best = std::max(best, through(h, skin, base, {p.x, p.y, p.z - below}, side, 0, 1.2f, false, all)); w = std::min(w, best); }
    if (w < .08f) { if (any) break; w = .2f; }            // its tail, or a mane
    if (any && o.limbs < (int)(sizeof o.limb / sizeof *o.limb)) { float r = std::min(w, wide); o.limb[o.limbs++] = {bone, {last.x, last.y, last.z - r}, {p.x, p.y, p.z - r}, r}; }
    last = p; wide = w; any = true;
  }
  o.ok = o.limbs > 0; return o;
}

// The same, straight ahead (way 1) or back (-1) to the first surface of the skull.
template <typename F> float ahead(uintptr_t h, uintptr_t skin, uintptr_t base, P3 from, float way, float most, F pieces) {
  uint32_t nv = at<uint32_t>(h + 0x44), ns = at<uint32_t>(skin + 0x18), ni = at<uint32_t>(skin + 8);
  uintptr_t verts = base + at<uint32_t>(h + 0x48), sub = base + at<uint32_t>(skin + 0x1C), list = base + at<uint32_t>(skin + 4), tris = base + at<uint32_t>(skin + 0xC);
  float best = 0;
  for (uint32_t s = 0; s < ns && s < 512; ++s) {
    uintptr_t r = sub + s * 0x20; if (!pieces((int)s, at<uint16_t>(r))) continue;
    for (uint32_t k = at<uint16_t>(r + 8), e = std::min<uint32_t>(ni, k + at<uint16_t>(r + 10)); k + 2 < e; k += 3) {
      float q[3][3]; bool ok = true;
      for (int j = 0; j < 3; ++j) { uint32_t i = at<uint16_t>(list + at<uint16_t>(tris + (k + j) * 2) * 2); if (i >= nv) { ok = false; break; } P3 p = at<P3>(verts + i * 0x30); q[j][0] = p.y - from.y; q[j][1] = p.z - from.z; q[j][2] = (p.x - from.x) * way; }
      if (!ok) continue;
      float a = q[1][0] * q[2][1] - q[2][0] * q[1][1], b = q[2][0] * q[0][1] - q[0][0] * q[2][1], c = q[0][0] * q[1][1] - q[1][0] * q[0][1], d = a + b + c;
      if (std::fabs(d) < 1e-12f || !((a >= 0 && b >= 0 && c >= 0) || (a <= 0 && b <= 0 && c <= 0))) continue;
      float t = (a * q[0][2] + b * q[1][2] + c * q[2][2]) / d; if (t > .005f && t < most && (best == 0 || t < best)) best = t;
    }
  }
  return best;
}

inline Head readHead(uintptr_t h, uintptr_t skin, uintptr_t base) {
  Head o; int nb = (int)at<uint32_t>(h + 0x34); uintptr_t bones = base + at<uint32_t>(h + 0x38), marks = base + at<uint32_t>(h + 0x108); P3 top{};
  for (uint32_t i = 0, n = at<uint32_t>(h + 0x104); i < n && i < 256; ++i) if (at<uint32_t>(marks + i * 0x30) == 11) top = at<P3>(marks + i * 0x30 + 8);   // where helmets go
  int bone = -1; for (int i = 0; i < nb && nb <= 1024 && bone < 0; ++i) if (at<int32_t>(bones + i * 0x6C) == 6) bone = i;
  if (bone < 0 || top.z < .1f) return o;
  // Goblins have no head in the body piece: each of their faces, pieces 102 and up, is a whole one.
  float high[2] = {-9, -9}; uintptr_t verts = base + at<uint32_t>(h + 0x48), sub = base + at<uint32_t>(skin + 0x1C), list = base + at<uint32_t>(skin + 4);
  for (uint32_t s = 0, ns = at<uint32_t>(skin + 0x18); s < ns && s < 512; ++s) {
    int id = at<uint16_t>(sub + s * 0x20); if (id > 1 && id != 102) continue;
    for (uint32_t k = at<uint16_t>(sub + s * 0x20 + 4), e = k + at<uint16_t>(sub + s * 0x20 + 6); k < e && k < at<uint32_t>(skin); ++k) if (uint32_t i = at<uint16_t>(list + k * 2); i < at<uint32_t>(h + 0x44)) high[id > 1] = std::max(high[id > 1], at<P3>(verts + i * 0x30).z);
  }
  o.faces = high[1] > high[0] + .05f;
  auto skull = [&](int, int id) { return id <= 1 || (o.faces && id == 102); };
  P3 neck = at<P3>(bones + bone * 0x6C + 0x60); float up = through(h, skin, base, {top.x, top.y, neck.z}, 0, 1, 1, true, skull);
  float z = up > .05f ? neck.z + up : top.z - .04f, r = .09f;
  for (int k = 0; k < 6; ++k) {
    float a = through(h, skin, base, {top.x, top.y, z - r}, 1, 0, .4f, false, skull), b = through(h, skin, base, {top.x, top.y, z - r}, -1, 0, .4f, false, skull);
    float w = a > 0 && b > 0 ? (a + b) / 2 : std::max(a, b); if (w > 0) r = (r + std::clamp(w, .05f, .2f)) / 2;
  }
  o.top = top; o.bone = bone; o.middle = {top.x - .6f * r, top.y, z - r}; o.r = r;
  // The helmet point is far back on some races (gnomes, dwarves): never behind 55% of the way from the back of the skull to the forehead
  P3 brow = {o.middle.x, top.y, z - .6f * r}; float f = ahead(h, skin, base, brow, 1, 3.5f * r, skull), b = ahead(h, skin, base, brow, -1, 3.5f * r, skull);
  if (f > 0 && b > 0 && b < .55f * (f + b)) o.middle.x += .55f * (f + b) - b;
  return o;
}

// ---- portraits
// A track's first key in the standing animation. n floats; false: it has none.
inline bool standKey(uintptr_t track, uintptr_t base, int seq, int n, float* out) {
  const uint32_t ranges = at<uint32_t>(track + 4), keys = std::min(at<uint32_t>(track + 12), at<uint32_t>(track + 20)); if (!keys) return false;
  uint32_t first = at<int16_t>(track + 2) < 0 && (uint32_t)seq < ranges ? at<uint32_t>(base + at<uint32_t>(track + 8) + seq * 8) : 0; first = std::min(first, keys - 1);
  const int size = n * (at<uint16_t>(track) > 1 ? 3 : 1);      // curved ones have two more values with each key
  for (int i = 0; i < n; ++i) out[i] = at<float>(base + at<uint32_t>(track + 24) + (first * size + i) * 4); return true;
}
// Where a point of this bone is when the character stands: orcs, trolls and undead stoop, and their models don't.
inline P3 standing(uintptr_t h, uintptr_t base, int bone, P3 p) {
  int seq = 0; const uintptr_t anims = base + at<uint32_t>(h + 0x20), bones = base + at<uint32_t>(h + 0x38); const int nb = (int)at<uint32_t>(h + 0x34);
  for (uint32_t i = 0, n = at<uint32_t>(h + 0x1C); i < n; ++i) if (at<uint32_t>(anims + i * 0x44) == 0) { seq = i; break; }      // Stand, its first variation
  for (int deep = 0; bone >= 0 && bone < nb && deep < 64; ++deep) {
    const uintptr_t b = bones + bone * 0x6C; const P3 o = at<P3>(b + 0x60); float t[3] = {}, q[4] = {0, 0, 0, 1}, s[3] = {1, 1, 1};
    standKey(b + 0x0C, base, seq, 3, t); standKey(b + 0x28, base, seq, 4, q); standKey(b + 0x44, base, seq, 3, s);
    const float x = (p.x - o.x) * s[0], y = (p.y - o.y) * s[1], z = (p.z - o.z) * s[2], cx = 2 * (q[1] * z - q[2] * y), cy = 2 * (q[2] * x - q[0] * z), cz = 2 * (q[0] * y - q[1] * x);
    p = {x + q[3] * cx + q[1] * cz - q[2] * cy + o.x + t[0], y + q[3] * cy + q[2] * cx - q[0] * cz + o.y + t[1], z + q[3] * cz + q[0] * cy - q[1] * cx + o.z + t[2]};
    const int up = at<int16_t>(b + 8); if (up >= bone) break; bone = up;
  }
  return p;
}
// Portrait cameras look at a bare head, and tall ears would end above the picture. This makes the head smaller and lower, as little as these ears need:
// for the model's own portrait camera. top, side: how far the tips are from the head's middle. false: nothing to do.
struct Fit { float size = 1, at[3] = {}; };
inline bool portraitFit(uintptr_t h, uintptr_t base, const Head& d, double top, double side, Fit& out) {
  if (d.bone < 0 || !at<uint32_t>(h + 0x12C)) return false; const uint16_t cam = at<uint16_t>(base + at<uint32_t>(h + 0x130)); if (cam >= at<uint32_t>(h + 0x124)) return false;
  const uintptr_t c = base + at<uint32_t>(h + 0x128) + cam * 0x7C; const P3 eye = at<P3>(c + 0x2C), look = at<P3>(c + 0x54), mid = standing(h, base, d.bone, d.middle);
  double f[3] = {look.x - eye.x, look.y - eye.y, look.z - eye.z}; const double len = std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]), flat = std::hypot(f[0], f[1]) / len; if (len < .01 || flat < .1) return false;
  for (double& v : f) v /= len; const double right[3] = {f[1] / flat, -f[0] / flat, 0}, up[3] = {right[1] * f[2], -right[0] * f[2], right[0] * f[1] - right[1] * f[0]}, m[3] = {mid.x, mid.y, mid.z}, rel[3] = {mid.x - eye.x, mid.y - eye.y, mid.z - eye.z};
  auto dot = [&](const double* v) { return rel[0] * v[0] + rel[1] * v[1] + rel[2] * v[2]; };
  const double r = d.r, R = dot(f) * std::tan(at<float>(c + 4) / 2.8284), x = dot(right), y = dot(up); if (R < r) return false;      // R: from the middle of the picture to its edge
  side *= std::abs(right[1]); double nx = x, ny = y, s = 1; bool ok = false;
  for (; s > .5; s -= .02) {
    const double low = 1.3 * r * s - .8 * R;      // the chin stays in it
    nx = x * s; for (double down = 0; down < .22 && !ok; down += .04) if (ny = y - down * R; ny < low && down > 0) break; else ok = std::hypot(std::abs(nx) + side * s, ny + top * s) <= .93 * R;
    if (ok) break;
  }
  if (!ok) ny = std::max(1.3 * r * s - .8 * R, std::min(y, .9 * R - top * s));      // the tallest ears may lose their tips: a head smaller than half says nothing any more
  if (s > .999 && ny > y - .001) return false;
  out.size = (float)s; for (int k = 0; k < 3; ++k) out.at[k] = (float)(m[k] * (1 - s) + right[k] * (nx - x) + up[k] * (ny - y)); return true;
}

}  // namespace body
