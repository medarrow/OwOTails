// A tail's look: the code it is shared as, and the fur texture made from it. No client code in here.
//
// Code: "T1:" + hex digits: shape 1, pattern 1, three colours of 6, then length, thickness, height, depth, tilt and
// floppiness of 2 each (00-FF across the ranges in kRange), and what it does when sitting or lying down, 1: 0 nothing,
// 1 curls around the right side, 2 the left; then when it shows, 1: 0 always, 1 in combat. 37 characters; without the
// last one it always shows. Two more, 39, if the bushiness is not the usual 80.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "auto_table.h"

namespace look {

struct Shape { const char* file; float radius, tuft; };   // same order and radii as SHAPES in tools/make_tail.py
// tuft: how much of the way from the middle to the edge of a collar is its standing out (0: no collars)
constexpr Shape kShapes[] = {{"BigCat", .088f, .21f}, {"Cat", .042f, .25f}, {"Fox", .115f, .35f}, {"Wolf", .09f, .37f}, {"Curl", .08f, .33f},
                             {"Squirrel", .125f, .30f}, {"Rat", .026f, 0}, {"Lizard", .088f, 0}, {"Bunny", .078f, .20f}, {"Deer", .048f, .30f}, {"Scorpion", .09f, 0}};
constexpr int kRests = 3;
// Shapes and patterns made for one character. Nobody else can wear them.
inline bool allowed(int shape, int pattern, const char* name) { return (shape != 10 && pattern != 8) || (name && !strcmp(name, "Notivy")); }
inline bool bare(int shape) { return shape == 6 || shape == 7; }   // rat, lizard: skin instead of fur
constexpr int kShapeCount = sizeof kShapes / sizeof *kShapes, kPatterns = 9;
constexpr float kRange[6][2] = {{.5f, 1.6f}, {.5f, 1.6f}, {-.2f, .2f}, {-.15f, .15f}, {-45, 45}, {0, 1}};

struct Look {
  int shape = 0, pattern = 4;
  uint32_t colour[3] = {0xCEC8BE, 0xEEEBE4, 0x343032};   // main, second, markings
  int rest = 1, when = 0, bushy = 128;                   // bushy: 0 no tufts, 1-255 flat to wide open, 128 as drawn
  float v[6] = {1, 1, 0, 0, 0, .5f};                     // length, thickness, height, depth (yards), tilt (degrees), floppiness
};

inline bool parse(const char* s, Look& o) {
  size_t n = s ? strlen(s) : 0;
  if ((n != 36 && n != 37 && n != 39) || strncmp(s, "T1:", 3)) return false;
  uint8_t d[36] = {};
  for (int i = 0; i < (int)n - 3; ++i) {
    char c = s[3 + i];
    if (c >= '0' && c <= '9') d[i] = c - '0'; else if (c >= 'A' && c <= 'F') d[i] = c - 'A' + 10; else if (c >= 'a' && c <= 'f') d[i] = c - 'a' + 10; else return false;
  }
  Look l;
  l.shape = d[0]; l.pattern = d[1];
  if (l.shape >= kShapeCount || l.pattern >= kPatterns || (l.rest = d[32]) >= kRests || (l.when = d[33]) > 1) return false;
  for (int c = 0; c < 3; ++c) { l.colour[c] = 0; for (int i = 0; i < 6; ++i) l.colour[c] = l.colour[c] << 4 | d[2 + c * 6 + i]; }
  for (int i = 0; i < 6; ++i) l.v[i] = kRange[i][0] + (kRange[i][1] - kRange[i][0]) * (d[20 + i * 2] * 16 + d[21 + i * 2]) / 255;
  if (n == 39) l.bushy = d[34] * 16 + d[35];
  o = l; return true;
}
// How far out the edges of the collars go, 1 as drawn.
inline float tuftReach(const Look& l) {
  float open = l.bushy < 128 ? .15f + .85f * (l.bushy - 1) / 127 : 1 + 1.2f * (l.bushy - 128) / 127;
  return 1 + (open - 1) * kShapes[l.shape].tuft;
}

inline std::string textureKey(const Look& l) {
  // the 2 is the version of the drawing: count it up when coats.bin changes, or old files keep being used
  char b[48]; snprintf(b, sizeof b, "%s2_%d_%06X_%06X_%06X", bare(l.shape) ? "skin" : "fur", l.pattern, l.colour[0], l.colour[1], l.colour[2]); return b;
}

inline std::string encode(const Look& l) {
  char b[48]; int n = snprintf(b, sizeof b, "T1:%X%X%06X%06X%06X", l.shape, l.pattern, l.colour[0], l.colour[1], l.colour[2]);
  for (int i = 0; i < 6; ++i) n += snprintf(b + n, sizeof b - n, "%02X", (int)std::lround(std::clamp((l.v[i] - kRange[i][0]) / (kRange[i][1] - kRange[i][0]), 0.f, 1.f) * 255));
  n += snprintf(b + n, sizeof b - n, "%d%d", l.rest, l.when); if (l.bushy != 128) snprintf(b + n, sizeof b - n, "%02X", l.bushy); return b;
}

// ---- automatic look: from the body's model ("HumanMale"), its skin and hair colour, and the name. The same for every viewer.
inline uint32_t mix(uint32_t a, uint32_t b, double t) {
  uint32_t o = 0; for (int s = 16; s >= 0; s -= 8) o |= (uint32_t)((a >> s & 255) * (1 - t) + (b >> s & 255) * t + .5) << s; return o;
}
inline double light(uint32_t c) { return ((c >> 16) * .3 + (c >> 8 & 255) * .59 + (c & 255) * .11) / 255; }
inline const AutoBody* autoBody(const char* model) { for (const AutoBody& b : kAuto) if (!_stricmp(b.model, model)) return &b; return nullptr; }
// Gives a tail the character's own colours: fur follows the hair, bare tails and tauren the skin. False: nothing known.
inline bool match(const char* model, int skin, int hair, Look& l) {
  const AutoBody* b = autoBody(model); if (!b) return false;
  uint32_t s = skin >= 0 && skin < b->skins ? b->skin[skin] : 0xFFFFFFFF, h = hair >= 0 && hair < b->hairs ? b->hair[hair] : 0xFFFFFFFF;
  bool skinny = bare(l.shape) || !_strnicmp(model, "Tauren", 6);
  uint32_t c = skinny ? s : h; if (c == 0xFFFFFFFF) c = skinny ? h : s; if (c == 0xFFFFFFFF) return false;
  l.colour[0] = c; l.colour[1] = mix(c, 0xF6F0E6, light(c) > .75 ? .85 : .65);
  l.colour[2] = light(c) < .16 ? mix(c, 0xB0A8A0, .45) : mix(c, 0x0C0A0C, .68);   // black fur gets paler markings, or they'd vanish
  return true;
}
inline bool automatic(const char* model, int skin, int hair, const char* name, Look& l) {
  const AutoBody* b = autoBody(model); if (!b) return false;
  int n = 0; while (n < 4 && b->species[n]) ++n;
  uint32_t k = 2166136261u; for (const char* p = name ? name : ""; *p; ++p) k = (k ^ (uint8_t)*p) * 16777619u;
  Look o; if (!n || !parse(b->species[(k >> 8) % n], o) || !match(model, skin, hair, o)) return false;
  l = o; return true;
}

// ---- texture: the pattern (second colour, marking, shade per pixel) mixed with the colours, as a DXT1 BLP. Fur also has
// cut-outs (DXT3): the collars of a low-poly tail use them for their ragged edge, the solid parts ignore them.
constexpr int kW = 128, kH = 256;

inline void dxt(const std::vector<uint8_t>& px, const std::vector<uint8_t>& alpha, int w, int h, std::string& out) {
  for (int by = 0; by < h; by += 4)
    for (int bx = 0; bx < w; bx += 4) {
      if (!alpha.empty()) {      // whole or gone: averaged edges would thin the locks out in the distance
        uint8_t a[8] = {};
        for (int i = 0; i < 16; ++i) if (alpha[std::min(by + i / 4, h - 1) * w + std::min(bx + i % 4, w - 1)] >= 128) a[i / 2] |= i & 1 ? 0xF0 : 0x0F;
        out.append(reinterpret_cast<char*>(a), 8);
      }
      uint8_t c[16][3]; int lo = 0, hi = 0, best[2] = {1 << 30, -1};
      for (int i = 0; i < 16; ++i) {
        int x = std::min(bx + i % 4, w - 1), y = std::min(by + i / 4, h - 1);
        memcpy(c[i], &px[(y * w + x) * 3], 3);
        int l = c[i][0] * 3 + c[i][1] * 6 + c[i][2];
        if (l < best[0]) best[0] = l, lo = i;
        if (l > best[1]) best[1] = l, hi = i;
      }
      auto pack = [](const uint8_t* p) { return (uint16_t)((p[0] * 31 + 127) / 255 << 11 | (p[1] * 63 + 127) / 255 << 5 | (p[2] * 31 + 127) / 255); };
      uint16_t a = pack(c[hi]), b = pack(c[lo]);
      if (a < b) std::swap(a, b);
      uint32_t bits = 0;
      if (a != b) {
        int e[4][3]; auto open = [](uint16_t v, int* o) { o[0] = (v >> 11) * 255 / 31; o[1] = (v >> 5 & 63) * 255 / 63; o[2] = (v & 31) * 255 / 31; };
        open(a, e[0]); open(b, e[1]);
        for (int k = 0; k < 3; ++k) e[2][k] = (2 * e[0][k] + e[1][k]) / 3, e[3][k] = (e[0][k] + 2 * e[1][k]) / 3;
        for (int i = 0; i < 16; ++i) {
          int bi = 0, bd = 1 << 30;
          for (int j = 0; j < 4; ++j) { int d = 0; for (int k = 0; k < 3; ++k) d += (c[i][k] - e[j][k]) * (c[i][k] - e[j][k]); if (d < bd) bd = d, bi = j; }
          bits |= bi << (i * 2);
        }
      }
      out.append(reinterpret_cast<char*>(&a), 2); out.append(reinterpret_cast<char*>(&b), 2); out.append(reinterpret_cast<char*>(&bits), 4);
    }
}

inline std::string packBlp(std::vector<uint8_t> px, int width, int height, std::vector<uint8_t> alpha = {});
// The light textures of a storm tail, in the colour of the markings: glow = the cracks alone, else a bolt's glow and core.
inline std::string lightBlp(const uint8_t* mask, uint32_t colour, bool glow) {
  int W = glow ? kW : 16, H = glow ? kH : 16; std::vector<uint8_t> px(W * H * 3);
  for (int i = 0; i < W * H; ++i) {
    double x = std::fabs((i % W + .5) / W * 2 - 1), core = std::max(0., 1 - x * 3.2), halo = std::max(0., 1 - x * 1.08); halo *= halo;
    if (glow) halo = mask[i * 3 + 1] / 255. * .85, core = halo * halo * .12;
    for (int c = 0; c < 3; ++c) { double k = colour >> (16 - c * 8) & 255; k *= c == 2 ? 1 : glow ? (c ? .5 : .24) : c ? .72 : .55; px[i * 3 + c] = (uint8_t)std::min(255., k * halo + 255 * core); }
  }
  return packBlp(px, W, H);
}

// coat: the Coat layers of coats.bin (solid, painted fur, skin); a bone tail has its own drawing and uses none.
inline std::string makeBlp(const uint8_t* mask, const uint8_t* coat, const Look& l) {
  bool bone = l.pattern == 8, skin = bare(l.shape); std::vector<uint8_t> px(kW * kH * 3), alpha;
  if (!bone && !skin) for (int i = 0; i < kW * kH; ++i) alpha.push_back(coat[i * 3]);
  for (int i = 0; i < kW * kH; ++i) {
    int a = mask[i * 3], k = mask[i * 3 + 1], sh = mask[i * 3 + 2]; if (!bone) sh = sh * coat[i * 3 + (skin ? 2 : 1)] / 128;
    for (int c = 0; c < 3; ++c) {
      int s = 16 - c * 8, m0 = l.colour[0] >> s & 255, m1 = l.colour[1] >> s & 255, m2 = l.colour[2] >> s & 255;
      int v = (m0 * (255 - a) + m1 * a) / 255; v = (v * (255 - k) + m2 * k) / 255;
      px[i * 3 + c] = (uint8_t)std::min(255, v * sh / 128);
    }
  }
  return packBlp(px, kW, kH, alpha);
}

inline std::string packBlp(std::vector<uint8_t> px, int width, int height, std::vector<uint8_t> alpha) {
  std::string data; uint32_t ofs[16] = {}, size[16] = {}; int w = width, h = height;
  for (int m = 0; m < 16; ++m) {
    ofs[m] = 1172 + (uint32_t)data.size(); dxt(px, alpha, w, h, data); size[m] = 1172 + (uint32_t)data.size() - ofs[m];
    if (w == 1 && h == 1) break;
    int nw = std::max(1, w / 2), nh = std::max(1, h / 2); std::vector<uint8_t> q(nw * nh * 3);
    for (int y = 0; y < nh; ++y) for (int x = 0; x < nw; ++x) for (int c = 0; c < 3; ++c) {
      int x2 = std::min(x * 2 + 1, w - 1), y2 = std::min(y * 2 + 1, h - 1);
      q[(y * nw + x) * 3 + c] = (uint8_t)((px[(y * 2 * w + x * 2) * 3 + c] + px[(y * 2 * w + x2) * 3 + c] + px[(y2 * w + x * 2) * 3 + c] + px[(y2 * w + x2) * 3 + c]) / 4);
    }
    if (!alpha.empty()) {
      std::vector<uint8_t> n(nw * nh);
      for (int y = 0; y < nh; ++y) for (int x = 0; x < nw; ++x) {
        int x2 = std::min(x * 2 + 1, w - 1), y2 = std::min(y * 2 + 1, h - 1);
        n[y * nw + x] = (uint8_t)((alpha[y * 2 * w + x * 2] + alpha[y * 2 * w + x2] + alpha[y2 * w + x * 2] + alpha[y2 * w + x2] + 2) / 4);
      }
      alpha.swap(n);
    }
    px.swap(q); w = nw; h = nh;
  }
  uint32_t head[37] = {}; memcpy(head, "BLP2", 4);
  head[1] = 1; head[2] = alpha.empty() ? 0x01000002 : 0x01010802;   // DXT1 without alpha, or DXT3; with mipmaps
  head[3] = width; head[4] = height; memcpy(head + 5, ofs, 64); memcpy(head + 21, size, 64);
  return std::string(reinterpret_cast<char*>(head), 148) + std::string(1024, '\0') + data;
}

}  // namespace look
