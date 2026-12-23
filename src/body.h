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

inline Info read(uintptr_t h, uintptr_t skin, uintptr_t base) {
  Info o;
  int nb = (int)at<uint32_t>(h + 0x34); uint32_t nv = at<uint32_t>(h + 0x44);
  uintptr_t bones = base + at<uint32_t>(h + 0x38), verts = base + at<uint32_t>(h + 0x48);
  if (nb <= 0 || nb > 1024) return o;
  auto pivot = [&](int i) { return at<P3>(bones + i * 0x6C + 0x60); };
  auto parent = [&](int i) { return (int)at<int16_t>(bones + i * 0x6C + 8); };
  int w = -1;
  for (int i = 0; i < nb && w < 0; ++i) if (at<int32_t>(bones + i * 0x6C) == 5) w = i;   // key bone 5
  if (w < 0 || pivot(w).z < .1f) return o;
  const P3 wp = pivot(w); const float H = wp.z;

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
  float z0 = H * .95f, back = 1e9f;
  for (auto& v : body)
    if (v.bare && std::fabs(v.p.y) < .08f * H && std::fabs(v.p.z - z0) < .08f * H) back = std::min(back, v.p.x);
  if (back > 1e8f) back = wp.x - .12f * H;
  o.waist = w; o.anchor = {back + .035f * H, 0, z0}; o.size = .35f + .45f * H; o.ok = true;

  // Legs: from a low bone up to the last one that is still off to the side.
  Leg legs[2];
  for (int side = 0; side < 2; ++side) {
    float sg = side ? 1.f : -1.f, bestZ = -1;
    for (int i = 0; i < nb; ++i) {
      P3 p = pivot(i);
      if (p.y * sg < .03f * H || p.z > .3f * H || p.z <= bestZ) continue;
      int top = i, n = 0;
      for (int k = parent(i); k >= 0 && k < nb && n < 32 && pivot(k).y * sg > .03f * H; k = parent(k), ++n) top = k;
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
      if (v.bare && std::fabs(v.p.y) < .1f * H)
        for (int e = 0; e < 2; ++e) if (std::fabs(v.p.z - (e ? hi : lo)) < .1f * H) bx[e] = std::min(bx[e], v.p.x);
    if (bx[0] < 1e8f && bx[1] < 1e8f) {
      float r = .17f * H; o.torso = o.limbs;
      o.limb[o.limbs++] = {spine, {bx[0] + r, 0, lo + r * .5f}, {bx[1] + r, 0, hi - r * .5f}, r};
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

}  // namespace body
