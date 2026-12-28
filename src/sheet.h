// Bodies on a sheet larger than the client's 256 x 256. Included by OwOTails.cpp after cata.h; copy() is also built by dev/tests/sheet.cpp.
// The client puts skin, face, underwear and gear of a body together on one picture, always 256 x 256. For a worgen whose fur was drawn larger (skins.h) that picture is
// made 512 or 1024 wide: while such a body is put together, the client's sizes, its table of places and its room to work in are ours, and pieces that are smaller than their
// place are enlarged, smooth between the pixels. Everybody else stays as they are. 512 is the most the client can do; 1024 needs the higher limit of VanillaHelpers.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>
namespace sheet {
struct At { int x, y; };
struct Piece { uint32_t w, h, format, levels, one, alpha; };      // as the client describes a picture: alpha 0 none, 1 there or not, else also half seen
inline int log2of(uint32_t v) { int n = 0; while (v > 1) v >>= 1, ++n; return n; }
// One piece onto the sheet, in all its sizes. px: 16-bit colours of each size, with two bits of alpha for each pixel after them. at, from, size: in pixels of the sheet
inline void copy(const uint16_t* const* px, const Piece& p, uint16_t* const* to, int sheet, int levels, At at, At from, At size) {
  if (!p.w || !p.h || !p.levels || size.x < 1 || size.y < 1) return;
  const int k0 = log2of(p.w == p.h ? sheet : size.x) - log2of(p.w);      // a whole skin is square, a piece never is. How often it has to be doubled
  static const int seen[4] = {0, 85, 170, 255}; auto alphaOf = [&](const uint8_t* a, int i) { const int v = a[i >> 2] >> (i & 3) * 2 & 3; return p.alpha == 1 ? v ? 255 : 0 : seen[v]; };
  auto mix = [](uint16_t under, int r, int g, int b, int a) { const int R = under >> 11, G = under >> 5 & 63, B = under & 31; return (uint16_t)((R * (255 - a) + r * a + 127) / 255 << 11 | (G * (255 - a) + g * a + 127) / 255 << 5 | (B * (255 - a) + b * a + 127) / 255); };
  for (int m = 0; m < levels; ++m) {
    const int W = std::max(1, sheet >> m), x0 = at.x >> m, y0 = at.y >> m, fx = from.x >> m, fy = from.y >> m, w = std::min(std::max(1, size.x >> m), W - x0), h = std::min(std::max(1, size.y >> m), W - y0), k = std::min(m - k0, (int)p.levels - 1);
    if (k >= 0) {
      const int sw = std::max(1, (int)p.w >> k), sh = std::max(1, (int)p.h >> k); const uint16_t* s = px[k]; const uint8_t* a = reinterpret_cast<const uint8_t*>(s + (size_t)sw * sh); if (!s || fx >= sw) continue;
      for (int y = 0; y < h && fy + y < sh; ++y) {
        const uint16_t* q = s + (size_t)(fy + y) * sw + fx; uint16_t* o = to[m] + (size_t)(y0 + y) * W + x0; const int n = std::min(w, sw - fx); if (!p.alpha) { memcpy(o, q, n * 2); continue; }
        for (int x = 0, i = (fy + y) * sw + fx; x < n; ++x, ++i) if (const int v = alphaOf(a, i)) o[x] = v == 255 ? q[x] : mix(o[x], q[x] >> 11, q[x] >> 5 & 63, q[x] & 31, v);
      }
      continue;
    }
    const int f = 1 << -k, sw = p.w, sh = p.h, one = f * 2, part = one * one; const uint16_t* s = px[0]; const uint8_t* a = reinterpret_cast<const uint8_t*>(s + (size_t)sw * sh); if (!s) continue;      // in halves of a pixel of the sheet
    for (int y = 0; y < h; ++y) {
      const int v = (fy + y) * 2 + 1 - f + one, r = v / one - 1, vy = v % one, r0 = std::clamp(r, 0, sh - 1), r1 = std::clamp(r + 1, 0, sh - 1); uint16_t* o = to[m] + (size_t)(y0 + y) * W + x0; if (fy + y >= sh * f) break;
      for (int x = 0; x < w && fx + x < sw * f; ++x) {
        const int u = (fx + x) * 2 + 1 - f + one, c = u / one - 1, vx = u % one, c0 = std::clamp(c, 0, sw - 1), c1 = std::clamp(c + 1, 0, sw - 1), i[4] = {r0 * sw + c0, r0 * sw + c1, r1 * sw + c0, r1 * sw + c1}; int g[4] = {(one - vx) * (one - vy), vx * (one - vy), (one - vx) * vy, vx * vy}, all = part, show = 255;
        if (p.alpha) {
          int sum = 0, full = 0; for (int j = 0; j < 4; ++j) { const int t = alphaOf(a, i[j]); full += t == 255; g[j] *= t; sum += g[j]; } if (!sum) continue;      // the colour of what isn't seen doesn't count
          if (full < 4) show = (sum + part / 2) / part; all = sum;
        }
        int R = all / 2, G = R, B = R; for (int j = 0; j < 4; ++j) { const int q = s[i[j]]; R += (q >> 11) * g[j]; G += (q >> 5 & 63) * g[j]; B += (q & 31) * g[j]; } R /= all; G /= all; B /= all;
        o[x] = show == 255 ? (uint16_t)(R << 11 | G << 5 | B) : mix(o[x], R, G, B, show);
      }
    }
  }
}

#ifndef OWO_SHEET_TEST
constexpr uintptr_t kPaste = 0x477860, kBlit = 0x477460, kFill = 0x477A70, kPlaces = 0xB42450, kRoom = 0xB422D8, kSizes[2] = {0x477930, 0x477935}, kEnds[2] = {0x477A10, 0x477A15}, kLimit = 0x4484C7, kSheetOf = 0x184;
const auto pGx = reinterpret_cast<uintptr_t(__fastcall*)(uintptr_t texture, int, void*)>(0x44ACF0);
typedef bool(__fastcall* PasteFn)(uintptr_t component, void*, int); typedef void(__fastcall* BlitFn)(uintptr_t component, void*, const uint16_t* const* px, int alpha, const At* at, const At* from, const At* size, const Piece* p);
typedef void(__fastcall* FillFn)(int what, int width, int height, int, int level, uintptr_t component, uint32_t* row, const void** bits);
PasteFn oPaste = nullptr; BlitFn oBlit = nullptr; FillFn oFill = nullptr;
bool ready = false; int g_size = 1, now = 1;            // what the player wants, and what the client is set to: 1, 2 or 4 times 256
uint32_t places[40]; uintptr_t room = 0; uint16_t* rooms[3][12] = {};
int most() { return !ready ? 1 : rd<uint32_t>(kLimit) > 0x400 ? 4 : 2; }
bool open(int s) {                                       // a room of ours for that size, kept
  uint16_t** r = rooms[s / 2]; if (r[0]) return true; const int n = 256 * s; size_t all = 0; for (int w = n; w; w /= 2) all += (size_t)w * w;
  uint16_t* p = static_cast<uint16_t*>(malloc(all * 2)); if (!p) return false; memset(p, 0, all * 2); uint16_t* last = p; int m = 0; for (int w = n; w; w /= 2) last = p, r[m++] = p, p += (size_t)w * w; while (m < 12) r[m++] = last; return true;
}
void set(int s) {
  if (s == now) return; now = s; if (s == 1) memcpy(reinterpret_cast<void*>(kPlaces), places, sizeof places), *reinterpret_cast<uintptr_t*>(kRoom) = room;
  else { for (int i = 0; i < 40; ++i) reinterpret_cast<uint32_t*>(kPlaces)[i] = places[i] * s; *reinterpret_cast<uintptr_t*>(kRoom) = reinterpret_cast<uintptr_t>(rooms[s / 2]); }
  for (uintptr_t a : kSizes) *reinterpret_cast<uint32_t*>(a) = 256 * s; for (uintptr_t a : kEnds) *reinterpret_cast<uint32_t*>(a) = 256 * s - 1;
}
struct Set { int was; explicit Set(int s) : was(now) { if (s != now && now == 1) memcpy(places, reinterpret_cast<const void*>(kPlaces), sizeof places), room = rd<uintptr_t>(kRoom); if (s == 1 || open(s)) set(s); } ~Set() { set(was); } Set(const Set&) = delete; };
int known(int width) { return width == 512 ? 2 : width == 1024 ? 4 : 1; }
int wanted(uintptr_t component) {                        // for a body that has no sheet yet
  const int sex = rd<uint32_t>(component + 0x1C) ? 1 : 0, slot = (int)rd<uint32_t>(component + 0x24) - cata::kFurs[sex]; if (rd<uint32_t>(component + 0x18) != cata::kRace || slot < 0 || slot >= cata::kSlots) return 1;
  return std::min(cata::slots[sex][slot].size, most());
}
bool __fastcall hkPaste(uintptr_t component, void*, int wait) {
  const uintptr_t tex = rd<uintptr_t>(component + kSheetOf); int s = tex ? 1 : wanted(component); if (tex && rd<uint32_t>(component + 0x18) == cata::kRace) if (uintptr_t gx = pGx(tex, 1, nullptr)) s = known(rd<int>(gx + 0x24));
  Set to(s); return oPaste(component, nullptr, wait);
}
void __fastcall hkBlit(uintptr_t component, void*, const uint16_t* const* px, int alpha, const At* at, const At* from, const At* size, const Piece* p) {
  if (now == 1) return oBlit(component, nullptr, px, alpha, at, from, size, p);
  Piece q = *p; q.alpha = alpha; copy(px, q, rooms[now / 2], 256 * now, 9 + now / 2, *at, *from, *size);
}
void __fastcall hkFill(int what, int width, int height, int x, int level, uintptr_t component, uint32_t* row, const void** bits) {      // the client asks for the picture: also long after it was made, when the graphics card lost it
  Set to(known(what == 0 ? width : what == 1 ? width << level : 256 * now)); oFill(what, width, height, x, level, component, row, bits);
}
bool usable() {                                         // sizes as we know them: VanillaHelpers can make all sheets larger, and then they stay as that has them
  if (rd<uint32_t>(kSizes[0]) != 256 || rd<uint32_t>(kSizes[1]) != 256 || rd<uint32_t>(kEnds[0]) != 255 || rd<uint32_t>(kEnds[1]) != 255) return false;
  DWORD was; return VirtualProtect(reinterpret_cast<void*>(kSizes[0]), 0xE9, PAGE_EXECUTE_READWRITE, &was) != 0;
}
#endif
}  // namespace sheet
