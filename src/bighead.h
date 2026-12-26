#pragma once
// A second head for the newer worgen: the triangles that carry the face, once more, with a layout of their own over a picture of their own (512 x 512 instead of
// the 128 x 96 the face gets on the body picture). Made while the model is being loaded, in memory only, like ownears.h. Nobody looks different until the DLL
// switches it on: its piece has a number the client always hides (599, with the boots), and the usual head becomes a piece of its own that can be hidden instead.
#include "ownears.h"

namespace bighead {
using body::at;
constexpr int kTexture = 19, kPiece = 599;      // a kind of texture nothing else has: the client looks them up by number when one is set
struct Head { ownears::Fix fix; std::vector<uint8_t> textures; std::vector<uint16_t> lookup; std::vector<int> usual, sharp, crown; int view = 0, texture = -1, count = 0; };

// The list of pieces the client will take: the one for the most bones it can do, and of equals the last (0x71D718).
inline int viewOf(uintptr_t h, uintptr_t base) { const uintptr_t v = base + at<uint32_t>(h + 0x50); int best = 0; uint32_t most = 0; for (uint32_t i = 0, n = at<uint32_t>(h + 0x4C); i < n && i < 8; ++i) if (uint32_t b = at<uint32_t>(v + i * 0x2C + 0x28); b <= 75 && b >= most) most = b, best = (int)i; return best; }
// h: header; everything it points to is at base + offset (base 0 once the client has unpacked it)
inline std::unique_ptr<Head> make(uintptr_t h, uintptr_t base) {
  if (!at<uint32_t>(h + 0x4C)) return nullptr;
  const int view = viewOf(h, base); const uintptr_t skin = base + at<uint32_t>(h + 0x50) + view * 0x2C, hv = base + at<uint32_t>(h + 0x48), ht = base + at<uint32_t>(h + 0x60), hl = base + at<uint32_t>(h + 0x98);
  const uint32_t nv = at<uint32_t>(h + 0x44), nl = at<uint32_t>(skin), nt = at<uint32_t>(skin + 8), np = at<uint32_t>(skin + 0x10), ns = at<uint32_t>(skin + 0x18), nu = at<uint32_t>(skin + 0x20), nx = at<uint32_t>(h + 0x5C), nk = at<uint32_t>(h + 0x94);
  if (!nv || nv > 60000 || nl != np || nl > 60000 || nt > 60000 || !ns || ns > 500 || nu > 2000 || !nx || nx > 40 || !nk || nk > 400) return nullptr;
  auto H = std::make_unique<Head>(); H->view = view; ownears::Fix& f = H->fix;
  auto copy = [&](auto& v, uint32_t at_, size_t bytes) { v.resize(bytes / sizeof v[0]); memcpy(v.data(), reinterpret_cast<const void*>(base + at<uint32_t>(skin + at_)), bytes); };
  f.verts.resize(nv * 0x30); memcpy(f.verts.data(), reinterpret_cast<const void*>(hv), nv * 0x30);
  copy(f.list, 4, nl * 2); copy(f.tris, 0xC, nt * 2); copy(f.props, 0x14, np * 4); copy(f.subs, 0x1C, ns * 0x20); copy(f.units, 0x24, nu * 0x18);
  for (uint16_t i : f.list) if (i >= nv) return nullptr;
  for (uint16_t i : f.tris) if (i >= nl) return nullptr;
  H->textures.resize(nx * 16); memcpy(H->textures.data(), reinterpret_cast<const void*>(ht), nx * 16); H->lookup.resize(nk); memcpy(H->lookup.data(), reinterpret_cast<const void*>(hl), nk * 2);
  auto u16 = [](std::vector<uint8_t>& v, size_t o) -> uint16_t& { return *reinterpret_cast<uint16_t*>(&v[o]); };
  // the pieces that are always there and have the body picture on them: more than one, where the bones were too many for one
  std::vector<std::pair<int, size_t>> from;
  for (size_t u = 0; u < nu * 0x18; u += 0x18) { uint32_t s = u16(f.units, u + 4), k = u16(f.units, u + 0x10); if (s >= ns || k >= nk || H->lookup[k] >= nx) return nullptr; if (u16(f.subs, s * 0x20) == 0 && *reinterpret_cast<uint32_t*>(&H->textures[H->lookup[k] * 16]) == 1) from.push_back({(int)s, u}); }
  // a texture of its own
  std::vector<uint8_t> row(16); row[0] = (uint8_t)kTexture; H->texture = (int)nx; H->textures.insert(H->textures.end(), row.begin(), row.end()); H->lookup.push_back((uint16_t)nx);
  auto uv = [&](uint16_t i) { return reinterpret_cast<float*>(&f.verts[f.list[i] * 0x30u + 0x20]); };
  for (auto [piece, unit] : from) {
    const int first = u16(f.subs, piece * 0x20 + 8), n = u16(f.subs, piece * 0x20 + 0xA); if (first + n > (int)nt || n % 3) return nullptr;
    std::vector<uint16_t> face; int keep = first;
    for (int k = first; k < first + n; k += 3) {
      bool mine = true; const uint16_t t[3] = {f.tris[k], f.tris[k + 1], f.tris[k + 2]}; for (uint16_t i : t) { const float* q = uv(i); mine &= q[0] <= .502f && q[1] >= .6245f; }
      if (mine) face.insert(face.end(), t, t + 3); else for (uint16_t i : t) f.tris[keep++] = i;
    }
    if (face.empty()) continue;
    H->count += (int)face.size() / 3; u16(f.subs, piece * 0x20 + 0xA) = (uint16_t)(keep - first);
    for (int sharp = 0; sharp < 2; ++sharp) {
      std::map<uint16_t, uint16_t> to; std::vector<uint16_t> tris; const size_t v0 = f.list.size(), t0 = f.tris.size(), s = f.subs.size() / 0x20;
      for (uint16_t i : face) {
        auto t = to.insert({i, (uint16_t)to.size()}); tris.push_back((uint16_t)(v0 + t.first->second)); if (!t.second) continue;
        uint16_t v = f.list[i]; const uint32_t p = f.props[i];
        if (sharp) { uint8_t b[0x30]; memcpy(b, &f.verts[v * 0x30u], 0x30); float* q = reinterpret_cast<float*>(b + 0x20); q[0] = std::clamp(q[0] * 2, .001f, .999f); q[1] = std::clamp((q[1] - .625f) / .375f, .001f, .999f); v = (uint16_t)(f.verts.size() / 0x30); f.verts.insert(f.verts.end(), b, b + 0x30); }
        f.list.push_back(v); f.props.push_back(p);
      }
      f.tris.insert(f.tris.end(), tris.begin(), tris.end()); if (f.list.size() > 65535 || f.tris.size() > 65535 || f.verts.size() / 0x30 > 65535) return nullptr;
      std::vector<uint8_t> sub(f.subs.begin() + piece * 0x20, f.subs.begin() + piece * 0x20 + 0x20), x(f.units.begin() + unit, f.units.begin() + unit + 0x18);
      u16(sub, 0) = sharp ? kPiece : 0; u16(sub, 4) = (uint16_t)v0; u16(sub, 6) = (uint16_t)to.size(); u16(sub, 8) = (uint16_t)t0; u16(sub, 0xA) = (uint16_t)tris.size(); f.subs.insert(f.subs.end(), sub.begin(), sub.end());
      u16(x, 4) = (uint16_t)s; u16(x, 6) = (uint16_t)s; if (sharp) u16(x, 0x10) = (uint16_t)(H->lookup.size() - 1); f.units.insert(f.units.end(), x.begin(), x.end());
      (sharp ? H->sharp : H->usual).push_back((int)s);
    }
  }
  // Hair and fur of the head that are always there: a piece of their own too, for when another head takes its place (chimera.h)
  const uint32_t nb = at<uint32_t>(h + 0x34); const uintptr_t hb = base + at<uint32_t>(h + 0x38); std::vector<char> under(nb); for (uint32_t b = 0; b < nb && nb < 1000; ++b) { const int up = at<int16_t>(hb + b * 0x6C + 8); under[b] = at<int32_t>(hb + b * 0x6C) == 6 || (up >= 0 && up < (int)b && under[up]); }
  for (size_t u = 0, n0 = nu * 0x18; u < n0; u += 0x18) {
    const uint32_t s = u16(f.units, u + 4), k = u16(f.units, u + 0x10); if (u16(f.subs, s * 0x20) != 0 || *reinterpret_cast<uint32_t*>(&H->textures[H->lookup[k] * 16]) != 8) continue;
    const int first = u16(f.subs, s * 0x20 + 8), n = u16(f.subs, s * 0x20 + 0xA); if (first + n > (int)nt || n % 3) continue; std::vector<uint16_t> top; int keep = first;
    for (int k = first; k < first + n; k += 3) {
      const uint16_t t[3] = {f.tris[k], f.tris[k + 1], f.tris[k + 2]}; bool mine = false; for (uint16_t i : t) { const uint8_t* v = &f.verts[f.list[i] * 0x30u]; int w = 0; for (int j = 0; j < 4; ++j) if (v[16 + j] < nb && under[v[16 + j]]) w += v[12 + j]; mine |= w >= 204; }
      if (mine) top.insert(top.end(), t, t + 3); else for (uint16_t i : t) f.tris[keep++] = i;
    }
    if (top.empty() || keep == first) { if (!top.empty()) { memcpy(&f.tris[first], top.data(), top.size() * 2); H->crown.push_back((int)s); } continue; }      // all of it: the piece itself
    if (f.tris.size() + top.size() > 65535) return nullptr; u16(f.subs, s * 0x20 + 0xA) = (uint16_t)(keep - first); const size_t t0 = f.tris.size(), at_ = f.subs.size() / 0x20; f.tris.insert(f.tris.end(), top.begin(), top.end());
    std::vector<uint8_t> sub(f.subs.begin() + s * 0x20, f.subs.begin() + s * 0x20 + 0x20), x(f.units.begin() + u, f.units.begin() + u + 0x18); u16(sub, 8) = (uint16_t)t0; u16(sub, 0xA) = (uint16_t)top.size(); f.subs.insert(f.subs.end(), sub.begin(), sub.end());
    u16(x, 4) = (uint16_t)at_; u16(x, 6) = (uint16_t)at_; f.units.insert(f.units.end(), x.begin(), x.end()); H->crown.push_back((int)at_);
  }
  if (H->count < 100) return nullptr;
  return H;
}
// Points an unpacked model at the new lists. They must live as long as the client does.
inline void use(uintptr_t h, Head& H) {
  const uintptr_t skin = at<uint32_t>(h + 0x50) + H.view * 0x2C; ownears::Fix& f = H.fix; auto set = [](uintptr_t p, size_t n, const void* d) { *reinterpret_cast<uint32_t*>(p) = (uint32_t)n; *reinterpret_cast<uint32_t*>(p + 4) = (uint32_t)reinterpret_cast<uintptr_t>(d); };
  set(h + 0x44, f.verts.size() / 0x30, f.verts.data()); set(skin, f.list.size(), f.list.data()); set(skin + 8, f.tris.size(), f.tris.data()); set(skin + 0x10, f.props.size(), f.props.data()); set(skin + 0x18, f.subs.size() / 0x20, f.subs.data()); set(skin + 0x20, f.units.size() / 0x18, f.units.data());
  set(h + 0x5C, H.textures.size() / 16, H.textures.data()); set(h + 0x94, H.lookup.size(), H.lookup.data());
}
}  // namespace bighead
