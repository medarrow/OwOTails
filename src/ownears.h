#pragma once
// The ears a character has by itself. Most bodies carry them as pieces of the mesh: 702, and many also 701, smaller ones for
// under a helmet; the client shows one of them. High elves and dwarves have their ears in the body piece. This prepares a
// model while it is being loaded: ears in the body become a piece of their own, and new pieces 701 close the holes below them.
// What is split off keeps the number of its piece, so the client always shows it; Fix::own lists it, with the piece it belongs to
// (goblins have several faces, each a whole head). The caps are in Fix::caps; under a helmet they show too, inside the small ears.
// Tauren also get a patch over the hole that their own tail comes out of (Fix::patch). It is always there: their tail hides it.
// Nobody looks different until those pieces are switched off. Works on view 0 of a version 256 model, in memory only.
#include <algorithm>
#include <array>
#include <map>
#include <memory>
#include <vector>
#include "body.h"

#ifndef OWNEARS_LOG
#define OWNEARS_LOG(...) ((void)0)
#endif
#ifndef OWNEARS_OUT
#define OWNEARS_OUT(x) x
#endif

namespace ownears {
using body::at; using body::P3;
struct Fix { std::vector<uint8_t> verts; std::vector<uint16_t> list, tris; std::vector<uint32_t> props; std::vector<uint8_t> subs, units; std::vector<std::array<int, 2>> own, caps; int ears = 0, cap = 0, patch = 0; };
typedef std::array<int, 3> Key;
inline Key keyOf(P3 p) { return {(int)std::lround(p.x * 2500), (int)std::lround(p.y * 2500), (int)std::lround(p.z * 2500)}; }

inline bool named(const char* path, const char* name) {
  const char* s = strrchr(path, '\\'); s = s ? s + 1 : path; size_t n = strlen(name); return !_strnicmp(s, name, n) && (s[n] == '.' || !s[n]);
}
// How far, in head widths, something must stick out to be an ear, for bodies that have them in one piece; 0 otherwise
inline float builtIn(const char* path) {
  static const struct { const char* name; float out; } k[] = {{"BloodElfFemale", 1.15f}, {"BloodElfMale", 1.4f}, {"DwarfFemale", 1.1f}, {"DwarfMale", 1.1f}, {"GoblinFemale", 1.2f}, {"GoblinMale", 1.2f}};
  for (auto& e : k) if (named(path, e.name)) return e.out;
  return 0;
}

// h: header; everything it points to is at base + offset (base 0 once the client has unpacked it).
// rings: the body wears earrings that hang on its neck by a corner
inline std::unique_ptr<Fix> make(uintptr_t h, uintptr_t base, const char* path) {
  const float out = OWNEARS_OUT(builtIn(path)); const bool rings = named(path, "TrollFemale");
  if (!at<uint32_t>(h + 0x4C)) return nullptr;
  uintptr_t skin = base + at<uint32_t>(h + 0x50), hv = base + at<uint32_t>(h + 0x48);
  uint32_t nv = at<uint32_t>(h + 0x44), nl = at<uint32_t>(skin), nt = at<uint32_t>(skin + 8), np = at<uint32_t>(skin + 0x10), ns = at<uint32_t>(skin + 0x18), nu = at<uint32_t>(skin + 0x20);
  if (!nv || nl != np || nl > 60000 || nt > 60000 || ns > 500 || nu > 2000) return nullptr;
  auto f = std::make_unique<Fix>();
  auto copy = [&](auto& v, uint32_t at_, size_t bytes) { v.resize(bytes / sizeof v[0]); memcpy(v.data(), reinterpret_cast<const void*>(base + at<uint32_t>(skin + at_)), bytes); };
  f->verts.resize(nv * 0x30); memcpy(f->verts.data(), reinterpret_cast<const void*>(hv), nv * 0x30);
  copy(f->list, 4, nl * 2); copy(f->tris, 0xC, nt * 2); copy(f->props, 0x14, np * 4); copy(f->subs, 0x1C, ns * 0x20); copy(f->units, 0x24, nu * 0x18);
  for (uint16_t i : f->list) if (i >= nv) return nullptr;
  for (uint16_t i : f->tris) if (i >= nl) return nullptr;
  auto u16 = [&](uint32_t s, int o) -> uint16_t& { return *reinterpret_cast<uint16_t*>(&f->subs[s * 0x20 + o]); };
  auto pos = [&](uint32_t i) { return *reinterpret_cast<const P3*>(&f->verts[f->list[i] * 0x30u]); };
  int has701 = 0, has702 = 0;
  for (uint32_t s = 0; s < ns; ++s) { if (u16(s, 8) + u16(s, 0xA) > (int)nt) return nullptr; has701 += u16(s, 0) == 701; has702 += u16(s, 0) == 702; }
  if (!has702 && out <= 0) { OWNEARS_LOG("no ears"); return nullptr; }
  body::Head head = body::readHead(h, skin, base); if (head.bone < 0) { OWNEARS_LOG("no head"); return nullptr; }
  const float r = head.r, floor = head.middle.z - 1.35f * r;

  std::vector<std::vector<uint16_t>> earTris(ns);    // by the piece they come out of
  std::vector<std::vector<uint32_t>> heads(1); std::map<int, int> face;
  for (uint32_t s = 0; s < ns; ++s) {
    int id = u16(s, 0); if (!head.faces || has702) { if (id == 0) heads[0].push_back(s); continue; }
    if (id / 100 != 1) continue; auto t = face.insert({id, (int)face.size()}); if (t.first->second >= (int)heads.size()) heads.push_back({}); heads[t.first->second].push_back(s);
  }
  if (!has702) for (auto& own : heads) {
    int before = f->ears;
    for (int side = -1; side <= 1; side += 2) {
      // what sticks out, in clumps; the ear is the biggest (the others are eyebrows and earrings)
      std::map<Key, Key> up; auto root = [&](Key k) { while (up[k] != k) k = up[k]; return k; };
      auto sticks = [&](P3 p) { return p.y * side > out * r && p.z > floor; };
      for (uint32_t s : own) for (int k = u16(s, 8); k + 2 < u16(s, 8) + u16(s, 0xA); k += 3) {
        Key a{}; bool any = false;
        for (int j = 0; j < 3; ++j) { P3 p = pos(f->tris[k + j]); if (!sticks(p)) continue; Key q = keyOf(p); up.insert({q, q}); if (any) up[root(q)] = root(a); else a = q, any = true; }
      }
      if (up.empty()) { OWNEARS_LOG("nothing sticks out"); return nullptr; }
      std::map<Key, int> size; for (auto& q : up) ++size[root(q.first)];
      Key ear = size.begin()->first; for (auto& q : size) if (q.second > size[ear]) ear = q.first;
      for (uint32_t s : own) {
        int keep = u16(s, 8), from = keep, to = keep + u16(s, 0xA);
        for (int k = from; k + 2 < to; k += 3) {
          bool mine = false; for (int j = 0; j < 3; ++j) { P3 p = pos(f->tris[k + j]); if (sticks(p) && root(keyOf(p)) == ear) mine = true; }
          uint16_t t[3] = {f->tris[k], f->tris[k + 1], f->tris[k + 2]};
          if (mine) earTris[s].insert(earTris[s].end(), t, t + 3), ++f->ears; else for (uint16_t i : t) f->tris[keep++] = i;
        }
        u16(s, 0xA) = (uint16_t)(keep - from);
      }
    }
    // triangles wedged into the ear, with two sides on it, are the inside of its base
    for (int round = 0; round < 2; ++round) {
      std::map<std::pair<Key, Key>, int> side; for (uint32_t s : own) for (size_t k = 0; k + 2 < earTris[s].size(); k += 3) for (int j = 0; j < 3; ++j) side[{keyOf(pos(earTris[s][k + j])), keyOf(pos(earTris[s][k + (j + 1) % 3]))}] = 1;
      for (uint32_t s : own) {
        int keep = u16(s, 8), from = keep, to = keep + u16(s, 0xA);
        for (int k = from; k + 2 < to; k += 3) {
          uint16_t t[3] = {f->tris[k], f->tris[k + 1], f->tris[k + 2]}; int on = 0; for (int j = 0; j < 3; ++j) on += side.count({keyOf(pos(t[(j + 1) % 3])), keyOf(pos(t[j]))});
          if (on >= 2) earTris[s].insert(earTris[s].end(), t, t + 3), ++f->ears; else for (uint16_t i : t) f->tris[keep++] = i;
        }
        u16(s, 0xA) = (uint16_t)(keep - from);
      }
    }
    if (f->ears - before < 8 || f->ears - before > 1200) { OWNEARS_LOG("%d ear triangles", f->ears); return nullptr; }
  }
  // Earrings: small loose bits of the body beside the head go with the ears.
  if (has702) {
    std::map<Key, Key> up; auto root = [&](Key k) { while (up[k] != k) k = up[k]; return k; }; std::map<Key, std::pair<float, int>> bit;
    auto each = [&](auto use) { for (uint32_t s = 0; s < ns; ++s) if (u16(s, 0) == 0) for (int k = u16(s, 8); k + 2 < u16(s, 8) + u16(s, 0xA); k += 3) use(k); };
    each([&](int k) { Key a = keyOf(pos(f->tris[k])); for (int j = 0; j < 3; ++j) { Key q = keyOf(pos(f->tris[k + j])); up.insert({q, q}); up[root(q)] = root(a); } });
    each([&](int k) { auto e = bit.insert({root(keyOf(pos(f->tris[k]))), {9.f, 0}}).first; ++e->second.second; for (int j = 0; j < 3; ++j) { P3 p = pos(f->tris[k + j]); e->second.first = std::min(e->second.first, p.z > head.middle.z - 3 * r && p.z < head.middle.z + r ? std::fabs(p.y) : 0.f); } });
    for (uint32_t s = 0; s < ns; ++s) if (u16(s, 0) == 0) {
      int keep = u16(s, 8), from = keep, to = keep + u16(s, 0xA);
      for (int k = from; k + 2 < to; k += 3) { auto e = bit[root(keyOf(pos(f->tris[k])))]; uint16_t t[3] = {f->tris[k], f->tris[k + 1], f->tris[k + 2]}; bool ring = e.first > 1.1f * r && e.second < 60; if (rings) { float far_ = 0, low = 1e9f; for (uint16_t i : t) { P3 p = pos(i); far_ = std::max(far_, std::fabs(p.y)); low = std::min(low, p.z); } ring |= far_ > 1.2f * r && low > head.middle.z - 2 * r; } if (ring) earTris[s].insert(earTris[s].end(), t, t + 3), ++f->ears; else for (uint16_t i : t) f->tris[keep++] = i; }
      u16(s, 0xA) = (uint16_t)(keep - from);
    }
  }
  // Bones are numbered per piece, as places in its part of the model's bone list. A point borrowed from another piece needs new numbers.
  const uint16_t* bones = reinterpret_cast<const uint16_t*>(base + at<uint32_t>(h + 0x90)); const uint32_t nb = at<uint32_t>(h + 0x8C);
  auto boneProps = [&](uint32_t i, uint32_t s) {
    const uint8_t* v = &f->verts[f->list[i] * 0x30u]; uint32_t p = f->props[i]; uint8_t* q = reinterpret_cast<uint8_t*>(&p); uint32_t from = u16(s, 0xE), n = u16(s, 0xC);
    if (from + n > nb) return p;
    for (int j = 0; j < 4; ++j) if (v[0xC + j]) { uint32_t k = 0; while (k < n && bones[from + k] != v[0x10 + j]) ++k; if (k < n) q[j] = (uint8_t)k; else { OWNEARS_LOG("bone %d is not in piece %d", v[0x10 + j], (int)s); q[j] = q[0]; } }
    return p;
  };
  struct Piece { uint32_t from; std::vector<uint16_t> list, tris; std::vector<uint32_t> props; };
  std::vector<Piece> caps;
  for (auto& own : heads) { size_t capsBefore = caps.size();
  // The rim: edges that the ears share with the rest of the body, in the ears' direction.
  typedef std::pair<Key, Key> Edge; std::map<Edge, std::array<uint32_t, 3>> body;   // -> list index of both ends, piece
  auto edges = [&](const uint16_t* t, size_t n, auto use) { for (size_t k = 0; k + 2 < n; k += 3) for (int j = 0; j < 3; ++j) { uint16_t a = t[k + j], b = t[k + (j + 1) % 3]; Key ka = keyOf(pos(a)), kb = keyOf(pos(b)); if (ka != kb) use(ka, kb, a, b); } };
  for (uint32_t s : own) edges(&f->tris[u16(s, 8)], u16(s, 0xA), [&](Key a, Key b, uint16_t i, uint16_t j) { body[{a, b}] = {i, j, s}; });
  // Next to the ear the skin may belong to the sideburns (pieces 1xx to 3xx), of which one kind always shows.
  std::map<Edge, std::array<uint32_t, 3>> burns;
  if (has702 && !own.empty()) for (uint32_t s = 0; s < ns; ++s) if (int id = u16(s, 0); id > 100 && id < 400) edges(&f->tris[u16(s, 8)], u16(s, 0xA), [&](Key a, Key b, uint16_t i, uint16_t j) { burns.insert({{a, b}, {i, j, ns}}); });
  std::multimap<Key, std::pair<Key, std::array<uint32_t, 3>>> next; std::map<Edge, bool> seen;
  auto rim = [&](Key a, Key b, uint16_t, uint16_t) { auto e = body.find({b, a}); if (e == body.end()) { e = burns.find({b, a}); if (e == burns.end()) return; } if (seen.insert({{a, b}, true}).second) next.insert({a, {b, {e->second[1], e->second[0], e->second[2]}}}); };
  for (uint32_t s = 0; s < ns; ++s) if (u16(s, 0) == 702) edges(&f->tris[u16(s, 8)], u16(s, 0xA), rim);
  for (uint32_t s : own) { if (!earTris[s].empty()) edges(earTris[s].data(), earTris[s].size(), rim); }
  std::map<Key, bool> notched;
  while (!next.empty()) {
    // begin where nothing leads to, if there is such a place: the original mesh has seams, and there the rim is a chain
    Key k = next.begin()->first; for (auto& n : next) { bool led = false; for (auto& q : next) led |= q.second.first == n.first; if (!led) { k = n.first; break; } }
    std::vector<std::pair<Key, std::array<uint32_t, 3>>> path; std::vector<uint32_t> loop; uint32_t piece = ns;
    for (auto n = next.find(k); n != next.end(); n = next.find(k)) {
      path.push_back({k, n->second.second}); k = n->second.first; next.erase(n); size_t i = 0; while (i < path.size() && path[i].first != k) ++i;
      if (i == path.size()) continue;
      for (size_t j = i; j < path.size(); ++j) loop.push_back(path[j].second[0]), piece = std::min(piece, path[j].second[2]);   // back where we were: a hole
      for (size_t j = 0; j < i; ++j) next.insert({path[j].first, {path[j + 1].first, path[j].second}});         // the way there is for the next one
      break;
    }
    if (loop.empty() && path.size() > 1) { for (auto& q : path) loop.push_back(q.second[0]); loop.push_back(path.back().second[1]); for (auto& q : path) piece = std::min(piece, q.second[2]);
      // the ear also covered the notch between the skull's own open edges beside the chain: close that as one more hole
      auto open = [&](const Edge& q) { return !body.count({q.second, q.first}) && !seen.count({q.second, q.first}); };
      auto along = [&](uint32_t i, bool on, uint32_t& to) { Key k = keyOf(pos(i)); for (auto& q : body) if ((on ? q.first.first : q.first.second) == k && open(q.first)) { to = q.second[on]; return true; } return false; };
      auto faces = [&](uint32_t i, uint32_t j, uint32_t k) {      // small, and looking away from the head
        P3 a = pos(i), b = pos(j), c = pos(k); float dx = a.x - c.x, dy = a.y - c.y, dz = a.z - c.z;
        return ((b.z - a.z) * (c.x - a.x) - (b.x - a.x) * (c.z - a.z)) * a.y > 0 && dx * dx + dy * dy + dz * dz < .81f * r * r;
      };
      for (uint32_t end : {loop[0], loop.back()}) {
        uint32_t before, after, more; if (notched[keyOf(pos(end))] || !along(end, false, before) || !along(end, true, after) || !faces(after, end, before)) continue;
        notched[keyOf(pos(end))] = true; std::vector<uint32_t> way{before, end, after};
        for (int step = 0; step < 2; ++step) {
          if (along(way.back(), true, more) && faces(more, way.back(), way[0])) way.push_back(more);
          else if (along(way[0], false, more) && faces(way.back(), way[0], more)) way.insert(way.begin(), more); else break;
        }
        for (size_t i = way.size() - 1; i; --i) next.insert({keyOf(pos(way[i])), {keyOf(pos(way[i - 1])), {way[i], way[i - 1], piece}}});
      }
    }
    // closed below the ear already?
    bool shut = true; for (size_t i = 0; i < loop.size(); ++i) { Key a = keyOf(pos(loop[i])), b = keyOf(pos(loop[(i + 1) % loop.size()])); if (!body.count({a, b})) shut = false; }
    if (shut || piece >= ns) continue;       // the cap takes its material from the body
    if (loop.size() < 3) { OWNEARS_LOG("open rim of %d", (int)path.size()); continue; }
    Piece c; c.from = piece; int n = (int)loop.size(); std::vector<P3> p; for (uint32_t i : loop) p.push_back(pos(i));
    std::vector<uint32_t> index;
    // one flat colour, as the ear is painted on the skin between these points: that of the one lowest and furthest back, on the neck, where no beard is painted
    int skin_ = 0; for (int i = 1; i < n; ++i) if (p[i].z + p[i].x < p[skin_].z + p[skin_].x) skin_ = i;
    for (int i = 0; i < n; ++i) {
      uint8_t v[0x30]; memcpy(v, &f->verts[f->list[loop[i]] * 0x30u], 0x30); memcpy(v + 0x20, &f->verts[f->list[loop[skin_]] * 0x30u + 0x20], 8);
      c.list.push_back((uint16_t)(f->verts.size() / 0x30)); f->verts.insert(f->verts.end(), v, v + 0x30); c.props.push_back(boneProps(loop[i], piece)); index.push_back(i);
    }
    // cut corners off, the flattest-looking first, seen from the side
    float turn = 0; for (int i = 0; i < n; ++i) turn += p[i].x * p[(i + 1) % n].z - p[(i + 1) % n].x * p[i].z;
    auto area = [&](int a, int b, int d) { return ((p[b].x - p[a].x) * (p[d].z - p[a].z) - (p[d].x - p[a].x) * (p[b].z - p[a].z)) * (turn < 0 ? -1 : 1); };
    while (index.size() >= 3) {
      int best = -1, m = (int)index.size(); float score = -1e9f;
      for (int i = 0; i < m; ++i) {
        int a = index[(i + m - 1) % m], b = index[i], d = index[(i + 1) % m]; float s = area(a, b, d); bool clear = s > 0;
        for (int q : index) if (clear && q != a && q != b && q != d && area(a, b, q) > 0 && area(b, d, q) > 0 && area(d, a, q) > 0) clear = false;
        float dx = p[a].x - p[d].x, dy = p[a].y - p[d].y, dz = p[a].z - p[d].z, v = (clear ? 0 : -100.f) - std::sqrt(dx * dx + dy * dy + dz * dz); if (v > score) score = v, best = i;
      }
      c.tris.insert(c.tris.end(), {(uint16_t)index[(best + m - 1) % m], (uint16_t)index[best], (uint16_t)index[(best + 1) % m]}); index.erase(index.begin() + best); ++f->cap;
    }
    caps.push_back(std::move(c));
  }
  if (!has702 && caps.size() - capsBefore == 1) { OWNEARS_LOG("%d ear triangles, one hole", f->ears); return nullptr; }    // the ears did not come off cleanly
  }
  if (caps.empty() && !f->ears) return nullptr;
  // Earrings are often a choice of their own, like beards (pieces 1xx to 3xx): small loose bits close to an ear go with it.
  {
    std::vector<P3> at_ear; auto sample = [&](const uint16_t* t, size_t n) {
      for (size_t k = 0; k + 2 < n; k += 3) { P3 a = pos(t[k]), b = pos(t[k + 1]), c = pos(t[k + 2]); for (int i = 0; i < 5; ++i) for (int j = 0; i + j < 5; ++j) { float u = i / 4.f, v = j / 4.f, w = 1 - u - v; at_ear.push_back({a.x * w + b.x * u + c.x * v, a.y * w + b.y * u + c.y * v, a.z * w + b.z * u + c.z * v}); } }
    };
    for (uint32_t s = 0; s < ns; ++s) { if (u16(s, 0) == 702) sample(&f->tris[u16(s, 8)], u16(s, 0xA)); if (!earTris[s].empty()) sample(earTris[s].data(), earTris[s].size()); }
    for (uint32_t s = 0; s < ns; ++s) if (int id = u16(s, 0); id > 100 && id < 400) {
      std::map<Key, Key> up; auto root = [&](Key k) { while (up[k] != k) k = up[k]; return k; };
      struct Bit { int n = 0; float lo[3] = {9, 9, 9}, hi[3] = {-9, -9, -9}, near2 = 1e9f; }; std::map<Key, Bit> bits; int keep = u16(s, 8), from = keep, to = keep + u16(s, 0xA);
      for (int k = from; k + 2 < to; k += 3) { Key a = keyOf(pos(f->tris[k])); for (int j = 0; j < 3; ++j) { Key q = keyOf(pos(f->tris[k + j])); up.insert({q, q}); up[root(q)] = root(a); } }
      for (int k = from; k + 2 < to; k += 3) { Bit& b = bits[root(keyOf(pos(f->tris[k])))]; ++b.n; for (int j = 0; j < 3; ++j) { P3 p = pos(f->tris[k + j]); float v[3] = {p.x, p.y, p.z}; for (int q = 0; q < 3; ++q) b.lo[q] = std::min(b.lo[q], v[q]), b.hi[q] = std::max(b.hi[q], v[q]); } }
      auto small_ = [&](const Bit& b) { return b.n >= 8 && b.n <= 60 && (b.lo[1] > .6f * r || b.hi[1] < -.6f * r) && b.hi[0] - b.lo[0] < 1.2f * r && b.hi[2] - b.lo[2] < 1.2f * r && b.lo[2] > head.middle.z - 3 * r; };
      for (int k = from; k + 2 < to; k += 3) { Bit& b = bits[root(keyOf(pos(f->tris[k])))]; if (small_(b)) for (int j = 0; j < 3; ++j) { P3 p = pos(f->tris[k + j]); for (const P3& e : at_ear) b.near2 = std::min(b.near2, (e.x - p.x) * (e.x - p.x) + (e.y - p.y) * (e.y - p.y) + (e.z - p.z) * (e.z - p.z)); } }
      for (int k = from; k + 2 < to; k += 3) { const Bit& b = bits[root(keyOf(pos(f->tris[k])))]; uint16_t t[3] = {f->tris[k], f->tris[k + 1], f->tris[k + 2]}; if (small_(b) && b.near2 < .16f * r * r) earTris[s].insert(earTris[s].end(), t, t + 3), ++f->ears; else for (uint16_t i : t) f->tris[keep++] = i; }
      u16(s, 0xA) = (uint16_t)(keep - from);
    }
  }

  auto add = [&](int id, uint32_t from, const std::vector<uint16_t>& list, const std::vector<uint32_t>& props, const std::vector<uint16_t>& tris) {
    size_t s = f->subs.size() / 0x20, v0 = f->list.size(), t0 = f->tris.size(); if (v0 + list.size() > 65535 || t0 + tris.size() > 65535) return false;
    std::vector<uint8_t> row(f->subs.begin() + from * 0x20, f->subs.begin() + from * 0x20 + 0x20); auto w = reinterpret_cast<uint16_t*>(row.data());
    w[0] = (uint16_t)id; w[2] = (uint16_t)v0; w[3] = (uint16_t)list.size(); w[4] = (uint16_t)t0; w[5] = (uint16_t)tris.size(); f->subs.insert(f->subs.end(), row.begin(), row.end());
    f->list.insert(f->list.end(), list.begin(), list.end()); f->props.insert(f->props.end(), props.begin(), props.end()); for (uint16_t t : tris) f->tris.push_back((uint16_t)(v0 + t));
    size_t units = nu * 0x18; for (size_t u = 0; u < units; u += 0x18) if (*reinterpret_cast<uint16_t*>(&f->units[u + 4]) == from) { std::vector<uint8_t> x(f->units.begin() + u, f->units.begin() + u + 0x18); *reinterpret_cast<uint16_t*>(&x[4]) = (uint16_t)s; f->units.insert(f->units.end(), x.begin(), x.end()); }
    return true;
  };
  for (uint32_t s = 0; s < ns; ++s) if (!earTris[s].empty()) {
    std::map<uint16_t, uint16_t> to; std::vector<uint16_t> list, tris; std::vector<uint32_t> props;
    for (uint16_t i : earTris[s]) { auto t = to.insert({i, (uint16_t)list.size()}); if (t.second) list.push_back(f->list[i]), props.push_back(f->props[i]); tris.push_back(t.first->second); }
    f->own.push_back({(int)(f->subs.size() / 0x20), (int)s}); if (!add(u16(s, 0), s, list, props, tris)) return nullptr;
  }
  for (const Piece& c : caps) if (f->caps.push_back({(int)(f->subs.size() / 0x20), (int)c.from}); !add(701, c.from, c.list, c.props, c.tris)) return nullptr;
  // The hole under a tail of its own: the edges that tail shares with the body. Seen from behind, it keeps the body's own paint.
  if (std::vector<int> tail = body::ownTail(h, skin, base); !tail.empty()) {
    auto isTail = [&](int s) { return std::find(tail.begin(), tail.end(), s) != tail.end(); };
    std::map<std::pair<Key, Key>, std::pair<uint32_t, uint32_t>> around;   // edge of the body -> list index of its end, piece
    std::map<Key, std::pair<Key, std::pair<uint32_t, uint32_t>>> rim;
    auto each = [&](uint32_t s, auto use) { for (int k = u16(s, 8); k + 2 < u16(s, 8) + u16(s, 0xA); k += 3) for (int j = 0; j < 3; ++j) { uint16_t a = f->tris[k + j], b = f->tris[k + (j + 1) % 3]; Key ka = keyOf(pos(a)), kb = keyOf(pos(b)); if (ka != kb) use(ka, kb, b); } };
    for (int bare = 1; bare >= 0; --bare) for (uint32_t s = 0; s < ns; ++s) if (int id = u16(s, 0); !isTail(s) && (bare ? id == 0 : id == 1301 || id == 1801)) each(s, [&](Key a, Key b, uint16_t i) { around.insert({{a, b}, {i, s}}); });
    for (int s : tail) each(s, [&](Key a, Key b, uint16_t) { auto e = around.find({b, a}); if (e != around.end()) rim.insert({a, {b, e->second}}); });
    std::vector<uint32_t> loop, index; uint32_t piece = ns;
    if (!rim.empty()) { Key first = rim.begin()->first, k = first; do { auto n = rim.find(k); if (n == rim.end() || loop.size() > 64) { loop.clear(); break; } loop.push_back(n->second.second.first); piece = std::min(piece, n->second.second.second); k = n->second.first; } while (k != first); }
    if (int n = (int)loop.size(); n >= 3) {
      std::vector<uint16_t> list, tris; std::vector<uint32_t> props; std::vector<P3> p;
      for (int i = 0; i < n; ++i) { uint8_t v[0x30]; memcpy(v, &f->verts[f->list[loop[i]] * 0x30u], 0x30); p.push_back(pos(loop[i])); props.push_back(boneProps(loop[i], piece)); list.push_back((uint16_t)(f->verts.size() / 0x30)); f->verts.insert(f->verts.end(), v, v + 0x30); index.push_back(i); }
      float turn = 0; for (int i = 0; i < n; ++i) turn += p[i].y * p[(i + 1) % n].z - p[(i + 1) % n].y * p[i].z;
      auto area = [&](int a, int b, int d) { return ((p[b].y - p[a].y) * (p[d].z - p[a].z) - (p[d].y - p[a].y) * (p[b].z - p[a].z)) * (turn < 0 ? -1 : 1); };
      while (index.size() >= 3) {      // corners off, the shortest cut first
        int best = 0, m = (int)index.size(); float score = 1e9f;
        for (int i = 0; i < m; ++i) { int a = index[(i + m - 1) % m], b = index[i], d = index[(i + 1) % m]; float y = p[a].y - p[d].y, z = p[a].z - p[d].z, v = y * y + z * z + (area(a, b, d) > 0 ? 0 : 100.f); if (v < score) score = v, best = i; }
        tris.insert(tris.end(), {(uint16_t)index[(best + m - 1) % m], (uint16_t)index[best], (uint16_t)index[(best + 1) % m]}); index.erase(index.begin() + best);
      }
      if (!add(0, piece, list, props, tris)) return nullptr; f->patch = (int)tris.size() / 3;
    }
  }
  if (f->verts.size() / 0x30 > 65535) return nullptr;
  return f;
}

// Points an unpacked model at the new lists. The original ones stay where they are, in the file's own memory.
inline void use(uintptr_t h, Fix& f) {
  uintptr_t skin = at<uint32_t>(h + 0x50); auto set = [](uintptr_t p, size_t n, const void* d) { *reinterpret_cast<uint32_t*>(p) = (uint32_t)n; *reinterpret_cast<uint32_t*>(p + 4) = (uint32_t)reinterpret_cast<uintptr_t>(d); };
  set(h + 0x44, f.verts.size() / 0x30, f.verts.data()); set(skin, f.list.size(), f.list.data()); set(skin + 8, f.tris.size(), f.tris.data()); set(skin + 0x10, f.props.size(), f.props.data());
  set(skin + 0x18, f.subs.size() / 0x20, f.subs.data()); set(skin + 0x20, f.units.size() / 0x18, f.units.data());
}
}  // namespace ownears
