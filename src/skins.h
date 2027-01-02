#pragma once
// Furs in colours and patterns of the player's own, for the newer worgen body (cata.h). Included by OwOTails.cpp before cata.h; also built by dev/tests/skins.cpp.
// A fur is put together from three layers: the hairs (light and dark, no colour) of the grey fur in the player's own files, a map of ours (skins.bin) that says
// what is belly, marking, paw or accent, and the colours. Eyes, teeth and leather stay as they are. The pictures go to OwOTails\skins and are made on a thread.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#include "look.h"

namespace skins {
inline std::vector<float> blur(const std::vector<float>& a, int w, int h, double r);
#include "makeup.h"
#include "ruff.h"
#include "hairline.h"
constexpr int N = 256, kOwn = 11, kMapped = 12, kPatterns = 15, kColours = 6;      // the order of the patterns: dev/tools/make_skins.py and menu.lua. Only ever add at the end
enum Colour { kFur, kBelly, kMark, kPaw, kMane, kAccent };
constexpr int kLeopard = 7, kBorn = 11, kPainted = 14;  // kBorn to kPainted: the markings of the game's own worgen furs, see soft.h (her other two bodies: dark, and with striped legs); the others (kMapped) are in skins.bin: kOwn of ours, then from kPainted on the ones people made in the OwOTails Painter
inline bool isSoft(int pattern) { return pattern >= kBorn && pattern < kPainted; }
inline int mapOf(int pattern) { return pattern < kOwn ? pattern : pattern >= kPainted && pattern < kPatterns ? pattern - kPainted + kOwn : -1; }      // its place in skins.bin and reach.bin, -1: none      // they have no accents: that colour's place holds the edge and the reach
constexpr bool kLore[kPatterns] = {true, true, true, true, true, true, true, true, true, true, false, true, true, true, true};      // for "Lore-friendly": natural animals count for a worgen
constexpr int kCloths = 8;                              // leather as it is, plain, striped, dotted, checked, hearts, paw prints, edged: T.bottoms in menu.lua
struct Cloth { int kind = 0; uint32_t colour[2] = {}; };
constexpr int kPupils = 5, kGlows = 4;                  // eyes: as they are, round, slit, wide, all one colour: T.pupils in menu.lua; glow: none, faint, soft, bright
struct Eyes { int kind = 0; uint32_t iris = 0, pupil = 0, white = 0; int glow = 0; uint32_t light = 0; bool own() const { return kind > 0; } bool any() const { return kind || glow; } };
constexpr int kUsual = 32;                              // the reach patterns are drawn with
struct Skin { int pattern = -1; uint32_t colour[kColours] = {}; Cloth cloth[2]; Eyes eyes; Paint paint[kPaints]; EarFur ear; bool claws = false; uint32_t claw = 0; int soft = 0, reach = kUsual; int size = 1; bool moved() const { return mapOf(pattern) > 0 && (soft || reach != kUsual); } bool made() const { for (const Paint& p : paint) if (p.kind) return true; return ear.kind > 0 || claws; } bool face() const { return eyes.own() || made(); } };      // pattern -1: the usual fur, only other underwear; cloth: bottoms and top; soft, reach: 0 to 63, of those in skins.bin (the later ones keep theirs in the accent's place)

// "4" and three letters for each colour, six bits for each of red, green and blue; "-" and any colours is the usual fur. Then the same for bottoms and top, with two colours each, if they aren't of leather. Then the eyes: pupil, colours of iris, pupil and white, glow and its colour. Then the paint on the face, a kind and a colour for each of makeup.h, and after them a letter each for how strong it is (without: fully). Then the worgen's own ears: what kind, and the colours of outside, inside and markings. Then the claws: 1 for a colour of their own, and it. Then a letter each for how soft the pattern's edges are and how far it reaches. More letters are from a newer version and ignored.
constexpr char kLetters[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-_";
inline int letter(char c) { const char* p = c ? strchr(kLetters, c) : nullptr; return p ? (int)(p - kLetters) : -1; }
inline bool parse(const std::string& s, Skin& out) {
  Skin r; if (s.size() < 1 + kColours * 3 || s.size() > 160) return false;
  auto colour = [&](size_t at, uint32_t& c) { for (int i = 0; i < 3; ++i) { int v = letter(s[at + i]); if (v < 0) return false; c = c << 8 | (uint32_t)(v << 2 | v >> 4); } return true; };
  r.pattern = s[0] == '-' ? -1 : letter(s[0]); if (s[0] != '-' && (r.pattern < 0 || r.pattern >= kPatterns)) return false;
  for (int i = 0; i < kColours; ++i) if (!colour(1 + i * 3, r.colour[i])) return false;
  for (int k = 0; k < 2; ++k) if (size_t at = 1 + kColours * 3 + k * 7; s.size() >= at + 7) { Cloth& c = r.cloth[k]; c.kind = letter(s[at]); if (c.kind < 0 || !colour(at + 1, c.colour[0]) || !colour(at + 4, c.colour[1])) return false; if (c.kind >= kCloths) c.kind = 1; }      // one we don't know yet: plain
  if (constexpr size_t at = 1 + kColours * 3 + 14; s.size() >= at + 14) {
    Eyes& e = r.eyes; e.kind = letter(s[at]); e.glow = letter(s[at + 10]); if (e.kind < 0 || e.glow < 0 || !colour(at + 1, e.iris) || !colour(at + 4, e.pupil) || !colour(at + 7, e.white) || !colour(at + 11, e.light)) return false;
    if (e.kind >= kPupils) e.kind = 1; e.glow = std::min(e.glow, kGlows - 1);
  }
  for (int k = 0; k < kPaints; ++k) if (size_t at = 47 + k * 4; s.size() >= at + 4) { Paint& p = r.paint[k]; p.kind = letter(s[at]); if (p.kind < 0 || !colour(at + 1, p.colour)) return false; if (p.kind > kPaintKinds[k]) p.kind = 1; }
  if (constexpr size_t at = 47 + kPaints * 4; s.size() >= at + kPaints) for (int k = 0; k < kPaints; ++k) if ((r.paint[k].strength = letter(s[at + k])) < 0) return false;
  if (constexpr size_t at = 47 + kPaints * 5; s.size() >= at + 10) { EarFur& e = r.ear; e.kind = letter(s[at]); if (e.kind < 0) return false; for (int i = 0; i < 3; ++i) if (!colour(at + 1 + i * 3, e.colour[i])) return false; if (e.kind >= kEarKinds) e.kind = 1; }
  if (constexpr size_t at = 57 + kPaints * 5; s.size() >= at + 4) { const int k = letter(s[at]); if (k < 0 || !colour(at + 1, r.claw)) return false; r.claws = k > 0; }
  if (constexpr size_t at = 61 + kPaints * 5; s.size() >= at + 2) if ((r.soft = letter(s[at])) < 0 || (r.reach = letter(s[at + 1])) < 0) return false;
  if (r.pattern < 0 && !r.cloth[0].kind && !r.cloth[1].kind && !r.eyes.any() && !r.made()) return false;
  out = r; return true;
}
// Would these colours be seen on an animal or a worgen of the game? Browns, reds and greys, dark colours and pale ones; nothing neon.
inline bool natural(uint32_t c) {
  double r = (c >> 16 & 255) / 255., g = (c >> 8 & 255) / 255., b = (c & 255) / 255., hi = std::max({r, g, b}), lo = std::min({r, g, b}), d = hi - lo, s = hi > 0 ? d / hi : 0;
  if (hi < .28 || s < .30) return true;
  double h = hi == r ? std::fmod((g - b) / d + 6, 6.) : hi == g ? (b - r) / d + 2 : (r - g) / d + 4; h *= 60;
  return h < 52 ? s < .93 && !(h < 10 && hi > .75) : h > 345 ? hi < .6 : s * hi < .32;
}
inline bool lore(const Skin& s) { if (s.pattern < 0) return true; if (!kLore[s.pattern]) return false; for (int i = 0; i < kColours; ++i) if (!(i == kAccent && isSoft(s.pattern)) && !natural(s.colour[i])) return false; return true; }

// ---- the maps: for each body and pattern 256 x 256 of four times four bits, packed as (value, how often)
struct Maps {
  std::string data; std::map<int, std::vector<uint16_t>> open;
  uint32_t u32(size_t at) const { uint32_t v = 0; memcpy(&v, data.data() + at, 4); return v; }
  bool ok() const { return data.size() > 12 + 4 * (2 * kMapped + 1) && !memcmp(data.data(), "OWOS", 4) && u32(4) == kMapped && u32(8) == N && u32(12 + 8 * kMapped) == data.size(); }
  const std::vector<uint16_t>& of(int sex, int pattern) {
    const int slot = mapOf(pattern), k = sex * kMapped + slot; auto& v = open[slot < 0 ? -1 : k]; if (!v.empty()) return v;
    if (slot < 0) { v.resize(N * N); return v; }
    size_t a = u32(12 + k * 4), b = u32(16 + k * 4); v.reserve(N * N);
    for (; a + 3 <= b && b <= data.size(); a += 3) { uint16_t x; memcpy(&x, &data[a], 2); v.insert(v.end(), (uint8_t)data[a + 2], x); }
    v.resize(N * N); return v;
  }
  // reach.bin: how far each spot is from the edge of a layer, above 0 inside, along the body and in parts of its height
  struct Far { std::vector<float> d; float inner = 0, outer = 0; };      // empty: this layer stays as it is; inner: about half as thick as it is, outer: the room around it
  std::string reach; std::map<int, Far> away;
  bool reaches() const { uint32_t v[3] = {}, end = 0; const size_t at = 12 + 16 * 2 * kMapped; if (reach.size() < at + 4 || memcmp(reach.data(), "OWOR", 4)) return false; memcpy(v, reach.data(), 12); memcpy(&end, &reach[at], 4); return v[1] == kMapped && v[2] == N && end == reach.size(); }
  const Far& far_(int sex, int pattern, int layer) {
    const int slot = mapOf(pattern), k = slot < 0 ? -1 : (sex * kMapped + slot) * 4 + layer; if (auto it = away.find(k); it != away.end()) return it->second; Far& f = away[k]; if (slot < 0 || !reaches()) return f;
    uint32_t a, b; memcpy(&a, &reach[12 + k * 4], 4); memcpy(&b, &reach[16 + k * 4], 4); if (b > reach.size() || a + 8 > b) return f;
    memcpy(&f.inner, &reach[a], 4); memcpy(&f.outer, &reach[a + 4], 4); size_t at = (size_t)(a + 8) * 2; const size_t end = (size_t)b * 2; auto half = [&] { if (at >= end) return 0; const int v = (uint8_t)reach[at / 2] >> at % 2 * 4 & 15; ++at; return v; };
    int v = 0; while (at < end && f.d.size() < N * N) { const int h = half(); if (h == 14) { f.d.insert(f.d.end(), half() + 1, v * .002f); continue; } if (h) v += h - 7; else { v = half() << 4; v = (v | half()) - 128; } f.d.push_back(v * .002f); }
    f.d.resize(N * N, v * .002f); return f;
  }
};

// ---- pictures
struct Pic { int w = 0, h = 0; std::vector<uint8_t> px, alpha; };
inline std::string whole(const std::string& path) {
  FILE* f = nullptr; std::string s; if (fopen_s(&f, path.c_str(), "rb") || !f) return s;
  char b[65536]; while (size_t n = fread(b, 1, sizeof b, f)) s.append(b, n);
  fclose(f); return s;
}
inline bool readPic(const std::string& d, Pic& p) {      // with a palette, as worgen_models.py writes them and as the game has its skins
  uint32_t h[37]; if (d.size() < 1172) return false;
  memcpy(h, d.data(), sizeof h); if (memcmp(d.data(), "BLP2", 4) || h[1] != 1 || (h[2] & 255) != 1 || h[3] > 1024 || h[4] > 1024 || !h[3] || !h[4]) return false;
  size_t n = (size_t)h[3] * h[4], at = h[5]; if (at + n > d.size()) return false;
  p.w = h[3]; p.h = h[4]; p.px.resize(n * 3); if ((h[2] >> 8 & 255) == 8 && at + 2 * n <= d.size()) p.alpha.assign(d.begin() + at + n, d.begin() + at + 2 * n); else if ((h[2] >> 8 & 255) == 1 && at + n + (n + 7) / 8 <= d.size()) { p.alpha.resize(n); for (size_t i = 0; i < n; ++i) p.alpha[i] = (uint8_t)d[at + n + i / 8] >> i % 8 & 1 ? 255 : 0; } const uint8_t *pal = reinterpret_cast<const uint8_t*>(d.data()) + 148, *q = reinterpret_cast<const uint8_t*>(d.data()) + at;
  for (size_t i = 0; i < n; ++i) for (int c = 0; c < 3; ++c) p.px[i * 3 + c] = pal[q[i] * 4 + 2 - c];
  return true;
}
inline bool readBlp(const std::string& path, Pic& p) { return readPic(whole(path), p); }
// 256 colours that suit the picture: boxes of colours are cut in two where they are widest
inline std::string packPalette(const std::vector<uint8_t>& px, int w, int h, std::vector<uint8_t> alpha = {}) {
  struct Cell { uint32_t n = 0, s[3] = {}; }; std::vector<Cell> cell(1 << 18); auto key = [](const uint8_t* p) { return (p[0] >> 2) << 12 | (p[1] >> 2) << 6 | p[2] >> 2; };
  for (int i = 0; i < w * h; ++i) { Cell& c = cell[key(&px[i * 3])]; ++c.n; for (int k = 0; k < 3; ++k) c.s[k] += px[i * 3 + k]; }
  struct Entry { uint32_t cell; uint8_t c[3]; uint32_t n; }; std::vector<Entry> e;
  for (uint32_t i = 0; i < cell.size(); ++i) if (const Cell& c = cell[i]; c.n) e.push_back({i, {(uint8_t)(c.s[0] / c.n), (uint8_t)(c.s[1] / c.n), (uint8_t)(c.s[2] / c.n)}, c.n});
  struct Box { int a, b, axis; double worth; }; std::vector<Box> box;
  auto measure = [&](int a, int b) {
    int lo[3] = {255, 255, 255}, hi[3] = {}; double n = 0; for (int i = a; i < b; ++i) { n += e[i].n; for (int k = 0; k < 3; ++k) lo[k] = std::min<int>(lo[k], e[i].c[k]), hi[k] = std::max<int>(hi[k], e[i].c[k]); }
    int axis = 0; for (int k = 1; k < 3; ++k) if (hi[k] - lo[k] > hi[axis] - lo[axis]) axis = k;
    return Box{a, b, axis, b - a < 2 ? 0 : (hi[axis] - lo[axis]) * std::pow(n, .35)};
  };
  box.push_back(measure(0, (int)e.size()));
  while (box.size() < 256) {
    auto it = std::max_element(box.begin(), box.end(), [](const Box& x, const Box& y) { return x.worth < y.worth; }); if (it->worth <= 0) break;
    Box x = *it; std::sort(e.begin() + x.a, e.begin() + x.b, [&](const Entry& p, const Entry& q) { return p.c[x.axis] < q.c[x.axis]; });
    double all = 0, sum = 0; for (int i = x.a; i < x.b; ++i) all += e[i].n; int cut = x.a + 1; for (int i = x.a; i < x.b - 1; ++i) { sum += e[i].n; cut = i + 1; if (sum * 2 >= all) break; }
    *it = measure(x.a, cut); box.push_back(measure(cut, x.b));
  }
  std::vector<uint8_t> pal(1024); std::vector<int16_t> to(1 << 18, -1);
  for (size_t b = 0; b < box.size(); ++b) { double s[3] = {}, n = 0; for (int i = box[b].a; i < box[b].b; ++i) { n += e[i].n; for (int k = 0; k < 3; ++k) s[k] += (double)e[i].c[k] * e[i].n; to[e[i].cell] = (int16_t)b; } for (int k = 0; k < 3; ++k) pal[b * 4 + 2 - k] = (uint8_t)(n ? s[k] / n + .5 : 0); }
  std::string data; uint32_t head[37] = {}; memcpy(head, "BLP2", 4); head[1] = 1; head[2] = 1 | (alpha.empty() ? 0 : 8) << 8 | 8 << 16 | 1 << 24; head[3] = w; head[4] = h; std::vector<uint8_t> p = px;
  for (int m = 0, W = w, H = h; m < 16; ++m) {
    head[5 + m] = 1172 + (uint32_t)data.size(); head[21 + m] = W * H * (alpha.empty() ? 1 : 2);
    for (int i = 0; i < W * H; ++i) {
      int16_t& t = to[key(&p[i * 3])]; if (t < 0) { int best = 1 << 30; for (size_t b = 0; b < box.size(); ++b) { int d = 0; for (int k = 0; k < 3; ++k) { int v = pal[b * 4 + 2 - k] - p[i * 3 + k]; d += v * v; } if (d < best) best = d, t = (int16_t)b; } }
      data.push_back((char)t);
    }
    data.append(alpha.begin(), alpha.end());
    if (W == 1 && H == 1) break;
    int nw = std::max(1, W / 2), nh = std::max(1, H / 2); std::vector<uint8_t> q(nw * nh * 3);
    for (int y = 0; y < nh; ++y) for (int x = 0; x < nw; ++x) for (int c = 0; c < 3; ++c) { int x2 = std::min(x * 2 + 1, W - 1), y2 = std::min(y * 2 + 1, H - 1); q[(y * nw + x) * 3 + c] = (uint8_t)((p[(y * 2 * W + x * 2) * 3 + c] + p[(y * 2 * W + x2) * 3 + c] + p[(y2 * W + x * 2) * 3 + c] + p[(y2 * W + x2) * 3 + c] + 2) / 4); }
    if (!alpha.empty()) { std::vector<uint8_t> n(nw * nh); for (int y = 0; y < nh; ++y) for (int x = 0; x < nw; ++x) { int x2 = std::min(x * 2 + 1, W - 1), y2 = std::min(y * 2 + 1, H - 1); n[y * nw + x] = (uint8_t)((alpha[y * 2 * W + x * 2] + alpha[y * 2 * W + x2] + alpha[y2 * W + x * 2] + alpha[y2 * W + x2] + 2) / 4); } alpha.swap(n); }
    p.swap(q); W = nw; H = nh;
  }
  return std::string(reinterpret_cast<char*>(head), 148) + std::string(reinterpret_cast<char*>(pal.data()), 1024) + data;
}

// ---- the hairs
inline std::vector<float> blur(const std::vector<float>& a, int w, int h, double r) {
  int n = std::max(1, (int)r) * 3; std::vector<float> g(2 * n + 1), t(a.size()), o(a.size()); double sum = 0; for (int i = -n; i <= n; ++i) sum += g[i + n] = (float)std::exp(-.5 * i * i / (r * r)); for (float& v : g) v /= (float)sum;
  std::vector<float> line(std::max(w, h) + 2 * n);
  for (int y = 0; y < h; ++y) { for (int x = -n; x < w + n; ++x) line[x + n] = a[y * w + std::clamp(x, 0, w - 1)]; for (int x = 0; x < w; ++x) { float s = 0; for (int i = 0; i <= 2 * n; ++i) s += line[x + i] * g[i]; t[y * w + x] = s; } }
  for (int x = 0; x < w; ++x) { for (int y = -n; y < h + n; ++y) line[y + n] = t[std::clamp(y, 0, h - 1) * w + x]; for (int y = 0; y < h; ++y) { float s = 0; for (int i = 0; i <= 2 * n; ++i) s += line[y + i] * g[i]; o[y * w + x] = s; } }
  return o;
}
// The same for wide ones on large pictures: at half the size, which can't be seen and takes an eighth of the time
inline std::vector<float> blurWide(const std::vector<float>& v, int w, int h, double s) {
  if (w < 512) return blur(v, w, h, s); const int a = w / 2, b = h / 2; std::vector<float> t((size_t)a * b), o(v.size());
  for (int y = 0; y < b; ++y) for (int x = 0; x < a; ++x) { const float* q = &v[(size_t)y * 2 * w + x * 2]; t[(size_t)y * a + x] = (q[0] + q[1] + q[w] + q[w + 1]) / 4; }
  t = blur(t, a, b, s / 2); for (int y = 0; y < h; ++y) { const float u = std::clamp(y / 2.f - .25f, 0.f, b - 1.f); const int i = std::min((int)u, b - 2); for (int x = 0; x < w; ++x) { const float e = std::clamp(x / 2.f - .25f, 0.f, a - 1.f); const int j = std::min((int)e, a - 2); const float* q = &t[(size_t)i * a + j]; const float c = e - j, d = u - i; o[(size_t)y * w + x] = (q[0] * (1 - c) + q[1] * c) * (1 - d) + (q[a] * (1 - c) + q[a + 1] * c) * d; } }
  return o;
}
struct Layers { std::vector<float> hair, keep; };      // hair: -1 dark to 1 light, equally strong on light and dark fur; keep: 1 where the picture stays as it is
inline Layers split(const Pic& p) {
  const int w = p.w, h = p.h, n = w * h; std::vector<float> l(n), fine(n), sq(n); for (int i = 0; i < n; ++i) l[i] = (float)std::log(p.px[i * 3] * .3 + p.px[i * 3 + 1] * .59 + p.px[i * 3 + 2] * .11 + 6);
  auto near_ = blurWide(l, w, h, w / 40.), wide = blurWide(l, w, h, w / 9.); for (int i = 0; i < n; ++i) fine[i] = l[i] - near_[i], sq[i] = fine[i] * fine[i];
  auto power = blurWide(sq, w, h, w / 12.); Layers r; r.hair.resize(n); r.keep.resize(n);
  for (int i = 0; i < n; ++i) r.hair[i] = (float)std::clamp(std::clamp(fine[i] / (std::sqrt(std::max(0.f, power[i])) + .035) * .30, -.85, .85) + std::clamp((near_[i] - wide[i]) * .75, -.5, .5), -1., 1.);
  std::vector<float> c(n * 3); for (int i = 0; i < n; ++i) { float s = 0; for (int k = 0; k < 3; ++k) s += p.px[i * 3 + k] + 8.f; for (int k = 0; k < 3; ++k) c[i * 3 + k] = (p.px[i * 3 + k] + 8.f) / s; }
  float mid[3]; for (int k = 0; k < 3; ++k) { std::vector<float> v; for (int y = 0; y < h / 2; ++y) for (int x = 0; x < w / 2; ++x) v.push_back(c[(y * w + x) * 3 + k]); std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end()); mid[k] = v[v.size() / 2]; }
  for (int i = 0; i < n; ++i) { float far_ = 0; for (int k = 0; k < 3; ++k) far_ += std::fabs(c[i * 3 + k] - mid[k]); r.keep[i] = std::clamp((far_ - .085f) / .05f, 0.f, 1.f); }
  r.keep = blur(r.keep, w, h, .6); return r;
}
inline void shade(const double* flat, float hair, uint8_t* out, float keep) {      // a colour and its hairs; light colours leave room for lighter ones
  double v = std::max({flat[0], flat[1], flat[2]}) / 255, k = 1 - .20 * v * v * v; static const double cool[3] = {.94, .97, 1.08};
  for (int c = 0; c < 3; ++c) {
    double x = flat[c] * k, dark = x * (.34 + .10 * v) * cool[c], light = x + (255 - x) * (.42 + .34 * v * v);
    double r = hair < 0 ? x + (dark - x) * std::min(1., -hair * 1.05) : x + (light - x) * std::min(1., hair * .85); out[c] = (uint8_t)std::clamp(r * (1 - keep) + out[c] * keep + .5, 0., 255.);
  }
}
inline void rgb(uint32_t c, double* o) { o[0] = c >> 16 & 255; o[1] = c >> 8 & 255; o[2] = c & 255; }
// The map's soft edge becomes a sharp one that follows the hairs
inline double edge(double v, float hair) { return v < .02 ? 0 : v > 14.98 ? 1 : std::clamp((v / 15. - .5) * 2.4 + .5 + hair * .45, 0., 1.); }
inline void tint(const double* map, float hair, float keep, const Skin& s, uint8_t* out) {      // one pixel of fur
  double c[3], q[3]; rgb(s.colour[kFur], c); static const int which[4] = {kBelly, kMark, kPaw, kAccent};
  for (int a = 0; a < 4; ++a) {
    double k = edge(map[a], hair); if (k <= 0) continue;
    if (a == 3 && s.pattern == kLeopard) { for (double& v : c) v *= 1 - .16 * k; continue; }      // the fur inside a rosette is a little darker
    rgb(s.colour[which[a]], q); for (int j = 0; j < 3; ++j) c[j] += (q[j] - c[j]) * k;
  }
  shade(c, hair, out, keep);
}
inline void paint(Pic& p, const Layers& l, const std::vector<uint16_t>& map, const Skin& s) {
  for (int i = 0; i < N * N; ++i) { const int m = map[i]; const double v[4] = {(double)(m & 15), (double)(m >> 4 & 15), (double)(m >> 8 & 15), (double)(m >> 12)}; tint(v, l.hair[i], l.keep[i], s, &p.px[i * 3]); }
}
struct Lab { double v[3]; }; inline Lab toLab(const double* c); inline void fromLab(const double* q, double* c);      // soft.h
// The sliders Edge and Reach on such a pattern: its edges further out or in, by how thick each layer is and how much room it has, and sharp up to one long gradient
struct Moved {
  bool on[4] = {}; double by[4] = {}, wide[4] = {}, soft; Lab c[5];      // the fur, then the layers
  Moved(const Skin& s, const Maps::Far* const* f) : soft(s.soft / 63.) {
    const double r = s.reach < kUsual ? (s.reach - kUsual) / 32. : (s.reach - kUsual) / 31.; static const int which[5] = {kFur, kBelly, kMark, kPaw, kAccent}; for (int i = 0; i < 5; ++i) { double q[3]; rgb(s.colour[which[i]], q); c[i] = toLab(q); }
    for (int a = 0; a < 4; ++a) if ((on[a] = !f[a]->d.empty())) by[a] = r < 0 ? r * .9 * f[a]->inner : r * std::min({.12, .6 * f[a]->outer, .75 * f[a]->inner + 3 * std::max(0., f[a]->inner - .02)}), wide[a] = .006 + soft * std::min(.35, 3. * f[a]->inner);
  }
  double at(int a, double d, float hair) const { const double k = std::clamp((d + by[a]) / wide[a] + .5 + hair * (.45 - .30 * soft), 0., 1.); return k + (k * k * (3 - 2 * k) - k) * soft; }
};
inline void tint(const double* map, const double* d, const Moved& m, float hair, float keep, const Skin& s, uint8_t* out) {      // d: how far from each edge
  Lab c = m.c[0]; double dim = 1;
  for (int a = 0; a < 4; ++a) { const double k = m.on[a] ? m.at(a, d[a], hair) : edge(map[a], hair); if (k <= 0) continue; if (a == 3 && s.pattern == kLeopard) { dim -= .16 * k; continue; } for (int j = 0; j < 3; ++j) c.v[j] += (m.c[a + 1].v[j] - c.v[j]) * k; }
  double q[3]; fromLab(c.v, q); for (double& v : q) v *= dim; shade(q, hair, out, keep);
}
inline void paint(Pic& p, const Layers& l, Maps& maps, int sex, const Skin& s) {
  const auto& map = maps.of(sex, s.pattern); if (!s.moved() || !maps.reaches()) return paint(p, l, map, s);
  const Maps::Far* f[4]; for (int a = 0; a < 4; ++a) f[a] = &maps.far_(sex, s.pattern, a); const Moved m(s, f);
  for (int i = 0; i < N * N; ++i) { double v[4], d[4]; for (int a = 0; a < 4; ++a) v[a] = map[i] >> 4 * a & 15, d[a] = m.on[a] ? f[a]->d[i] : 0; tint(v, d, m, l.hair[i], l.keep[i], s, &p.px[i * 3]); }
}
// The worgen's own ears in colours of their own, with the hairs of the fur; on any canvas
inline void earFur(uint8_t* px, const float* hair, const Canvas& c, int sex, const EarFur& e) {
  if (!e.kind) return; double col[3][3]; for (int i = 0; i < 3; ++i) rgb(e.colour[i], col[i]); const double least = 1.3 / c.sx;
  for (const EarPatch& p : earsOnFace(sex)) {
    const Shape out = polygon(p.outline, 1.2), in = polygon(p.inside, 1.6), rim = stroke(p.rim, 3.6, 3.6, 3.6, 1.2); std::vector<Shape> spots; for (size_t i = 0; i < p.spots.size(); ++i) spots.push_back(dot(p.spots[i].x, p.spots[i].y, i % 2 ? 1.5 : 1.9, 1));
    const int x1 = std::max(0, (int)(out.lo[0] * c.sx) - 2), x2 = std::min(std::min(c.w, (int)(128 * c.sx)), (int)(out.hi[0] * c.sx) + 3), y1 = std::max((int)((160 - c.y0) * c.sy), (int)((out.lo[1] - c.y0) * c.sy) - 2), y2 = std::min(c.h, (int)((out.hi[1] - c.y0) * c.sy) + 3);
    for (int y = y1; y < y2; ++y) for (int x = x1; x < x2; ++x) {
      const float h = std::clamp(hair[y * c.w + x], -1.f, 1.f); double v[3]; if (!earAt(p, out, in, rim, spots, e.kind, (x + .5) / c.sx, (y + .5) / c.sy + c.y0, least, h, v)) continue;
      double q[3]; for (int j = 0; j < 3; ++j) { q[j] = col[0][j] + (col[1][j] - col[0][j]) * v[1]; q[j] += (col[2][j] - q[j]) * v[2]; }
      uint8_t* o = px + (y * c.w + x) * 3; uint8_t n[3] = {o[0], o[1], o[2]}; shade(q, h, n, 0); for (int j = 0; j < 3; ++j) o[j] = (uint8_t)std::clamp(o[j] + (n[j] - o[j]) * v[0] + .5, 0., 255.);
    }
  }
}

// All claws, of hands and feet, share one little triangle in the picture of the face, and what is under them another; nothing else uses either
inline void claws(uint8_t* px, const float* hair, const Canvas& c, int sex, const Skin& s) {
  if (!s.claws) return; double col[3]; rgb(s.claw, col);
  const Shape top = polygon(sex ? std::vector<Pt>{{50.2, 171.2}, {50.8, 160}, {74, 160}, {74, 161.2}, {52, 171.2}} : std::vector<Pt>{{50.2, 175.2}, {50.8, 160}, {74.2, 160}, {57.6, 173}, {51.8, 175.2}}, 1), under = polygon({{.2, 180.9}, {.4, 172.2}, {2, 171.3}, {21.6, 176.7}, {33, 180.2}, {32.6, 181.4}, {1.8, 181.3}}, 1); const double least = 1.3 / c.sx;
  for (int y = std::max(0, (int)((159 - c.y0) * c.sy)); y < std::min(c.h, (int)((183 - c.y0) * c.sy)); ++y) for (int x = 0; x < std::min(c.w, (int)(76 * c.sx)); ++x) {
    const double X = (x + .5) / c.sx, Y = (y + .5) / c.sy + c.y0, t = top.cover(X, Y, least), u = under.cover(X, Y, least), k = std::max(t, u); if (k <= 0) continue;
    double q[3]; for (int j = 0; j < 3; ++j) q[j] = col[j] * (u > t ? .72 : 1); uint8_t* o = px + (y * c.w + x) * 3; uint8_t n[3] = {o[0], o[1], o[2]}; shade(q, std::clamp(hair[y * c.w + x], -1.f, 1.f) * .6f, n, 0); for (int j = 0; j < 3; ++j) o[j] = (uint8_t)std::clamp(o[j] + (n[j] - o[j]) * k + .5, 0., 255.);
  }
}

// ---- eyes: painted anew where the game's are, small as they are. The lady also has eyeballs, with a round picture of their own.
struct Spot { double x, y, rx, ry, turn; bool ball; };
inline std::vector<Spot> spots(int sex) { if (sex) return {{58.1, 195.8, 4.7, 2.2, -.10, false}, {121.5, 247.9, 5.9, 5.9, 0, true}}; return {{66.4, 194.4, 6.0, 2.9, 0, false}}; }
inline void look(Pic& p, const std::vector<float>& keep, const Canvas& z, int sex, const Eyes& e) {
  double iris[3], pupil[3], white[3]; rgb(e.iris, iris); rgb(e.pupil, pupil); rgb(e.white, white); const int S = z.sx > 2 ? 3 : 5; const double fine = 1 / std::min(z.sx, 2.); auto soft = [](double v, double w) { return std::clamp(v / w + .5, 0., 1.); };
  auto px_ = [&](double v) { return (int)std::floor(v * z.sx); }; auto py_ = [&](double v) { return (int)std::floor((v - z.y0) * z.sy); };
  for (const Spot& o : spots(sex)) {
    const double c = std::cos(o.turn), s = std::sin(o.turn), big = o.ball ? 4.4 : o.ry + .1;      // her lashes begin right beside it
    const bool behind = sex && !o.ball && e.kind != 4;      // her eyeball lies in front of this one: only the white of it, dark under the lid, or she has two pupils
    for (int y = std::max(0, py_(o.y - 12)); y < std::min(z.h, py_(o.y + 13)); ++y) for (int x = std::max(0, px_(o.x - 16)); x < std::min(z.w, px_(o.x + 17)); ++x) {
      uint8_t* q = &p.px[(y * z.w + x) * 3]; const double ux = (x + .5) / z.sx, uy = (y + .5) / z.sy + z.y0; double sum[3] = {}, in = 0;
      if (!o.ball) {      // the game paints some of the light on the lids and the fur around: that goes
        double u = ((ux - o.x) * c + (uy - o.y) * s) / o.rx, v = (-(ux - o.x) * s + (uy - o.y) * c) / o.ry, k = keep[y * z.w + x] * std::clamp((3.4 - std::hypot(u, v)) / 1.2, 0., 1.), g = q[0] * .3 + q[1] * .59 + q[2] * .11; static const double dull[3] = {1.06, .98, .95};
        for (int j = 0; j < 3; ++j) q[j] = (uint8_t)std::clamp(q[j] + (g * dull[j] - q[j]) * k * .9 + .5, 0., 255.);
      }
      for (int b = 0; b < S; ++b) for (int a = 0; a < S; ++a) {
        double dx = (x + (a + .5) / S) / z.sx - o.x, dy = (y + (b + .5) / S) / z.sy + z.y0 - o.y, X = dx * c + dy * s, Y = -dx * s + dy * c, f = std::hypot(X / o.rx, Y / o.ry); if (f > 1) continue;
        double d = std::hypot(X, Y), t[3], round = soft(big - d, .5 * fine), hole = 0, lit = 1.10 - .34 * soft(-Y / o.ry - .35, .8) - .22 * soft(f - .86, .2);
        if (e.kind == 4) for (int j = 0; j < 3; ++j) t[j] = iris[j] + (255 - iris[j]) * .55 * std::max(0., 1 - f * 1.5);
        else if (behind) for (int j = 0; j < 3; ++j) t[j] = white[j] * (.30 + .70 * soft(Y / o.ry + .25, .9));
        else {
          hole = e.kind == 1 ? soft(big * (o.ball ? .36 : .40) - d, .5 * fine) : e.kind == 2 ? soft(1 - std::hypot(X / (big * (o.ball ? .17 : .24)), Y / (big * .80)), .4) : soft(1 - std::hypot(X / (big * .72), Y / (big * (o.ball ? .20 : .28))), .4);
          double deep = .82 + .36 * soft(Y / big, 1.4) - .30 * soft(d / big - .86, .16); for (int j = 0; j < 3; ++j) { t[j] = white[j] + (std::min(255., iris[j] * deep) - white[j]) * round; t[j] += (pupil[j] - t[j]) * hole; }
        }
        double shine = e.kind == 4 || behind ? 0 : soft(big * .24 - std::hypot(X - big * .34, Y + big * .36), .5) * .75; for (int j = 0; j < 3; ++j) t[j] = t[j] * lit, t[j] += (255 - t[j]) * shine, sum[j] += t[j]; ++in;
      }
      for (int j = 0; j < 3; ++j) q[j] = (uint8_t)std::clamp((sum[j] + q[j] * (S * S - in)) / (S * S) + .5, 0., 255.);
    }
  }
}

// ---- underwear: the shape and the folds of the game's, in other cloth. How much of the second colour is at a point:
inline double weave(int kind, int x, int y, double rim) {
  auto s = [](double v, double soft) { return std::clamp(v / soft + .5, 0., 1.); }; double X = x + .5, Y = y + .5;
  if (kind == 2) return s(1.6 - std::fabs(std::fmod(X, 8.) - 4), 1);                                                                    // stripes
  int row = (int)(Y / 7); double u = std::fmod(X + (row & 1) * 5, 10.) - 5, v = std::fmod(Y, 7.) - 3.5;
  if (kind == 3) return s(1.7 - std::hypot(u, v), 1);
  if (kind == 4) return .5 * (std::fmod(X, 8.) < 4) + .5 * (std::fmod(Y, 8.) < 4);
  if (kind > 4) row = (int)(Y / 10), u = std::fmod(X + (row & 1) * 7, 14.) - 7, v = std::fmod(Y, 10.) - 5;      // these need more room to be seen for what they are
  if (kind == 5) { double a = std::fabs(u) / 3.5, b = -v / 3.5 + .1, q = a * a + b * b - 1; return s(-(q * q * q - a * a * b * b * b) * 2, 1); }      // (x2 + y2 - 1)3 < x2 y3
  if (kind == 6) { double d = 2.5 - std::hypot(u * .85, v - 1.6); for (double t : {-3.8, -1.35, 1.35, 3.8}) d = std::max(d, 1.15 - std::hypot(u - t, v + (std::fabs(t) > 2 ? 1. : 2.9))); return s(d, .8); }
  if (kind == 7) return rim;
  return 0;
}
inline void sew(Pic& p, const Cloth& c) {
  std::vector<float> a(p.w * p.h); for (size_t i = 0; i < a.size(); ++i) a[i] = p.alpha[i] / 255.f;
  auto in = blur(a, p.w, p.h, 2.2), wide = blur(a, p.w, p.h, 5); std::vector<float> l(a.size()), m(a.size()); for (size_t i = 0; i < a.size(); ++i) l[i] = (float)std::log(p.px[i * 3] * .3 + p.px[i * 3 + 1] * .59 + p.px[i * 3 + 2] * .11 + 12) * a[i];
  l = blur(l, p.w, p.h, .7); auto thin = blur(a, p.w, p.h, .7); for (size_t i = 0; i < a.size(); ++i) { l[i] = thin[i] > .02f ? l[i] / thin[i] : 0; m[i] = l[i] * a[i]; } m = blur(m, p.w, p.h, 5);
  for (int i = 0; i < p.w * p.h; ++i) {
    double x[3], q[3]; rgb(c.colour[0], x); rgb(c.colour[1], q); double k = weave(c.kind, i % p.w, i / p.w, std::clamp((.90 - in[i]) * 5, 0., 1.)); for (int j = 0; j < 3; ++j) x[j] += (q[j] - x[j]) * k;
    shade(x, wide[i] > .02f ? (float)std::clamp((l[i] - m[i] / wide[i]) * .8, -.6, .5) : 0, &p.px[i * 3], 0);
  }
}

// ---- making them
struct Job { std::string code; Skin skin; int sex = 0, face = 0, fur = 0; bool big = false; std::function<bool()> work = nullptr; };      // face, fur: numbers of the pictures; work: something else to make (herd.h)
bool deep();
inline std::string name(const Skin& s, int sex) { char b[64]; int n = snprintf(b, sizeof b, "s4%c%d", sex ? 'f' : 'm', s.pattern); for (uint32_t c : s.colour) n += snprintf(b + n, sizeof b - n, "_%06X", c & 0xFFFFFF); if (s.moved()) n += snprintf(b + n, sizeof b - n, "_r%02d%02d", s.soft, s.reach); if (s.size > 1) snprintf(b + n, sizeof b - n, "_x%d%s", s.size, deep() ? "d" : ""); return b; }      // no letters that differ in case only: Windows doesn't tell them apart
struct Files { std::string skin, extra, low, up, big; };
inline bool g_deep = false;      // the folders "large" are there: the furs as they were before the installer halved them (512 x 512), see deepen()
inline std::string eyeName(const Eyes& e) { char b[40] = ""; if (e.own()) snprintf(b, sizeof b, "_e%d_%06X_%06X_%06X", e.kind, e.iris & 0xFFFFFF, e.pupil & 0xFFFFFF, e.white & 0xFFFFFF); return b; }
inline std::string paintName(const Skin& s) {      // short, as a path has only so much room
  if (!s.made()) return ""; uint64_t h = 14695981039346656037ull; for (const Paint& p : s.paint) for (uint32_t v : {(uint32_t)p.kind, p.kind ? (p.colour & 0xFFFFFF) | (uint32_t)p.strength << 24 : 0u}) for (int i = 0; i < 4; ++i) h = (h ^ (v >> 8 * i & 255)) * 1099511628211ull;
  if (s.ear.kind) for (uint32_t v : {(uint32_t)s.ear.kind, s.ear.colour[0], s.ear.colour[1], s.ear.colour[2]}) for (int i = 0; i < 4; ++i) h = (h ^ (v >> 8 * i & 255)) * 1099511628211ull;
  if (s.claws) for (uint32_t v : {0xC1A35u, s.claw}) for (int i = 0; i < 4; ++i) h = (h ^ (v >> 8 * i & 255)) * 1099511628211ull;
  char b[24]; snprintf(b, sizeof b, "_p%016llX", (unsigned long long)h); return b;
}
inline Files files(const Skin& s, int sex, int face, int fur = 0) {      // fur: the usual one, for those without a pattern; of those only the face is ours, if something on it is
  std::string n = name(s, sex); char f[16]; if (s.pattern < 0) snprintf(f, sizeof f, "s4%cu%02d", sex ? 'f' : 'm', fur), n = f;
  // Faces have short names: the client puts them on the body only if the whole path has fewer than 128 letters, and says nothing if it doesn't
  uint64_t h = 14695981039346656037ull; for (char c : (s.pattern < 0 ? n : n + "_h") + (deep() ? "d2" : "c2") + eyeName(s.eyes) + paintName(s)) h = (h ^ (uint8_t)c) * 1099511628211ull;
  char b[32]; snprintf(b, sizeof b, "s4%cf%016llX", sex ? 'f' : 'm', (unsigned long long)h); std::string e = b; snprintf(f, sizeof f, "_%02d", face); Skin one = s; one.size = 1; return {n + ".blp", (s.size > 1 ? name(one, sex) : n) + "_n.blp", e + f + "l.blp", e + f + "u.blp", e + f + "b.blp"};
}
inline bool deep() { return g_deep; }
inline bool exists(const std::string& p) { return GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
inline bool write(const std::string& path, const std::string& d) {      // beside it first: two clients may make the same one
  std::string part = path + "." + std::to_string(GetCurrentProcessId()); FILE* f = nullptr; bool ok = !fopen_s(&f, part.c_str(), "wb") && f && fwrite(d.data(), 1, d.size(), f) == d.size(); if (f) ok = !fclose(f) && ok;
  ok = ok && (MoveFileExA(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) || exists(path)); if (!ok) DeleteFileA(part.c_str()); return ok;
}
// Where the face's old colours aren't fur: eyes, teeth and leather stay, but the snout's tint goes with the new fur, and the nose keeps being one.
inline void tidyKeep(std::vector<float>& keep, int sex, int S = 1) {
  const Shape snout = area(faceOf(sex).snout, 4), nose = area(faceOf(sex).nose, 1.6);
  for (int y = 160 * S; y < 256 * S; ++y) for (int x = 0; x < 128 * S; ++x) { float& k = keep[y * N * S + x]; const double u = (x + .5) / S, v = (y + .5) / S; k *= (float)(1 - snout.cover(u, v, 1)); k = std::max(k, (float)nose.cover(u, v, 1)); }
}
// Part of a body picture as large as a canvas, smooth between the pixels. area: what it is taken from, nothing beyond its rim.
// Enlarged edges would be blurred: each value is pushed towards the darkest or lightest one around it, but never past them, so borders are crisp and have no halo; an even gradient, always halfway between the two, stays as it is. crisp: false for distances, which are smooth and would get steps
struct Area { int x1, y1, x2, y2; };
constexpr Area kFaceArea{0, 160, 128, 256}, kAll{0, 0, N, N};
template <class F> std::vector<float> enlarge(F get, const Canvas& z, const Area& a, bool crisp = true) {
  auto w = [](double t, float* k) { k[0] = (float)(((-.5 * t + 1) * t - .5) * t); k[1] = (float)((1.5 * t - 2.5) * t * t + 1); k[2] = (float)(((-1.5 * t + 2) * t + .5) * t); k[3] = (float)((.5 * t - .5) * t * t); };
  const int y1 = std::max(a.y1, (int)std::floor(z.y0) - 2), y2 = std::min(a.y2, (int)std::ceil(z.y0 + z.h / z.sy) + 2), rows = y2 - y1; std::vector<float> t((size_t)z.w * rows), o((size_t)z.w * z.h); std::vector<float> line(a.x2);
  std::vector<std::array<float, 4>> k(z.w); std::vector<int> at(z.w); for (int x = 0; x < z.w; ++x) { const double u = (x + .5) / z.sx - .5; at[x] = (int)std::floor(u); w(u - at[x], k[x].data()); }
  for (int y = 0; y < rows; ++y) { for (int x = a.x1; x < a.x2; ++x) line[x] = (float)get(x, y1 + y); for (int x = 0; x < z.w; ++x) { float s = 0; for (int j = 0; j < 4; ++j) s += k[x][j] * line[std::clamp(at[x] - 1 + j, a.x1, a.x2 - 1)]; t[(size_t)y * z.w + x] = s; } }
  for (int y = 0; y < z.h; ++y) { const double u = (y + .5) / z.sy + z.y0 - .5; const int i = (int)std::floor(u); float q[4]; w(u - i, q); float* to = &o[(size_t)y * z.w]; for (int j = 0; j < 4; ++j) { const float* from = &t[(size_t)std::clamp(std::clamp(i - 1 + j, a.y1, a.y2 - 1) - y1, 0, rows - 1) * z.w]; for (int x = 0; x < z.w; ++x) to[x] += q[j] * from[x]; } }
  const float much = (float)(1 + .5 * std::log2(std::max(1., z.sx))); if (much < 1.01f || !crisp) return o;
  const int cols = a.x2 - a.x1; std::vector<float> v((size_t)cols * rows), lo(v.size()), hi(v.size()), side[2][2]; for (int y = 0; y < rows; ++y) for (int x = 0; x < cols; ++x) v[(size_t)y * cols + x] = (float)get(a.x1 + x, y1 + y);
  for (int y = 0; y < rows; ++y) for (int x = 0; x < cols; ++x) { float l = 1e9f, h = -1e9f; for (int b = std::max(0, y - 1); b <= std::min(rows - 1, y + 1); ++b) for (int c = std::max(0, x - 1); c <= std::min(cols - 1, x + 1); ++c) { const float q = v[(size_t)b * cols + c]; l = std::min(l, q); h = std::max(h, q); } lo[(size_t)y * cols + x] = l; hi[(size_t)y * cols + x] = h; }
  std::vector<int> cx(z.w); std::vector<float> part(z.w); for (int x = 0; x < z.w; ++x) { const double u = std::clamp((x + .5) / z.sx - .5 - a.x1, 0., cols - 1.); cx[x] = std::min((int)u, cols - 2); part[x] = (float)(u - cx[x]); }
  int had[2] = {-1, -1}; auto line_ = [&](int row, int k) { if (had[k] == row) return; had[k] = row; for (int e = 0; e < 2; ++e) { side[k][e].resize(z.w); const float* s = &(e ? hi : lo)[(size_t)row * cols]; for (int x = 0; x < z.w; ++x) side[k][e][x] = s[cx[x]] + (s[cx[x] + 1] - s[cx[x]]) * part[x]; } };
  for (int y = 0; y < z.h; ++y) {
    const double u = std::clamp((y + .5) / z.sy + z.y0 - .5 - y1, 0., rows - 1.); const int i = std::min((int)u, rows - 2); const float q = (float)(u - i); if (had[1] == i) std::swap(had[0], had[1]), std::swap(side[0], side[1]); line_(i, 0); line_(i + 1, 1);
    float* to = &o[(size_t)y * z.w]; for (int x = 0; x < z.w; ++x) { const float l = side[0][0][x] + (side[1][0][x] - side[0][0][x]) * q, h = side[0][1][x] + (side[1][1][x] - side[0][1][x]) * q, m = (l + h) / 2; to[x] = std::clamp(m + (to[x] - m) * much, l, h); }
  }
  return o;
}
template <class F> std::vector<float> enlarge(F get) { return enlarge(get, bigCanvas(), kFaceArea); }      // the face, for the sharp head
// The skin of a usual fur with one of its faces on it, from the player's own files
inline bool dressed(const std::string& d, int fur, int face, Pic& skin, int S = 1) {      // S: 2 for the folder "large"
  char n[24]; Pic low, up; auto read = [&](const char* how, int a, int b, Pic& p, int w, int h) { snprintf(n, sizeof n, how, a, b); return readBlp(d + n, p) && p.w == w * S && p.h == h * S; };
  if (!read("skin%02d.blp", fur, 0, skin, N, N) || !read("low%02d_%02d.blp", face, fur, low, 128, 64) || !read("up%02d_%02d.blp", face, fur, up, 128, 32)) return false;
  for (int y = 0; y < 64 * S; ++y) memcpy(&skin.px[((192 * S + y) * N * S) * 3], &low.px[y * 128 * S * 3], 128 * S * 3);
  for (int y = 0; y < 32 * S; ++y) memcpy(&skin.px[((160 * S + y) * N * S) * 3], &up.px[y * 128 * S * 3], 128 * S * 3);
  return true;
}
#include "soft.h"
struct Source { int sex = -1, face = -1, fur = -1; Pic skin, extra; Layers a, b; Ramp soft[kLayouts], softL[kLayouts]; Pic large; Layers l; std::vector<float> fine; };      // soft: made when first needed; softL, large, l: the same at 512 x 512, if g_deep; fine: how much lighter its pixels are than the small one's
inline void deepen(Source& s, const std::string& d) {
  constexpr int M = 2 * N; if (!g_deep || !s.large.px.empty()) return; if (!dressed(d + "large\\", s.fur, s.face, s.large, 2)) { s.large = Pic(); return; }
  s.l = split(s.large); tidyKeep(s.l.keep, s.sex, 2); auto lit = [](const Pic& p, int i) { return std::log(p.px[i * 3] * .3f + p.px[i * 3 + 1] * .59f + p.px[i * 3 + 2] * .11f + 8); };
  s.fine.resize(M * M); for (int y = 0; y < M; ++y) for (int x = 0; x < M; ++x) { float sum = 0; const int a = y & ~1, b = x & ~1; for (int i : {a * M + b, a * M + b + 1, (a + 1) * M + b, (a + 1) * M + b + 1}) sum += lit(s.large, i); s.fine[y * M + x] = lit(s.large, y * M + x) - sum / 4; }
}
// The mane ends on the face in a straight line: along it its colour runs out into the fur, hair by hair. hair: the hairs of the skin, as large as the canvas
inline void hairline(uint8_t* px, const float* hair, const float* keep, const Canvas& c, int sex, const Skin& s) {
  double mane[3]; rgb(s.colour[kMane], mane);
  for (int y = 0; y < c.h; ++y) for (int x = 0; x < c.w; ++x) {
    const double u = (x + .5) / c.sx - .5, v = (y + .5) / c.sy + c.y0 - 160.5; if (u < 0 || v < 0 || u > 127 || v > 95) continue;
    const int a = std::min((int)u, 126), b = std::min((int)v, 94); const double p = u - a, q = v - b; const auto& t = kHairline[sex]; const double near_ = ((t[b][a] * (1 - p) + t[b][a + 1] * p) * (1 - q) + (t[b + 1][a] * (1 - p) + t[b + 1][a + 1] * p) * q) / 255; if (near_ <= 0) continue;
    const int i = y * c.w + x; double k = std::clamp(near_ * 1.35 + hair[i] * .45 * (1 - near_) - .2, 0., 1.); k = k * k * (3 - 2 * k) * (1 - keep[i]); double w[3], o[3]; for (int e = 0; e < 3; ++e) w[e] = px[i * 3 + e];
    uint8_t to[3] = {px[i * 3], px[i * 3 + 1], px[i * 3 + 2]}; shade(mane, hair[i], to, 0); double z[3] = {(double)to[0], (double)to[1], (double)to[2]}; Lab g = toLab(w); const Lab h = toLab(z); for (int e = 0; e < 3; ++e) g.v[e] += (h.v[e] - g.v[e]) * k; fromLab(g.v, o); for (int e = 0; e < 3; ++e) px[i * 3 + e] = (uint8_t)std::clamp(o[e] + .5, 0., 255.);
  }
}
// The fur drawn on any canvas, its markings from the maps and not from the small picture. dressed_: with ears, claws, makeup and eyes, as the face has them. plain: gets it without
inline Pic drawn(Maps& maps, const Source& src, const Skin& s, int sex, const Canvas& z, const Area& area, Pic* plain = nullptr) {
  Pic p; p.w = z.w; p.h = z.h; const int n = z.w * z.h; p.px.resize((size_t)n * 3); auto big = [&](auto get) { return enlarge(get, z, area); };
  const bool deep_ = !src.large.px.empty(); const int D = deep_ ? 2 * N : N; const Pic& fur = deep_ ? src.large : src.skin; const Layers& of_ = deep_ ? src.l : src.a; auto own = [&](auto get) { return deep_ ? enlarge(get, Canvas{z.w, z.h, z.sx / 2, z.sy / 2, z.y0 * 2}, Area{area.x1 * 2, area.y1 * 2, area.x2 * 2, area.y2 * 2}) : enlarge(get, z, area); };      // from the player's own files, the larger ones if they are there
  for (int c = 0; c < 3; ++c) { auto v = own([&](int x, int y) { return (double)fur.px[(y * D + x) * 3 + c]; }); for (int i = 0; i < n; ++i) p.px[i * 3 + c] = (uint8_t)std::clamp(v[i] + .5f, 0.f, 255.f); }
  auto keep = own([&](int x, int y) { return (double)of_.keep[y * D + x]; }); for (float& k : keep) k = std::clamp(k, 0.f, 1.f);
  std::vector<float> hair; if (s.pattern >= 0 || s.ear.kind || s.claws) hair = own([&](int x, int y) { return (double)of_.hair[y * D + x]; });
  if (s.pattern >= 0) {
    if (isSoft(s.pattern)) {
      const Ramp& fine = src.softL[s.pattern - kBorn]; const bool full = deep_ && fine.ok(); const Ramp& r = full ? fine : src.soft[s.pattern - kBorn];
      auto of = [&](const std::vector<float>& v) { return full ? own([&](int x, int y) { return (double)v[y * D + x]; }) : big([&](int x, int y) { return (double)v[y * N + x]; }); }; const auto at = of(r.at), small_ = of(r.tiny); auto light = of(r.light);
      if (deep_ && !full) { const auto f = own([&](int x, int y) { return (double)src.fine[y * D + x]; }); for (int i = 0; i < n; ++i) light[i] = std::max(0.f, light[i]) * std::exp(f[i]); } const Blend b(s);
      for (int i = 0; i < n; ++i) b.at(at[i], std::max(0.f, light[i]), std::clamp(small_[i], -1.f, 1.f), std::clamp(hair[i], -1.f, 1.f), keep[i], &p.px[i * 3]);
    } else {
    const auto& map = maps.of(sex, s.pattern); std::vector<float> m[4]; for (int a = 0; a < 4; ++a) m[a] = big([&](int x, int y) { return (double)(map[y * N + x] >> 4 * a & 15); });
    if (s.moved() && maps.reaches()) {
      const Maps::Far* f[4]; std::vector<float> d[4]; for (int a = 0; a < 4; ++a) if (f[a] = &maps.far_(sex, s.pattern, a); !f[a]->d.empty()) { const auto even = blur(f[a]->d, N, N, .8); d[a] = enlarge([&](int x, int y) { return (double)even[y * N + x]; }, z, area, false); }
      const Moved w(s, f); for (int i = 0; i < n; ++i) { double v[4], e[4]; for (int a = 0; a < 4; ++a) v[a] = m[a][i], e[a] = w.on[a] ? d[a][i] : 0; tint(v, e, w, std::clamp(hair[i], -1.f, 1.f), keep[i], s, &p.px[i * 3]); }
    } else for (int i = 0; i < n; ++i) { const double v[4] = {m[0][i], m[1][i], m[2][i], m[3][i]}; tint(v, std::clamp(hair[i], -1.f, 1.f), keep[i], s, &p.px[i * 3]); }
    }
    if (plain) *plain = p;
    hairline(p.px.data(), hair.data(), keep.data(), z, sex, s);
  }
  if (s.ear.kind || s.claws) earFur(p.px.data(), hair.data(), z, sex, s.ear), claws(p.px.data(), hair.data(), z, sex, s);
  makeup(p.px.data(), z, sex, s.paint); if (s.eyes.own()) look(p, keep, z, sex, s.eyes); return p;
}
inline Pic sharp(Maps& maps, const Source& src, const Skin& s, int sex) { return drawn(maps, src, s, sex, bigCanvas(), kFaceArea); }
// The ruff covers the gap between head and body and is in the picture of the mane, but it is fur: it runs from the colour of the head there to that of the body.
// skin: painted, without eyes and makeup; hair: the hairs of the mane's picture.
inline void ruff(const Pic& skin, const std::vector<float>& keep, const std::vector<float>& hair, const Skin& s, int sex, Pic& x) {
  const uint8_t (*pt)[8] = sex ? kRuffHer : kRuffHis; const uint16_t (*tri)[3] = sex ? kRuffHerTri : kRuffHisTri; const int points = sex ? (int)std::size(kRuffHer) : (int)std::size(kRuffHis), tris = sex ? (int)std::size(kRuffHerTri) : (int)std::size(kRuffHisTri);
  auto at = [&](int u, int v, bool head) {      // the fur around a place, not from the other piece's side of the picture
    double sum[3] = {}, n = 1e-6; for (int dy = -5; dy <= 5; ++dy) for (int dx = -5; dx <= 5; ++dx) { const int px = u * N / 255 + dx, py = v * N / 255 + dy; if (px < 0 || py < 0 || px >= N || py >= N || (px < 128 && py >= 160) != head) continue;
      const int i = py * N + px; const double w = (1 - keep[i]) * std::exp(-(dx * dx + dy * dy) / 5.); n += w; for (int c = 0; c < 3; ++c) sum[c] += w * skin.px[i * 3 + c]; }
    for (double& c : sum) c /= n; return toLab(sum);
  };
  std::vector<Lab> top(points); for (int i = 0; i < points; ++i) top[i] = at(pt[i][4], pt[i][5], true);
  double q[2][3]; rgb(s.colour[kFur], q[0]); rgb(s.colour[kMark], q[1]); const Lab fur = toLab(q[0]), mark = toLab(q[1]); auto away = [](const Lab& a, const Lab& b) { double d = 0; for (int c = 0; c < 3; ++c) d += (a.v[c] - b.v[c]) * (a.v[c] - b.v[c]); return d; };
  std::vector<Lab> plain; if (s.pattern == kLeopard) for (const Lab& a : top) if (away(a, fur) < away(a, mark) * .2) plain.push_back(a);
  if (plain.size() * 8 < top.size()) plain = top;
  Lab usual{}; for (int c = 0; c < 3; ++c) { std::vector<double> v; for (const Lab& a : plain) v.push_back(a.v[c]); std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end()); usual.v[c] = v[v.size() / 2]; }      // so that a spot at the jaw doesn't run down the throat
  if (plain.size() < top.size()) for (Lab& a : top) if (away(a, fur) >= away(a, mark) * .2) a = usual;
  std::vector<std::array<double, 4>> of(points); auto smooth = [](double t) { t = std::clamp(t, 0., 1.); return t * t * (3 - 2 * t); };
  for (int i = 0; i < points; ++i) { const double t = pt[i][3] / 255., k = smooth(t), m = smooth(t / .3); const Lab b = at(pt[i][6], pt[i][7], false); for (int c = 0; c < 3; ++c) { const double a = top[i].v[c] + (usual.v[c] - top[i].v[c]) * m; of[i][c] = a + (b.v[c] - a) * k; } of[i][3] = pt[i][2] / 255.; }
  std::vector<std::array<float, 4>> flat(N * N, {0, 0, 0, -1});
  for (int t = 0; t < tris; ++t) {
    double q[3][2]; for (int k = 0; k < 3; ++k) for (int c = 0; c < 2; ++c) q[k][c] = pt[tri[t][k]][c] * (N / 255.); const double d = (q[1][1] - q[2][1]) * (q[0][0] - q[2][0]) + (q[2][0] - q[1][0]) * (q[0][1] - q[2][1]); if (std::fabs(d) < 1e-6) continue;
    const int x0 = (int)std::max(0., std::min({q[0][0], q[1][0], q[2][0]}) - 1), x1 = (int)std::min(N - 1., std::max({q[0][0], q[1][0], q[2][0]}) + 1), y0 = (int)std::max(0., std::min({q[0][1], q[1][1], q[2][1]}) - 1), y1 = (int)std::min(N - 1., std::max({q[0][1], q[1][1], q[2][1]}) + 1);
    for (int y = y0; y <= y1; ++y) for (int xx = x0; xx <= x1; ++xx) {
      const double u = ((q[1][1] - q[2][1]) * (xx + .5 - q[2][0]) + (q[2][0] - q[1][0]) * (y + .5 - q[2][1])) / d, v = ((q[2][1] - q[0][1]) * (xx + .5 - q[2][0]) + (q[0][0] - q[2][0]) * (y + .5 - q[2][1])) / d, w = 1 - u - v; if (std::min({u, v, w}) < -.02) continue;
      for (int c = 0; c < 4; ++c) flat[y * N + xx][c] = (float)(u * of[tri[t][0]][c] + v * of[tri[t][1]][c] + w * of[tri[t][2]][c]);
    }
  }
  for (int step = 0; step < 5; ++step) {      // a little further than its edge, for the smaller sizes of the picture
    auto was = flat; for (int y = 1; y < N - 1; ++y) for (int xx = 1; xx < N - 1; ++xx) { const int i = y * N + xx; if (was[i][3] >= 0) continue; float n = 0, sum[4] = {}; for (int o : {-1, 1, -N, N}) if (was[i + o][3] >= 0) { ++n; for (int c = 0; c < 4; ++c) sum[c] += was[i + o][c]; } if (n) for (int c = 0; c < 4; ++c) flat[i][c] = sum[c] / n; }
  }
  double middle = 0, many = 1e-6; for (int i = 0; i < N * N; ++i) if (flat[i][3] > .9f) middle += hair[i], ++many;
  middle /= many;
  for (int i = 0; i < N * N; ++i) {
    const double k = std::clamp((flat[i][3] - .2) / .4 + hair[i] * .35, 0., 1.); if (flat[i][3] <= 0 || k <= 0) continue;
    const double lab[3] = {flat[i][0], flat[i][1], flat[i][2]}; double c[3]; fromLab(lab, c); const double v = std::max({c[0], c[1], c[2]}) / 255, light = std::exp((hair[i] - middle) * (.32 - .12 * v)); uint8_t o[3]; for (int e = 0; e < 3; ++e) o[e] = (uint8_t)std::clamp(c[e] * light + .5, 0., 255.);      // the hairs a little lighter and darker
    for (int e = 0; e < 3; ++e) x.px[i * 3 + e] = (uint8_t)(x.px[i * 3 + e] * (1 - k) + o[e] * k + .5);
  }
}
// from: the folder with male and female; to: where they go. The skin with its face on it is coloured as one, then the face is cut out again.
inline bool make(Maps& maps, const std::string& from, const std::string& to, const Skin& s, int sex, int face, int fur = 0, bool big = true) {      // big: also the picture for the sharp head
  const bool usual = s.pattern < 0; if (usual && !s.face()) return true;
  if (!usual) fur = 0;
  Files f = files(s, sex, face, fur); const bool body = usual || (exists(to + f.skin) && exists(to + f.extra)); if (body && exists(to + f.low) && exists(to + f.up) && (!big || exists(to + f.big))) return true;
  if (!usual && !maps.ok()) return false;
  static thread_local Source src; const std::string d = from + (sex ? "female\\" : "male\\");
  if (src.sex != sex || src.face != face || src.fur != fur) {
    src.sex = -1; src.large = Pic(); for (int i = 0; i < kLayouts; ++i) src.soft[i] = src.softL[i] = Ramp(); char n[24]; snprintf(n, sizeof n, "extra%02d.blp", fur); if (!dressed(d, fur, face, src.skin) || !readBlp(d + n, src.extra) || src.extra.w != N || src.extra.h != N) return false;
    src.a = split(src.skin); src.b = split(src.extra); tidyKeep(src.a.keep, sex); src.sex = sex; src.face = face; src.fur = fur;
  }
  Pic a = src.skin; if (isSoft(s.pattern)) {
    Ramp& r = src.soft[s.pattern - kBorn]; if (!r.ok()) r = ramp(d, sex, face, s.pattern - kBorn); if (!r.ok()) return false;
    const Blend b(s); for (int i = 0; i < N * N; ++i) b.at(r.at[i], r.light[i], r.tiny[i], src.a.hair[i], src.a.keep[i], &a.px[i * 3]);
  } else if (!usual) paint(a, src.a, maps, sex, s);
  auto cut = [&](const Pic& a, int y0, int h) { std::vector<uint8_t> q(128 * h * 3); for (int y = 0; y < h; ++y) memcpy(&q[y * 128 * 3], &a.px[(y0 + y) * N * 3], 128 * 3); return packPalette(q, 128, h); };
  const Canvas small_{N, N, 1, 1, 0}; Pic seen = a; if (!usual) hairline(seen.px.data(), src.a.hair.data(), src.a.keep.data(), small_, sex, s); earFur(seen.px.data(), src.a.hair.data(), small_, sex, s.ear); claws(seen.px.data(), src.a.hair.data(), small_, sex, s); makeup(seen.px.data(), small_, sex, s.paint); if (s.eyes.own()) look(seen, src.a.keep, small_, sex, s.eyes);
  if (big || (!usual && s.size > 1)) { deepen(src, d); if (isSoft(s.pattern) && !src.large.px.empty()) { Ramp& r = src.softL[s.pattern - kBorn]; if (!r.ok()) r = ramp(d + "large\\", sex, face, s.pattern - kBorn, 2); } }
  if (!usual && s.size > 1) {      // body and face at that size, a strip at a time: the whole at once takes too much room
    const int S = s.size, W = N * S; Pic all, head; all.w = head.w = W; all.h = W; head.h = 96 * S; all.px.resize((size_t)W * W * 3); std::vector<uint8_t> low((size_t)128 * S * 64 * S * 3), up((size_t)128 * S * 32 * S * 3);
    for (int y0 = 0; y0 < 160; y0 += 32) { Pic plain; drawn(maps, src, s, sex, {W, 32 * S, (double)S, (double)S, (double)y0}, kAll, &plain); memcpy(&all.px[(size_t)y0 * S * W * 3], plain.px.data(), plain.px.size()); }
    for (int y0 = 160; y0 < N; y0 += 32) { Pic plain, q = drawn(maps, src, s, sex, {W, 32 * S, (double)S, (double)S, (double)y0}, kAll, &plain); memcpy(&all.px[(size_t)y0 * S * W * 3], plain.px.data(), plain.px.size());
      q = drawn(maps, src, s, sex, {128 * S, 32 * S, (double)S, (double)S, (double)y0}, kFaceArea); memcpy(y0 < 192 ? up.data() : &low[(size_t)(y0 - 192) * S * 128 * S * 3], q.px.data(), q.px.size()); }
    if (!body && !write(to + f.skin, packPalette(all.px, W, W))) return false;
    if (!write(to + f.low, packPalette(low, 128 * S, 64 * S)) || !write(to + f.up, packPalette(up, 128 * S, 32 * S))) return false;
  } else if (!write(to + f.low, cut(seen, 192, 64)) || !write(to + f.up, cut(seen, 160, 32))) return false;
  if ((big && !write(to + f.big, ::look::packBlp(sharp(maps, src, s, sex).px, kBig, kBig, {})))) return false;
  if (body) return true;      // only the face is new
  if (exists(to + f.extra)) return s.size > 1 || write(to + f.skin, packPalette(a.px, N, N));
  Pic x = src.extra; double mane[3]; rgb(s.colour[kMane], mane);
  for (int i = 0; i < N * N; ++i) shade(mane, src.b.hair[i], &x.px[i * 3], 0);
  ruff(a, src.a.keep, src.b.hair, s, sex, x);
  return write(to + f.extra, packPalette(x.px, N, N)) && (s.size > 1 || write(to + f.skin, packPalette(a.px, N, N)));
}

// ---- the thread that makes them, one after another
// The client copies underwear as it is, without see-through edges: so each picture has the fur around the cloth in it. fur: the usual one, for those without a pattern
inline std::string clothName(const Skin& s, int sex, int fur, int top) {
  char b[64]; const Cloth& c = s.cloth[top]; std::string n; if (s.pattern < 0) { snprintf(b, sizeof b, "%s%cu%02d", c.kind ? "s4" : "u1", sex ? 'f' : 'm', fur); n = b; } else n = name(s, sex);      // "u1": stay for good, see tidy()
  if (c.kind) snprintf(b, sizeof b, "_%c%d_%06X_%06X.blp", top ? 't' : 'b', c.kind, c.colour[0] & 0xFFFFFF, c.colour[1] & 0xFFFFFF); else snprintf(b, sizeof b, "_%c0.blp", top ? 't' : 'b');
  return n + b;
}
inline bool makeCloth(const std::string& from, const std::string& to, const Skin& s, int sex, int fur) {
  const std::string d = from + (sex ? "female\\" : "male\\"); char f[24]; snprintf(f, sizeof f, "skin%02d.blp", fur); Pic body;
  for (int top = 0; top < 1 + sex; ++top) {
    std::string n = to + clothName(s, sex, fur, top); if (exists(n)) continue;
    if (!body.w && (!readBlp(s.pattern < 0 ? d + f : to + files(s, sex, 0).skin, body) || body.w != N * s.size || body.h != N * s.size)) return false;
    const char* leather = top ? "torso.blp" : "pelvis.blp"; const int S = s.size, w = 128 * S, h = 64 * S; Pic p; int G = 1;      // G: how large it is already
    if (S > 1 && g_deep && !s.cloth[top].kind && readBlp(d + "large\\" + leather, p) && !p.alpha.empty() && p.w == 256 && p.h == 128) G = 2;
    else if (!readBlp(d + leather, p) || p.alpha.empty() || p.w != 128 || p.h != 64) return false;
    if (s.cloth[top].kind) sew(p, s.cloth[top]);
    if (S > G) {      // smooth between the pixels, its see-through part doesn't count
      Pic g; g.w = w; g.h = h; g.px.resize((size_t)w * h * 3); g.alpha.resize((size_t)w * h); const Canvas z{w, h, (double)S / G, (double)S / G, 0}; const Area all{0, 0, 128 * G, 64 * G}; const auto a = enlarge([&](int x, int y) { return p.alpha[y * 128 * G + x] / 255.; }, z, all);
      for (int c = 0; c < 3; ++c) { const auto v = enlarge([&](int x, int y) { return p.px[(y * 128 * G + x) * 3 + c] * p.alpha[y * 128 * G + x] / 255.; }, z, all); for (int i = 0; i < w * h; ++i) g.px[i * 3 + c] = a[i] > .004f ? (uint8_t)std::clamp(v[i] / a[i] + .5f, 0.f, 255.f) : 0; }
      for (int i = 0; i < w * h; ++i) g.alpha[i] = (uint8_t)std::clamp(a[i] * 255 + .5f, 0.f, 255.f); p = std::move(g);
    }
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { int i = y * w + x, a = p.alpha[i]; const uint8_t* q = &body.px[(((top ? 0 : 96) * S + y) * N * S + w + x) * 3]; for (int c = 0; c < 3; ++c) p.px[i * 3 + c] = (uint8_t)((p.px[i * 3 + c] * a + q[c] * (255 - a) + 127) / 255); }
    if (!write(n, packPalette(p.px, w, h))) return false;
  }
  return true;
}
struct Maker {
  std::mutex lock; std::condition_variable wake; std::deque<Job> jobs; std::map<std::string, int> state;      // by code, body and face: 0 waiting, 1 there, 2 failed
  Maps maps; std::string from, to; bool running = false; std::atomic<int> made{0}, failed{0};
  int ask(const std::string& key, const Job& j) {
    std::lock_guard<std::mutex> g(lock); auto it = state.find(key); if (it != state.end()) return it->second;
    if (jobs.size() > 100) return 0;
    if (state.size() > 5000) state.clear();
    state[key] = 0; jobs.push_back(j); if (!running) running = true, std::thread([this] { run(); }).detach(); wake.notify_one(); return 0;
  }
  void run() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); CreateDirectoryA(to.c_str(), nullptr);
    for (;;) {
      Job j; { std::unique_lock<std::mutex> g(lock); wake.wait(g, [this] { return !jobs.empty(); }); j = jobs.front(); jobs.pop_front(); }
      bool ok = j.work ? j.work() : make(maps, from, to, j.skin, j.sex, j.face, j.fur, j.big) && makeCloth(from, to, j.skin, j.sex, j.fur); ++(ok ? made : failed);
      std::lock_guard<std::mutex> g(lock); state[j.code] = ok ? 1 : 2;
    }
  }
};
inline Maker maker;
// The light of the eyes, for Eyes_Glow.m2: 64 x 64, black where there is none
inline std::string glowBlp(uint32_t colour) {
  constexpr int W = 64; std::vector<uint8_t> px(W * W * 3); double c[3]; rgb(colour, c);
  for (int y = 0; y < W; ++y) for (int x = 0; x < W; ++x) { double u = (x + .5) / W * 2 - 1, v = (y + .5) / W * 2 - 1, r = std::hypot(u, v), fade = std::max(0., 1 - r), halo = fade * fade * .75, streak = std::max(0., 1 - std::hypot(u * 1.05, v * 5)) * .30, core = std::max(0., 1 - r * 5) * .55; for (int j = 0; j < 3; ++j) px[(y * W + x) * 3 + j] = (uint8_t)std::min(255., c[j] * (halo + streak) + (c[j] * .5 + 127) * core); }
  return packPalette(px, W, W);
}
// Those not made anew for two weeks, large ones for three days, go, at the start of the game: trying colours leaves many behind. Only our own names.
// "s1" are those of 0.8.0, "s2" of the betas of 0.9.0, "s3" of 0.9.0: all of them go. Count on when a pattern or the way of drawing changes, or old pictures are shown again
inline int tidy(const std::string& dir) {
  int n = 0; for (const char* old : {"s1*.blp", "s2*.blp", "s3*.blp", "s4*.blp"}) {
  WIN32_FIND_DATAA f; HANDLE h = FindFirstFileA((dir + old).c_str(), &f); if (h == INVALID_HANDLE_VALUE) continue;
  FILETIME now; GetSystemTimeAsFileTime(&now); auto t = [](const FILETIME& v) { return (uint64_t)v.dwHighDateTime << 32 | v.dwLowDateTime; };
  do { if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (old[1] < '4' || t(now) > t(f.ftLastWriteTime) + (f.nFileSizeLow > 200000 ? 3 : 14) * 864000000000ull)) n += DeleteFileA((dir + f.cFileName).c_str()) != 0; } while (FindNextFileA(h, &f)); FindClose(h); }
  return n;
}
}  // namespace skins
