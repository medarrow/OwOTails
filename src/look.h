// A tail's look: the code it is shared as, and the fur texture made from it. No client code in here.
//
// Code: "T1:" + hex digits: shape 1, pattern 1, three colours of 6, then length, thickness, height, depth, tilt and
// floppiness of 2 each (00-FF across the ranges in kRange), and what it does when sitting or lying down, 1: 0 nothing,
// 1 curls around the right side, 2 the left; then when it shows, 1: 0 always, 1 in combat, 2 never (only the ears). 37 characters; without the
// last one it always shows. Two more, 39, if the bushiness is not the usual 80. One more, 40, if it wags other than now and
// then: 1 often, 2 only when somebody uses an emote, 3 never. Six more, 46, with ears: shape 1 (0 none), markings 1 (+4: the character's
// own ears are hidden), size 2, spread 2. Eight more, 54, if the ears were moved: height, position (back to front), turn and tilt, 2 each.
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

struct Shape { const char* file; float radius, tuft; };
// tuft: how much of the way from the middle to the edge of a collar is its standing out (0: no collars)
constexpr Shape kShapes[] = {{"BigCat", .088f, .21f}, {"Cat", .042f, .25f}, {"Fox", .115f, .35f}, {"Wolf", .09f, .37f}, {"Curl", .08f, .33f},
                             {"Squirrel", .125f, .30f}, {"Rat", .026f, 0}, {"Lizard", .088f, 0}, {"Bunny", .078f, .20f}, {"Deer", .048f, .30f}, {"Scorpion", .09f, 0}, {"Worgen", .076f, .34f}};
// Ears: where on the head (degrees from the top), which way they point, and how far they open sideways.
struct Ear { const char* file; float place, point, yaw; };
constexpr Ear kEars[] = {{"", 0, 0, 0}, {"Cat", 38, 24, 18}, {"Fox", 34, 20, 15}, {"Wolf", 38, 27, 20}, {"Bunny", 20, 8, 12}, {"Mouse", 46, 38, 8}, {"Floppy", 50, 42, 35}, {"Deer", 55, 62, 30}, {"SnowLeopard", 48, 36, 14}, {"Mishi", 48, 36, 14}};
constexpr int kMishiEar = 9;     // has cuffs, whose colours are at the bottom of its texture
constexpr int kEarCount = sizeof kEars / sizeof *kEars, kMarks = 4;
constexpr int kRests = 3;
// How each shape wags: beats per second, degrees to each side, how much of it only the tip does.
constexpr double kWag[][3] = {{.9, 26, .8}, {1.2, 26, .8}, {2.2, 28, .4}, {2.6, 30, .3}, {2.8, 22, .3}, {2.4, 12, .7}, {1.2, 24, .7}, {.8, 22, .6}, {5, 14, 0}, {4.5, 20, 0}, {.5, 12, .8}, {2.2, 26, .5}};

// Shapes and patterns made for one character. Nobody else can wear them.
inline bool allowed(int shape, int pattern, const char* name) { return (shape != 10 && pattern != 8) || (name && !strcmp(name, "Notivy")); }
// Does this model have tufts of fur that can stand out? All furry low-poly ones, and of the smooth ones only the worgen's.
inline bool tufted(int shape, bool hd) { return kShapes[shape].tuft > 0 && (!hd || shape == 11); }
inline bool bare(int shape) { return shape == 6 || shape == 7; }   // rat, lizard: skin instead of fur
constexpr int kShapeCount = sizeof kShapes / sizeof *kShapes, kPatterns = 10;
constexpr float kRange[6][2] = {{.5f, 1.6f}, {.5f, 1.6f}, {-.2f, .2f}, {-.15f, .15f}, {-45, 45}, {0, 1}};

struct Look {
  int shape = 0, pattern = 4;
  uint32_t colour[3] = {0xCEC8BE, 0xEEEBE4, 0x343032};   // main, second, markings
  int ear = 0, mark = 0, earSize = 128, earSpread = 128, earMove[4] = {128, 128, 128, 128}; // earMove: height, position, turn, tilt; ear: 0 none; mark: 0 plain, 1 tipped, 2 edged, 3 spotted
  bool bare = false;                                     // without the character's own ears
  int rest = 1, when = 0, bushy = 128, wag = 0;          // bushy: 0 no tufts, 1-255 flat to wide open, 128 as drawn
  float v[6] = {1, 1, 0, 0, 0, .5f};                     // length, thickness, height, depth (yards), tilt (degrees), floppiness
};

inline bool parse(const char* s, Look& o) {
  size_t n = s ? strlen(s) : 0;
  if ((n != 36 && n != 37 && n != 39 && n != 40 && n != 46 && n != 54) || strncmp(s, "T1:", 3)) return false;
  uint8_t d[51] = {};
  for (int i = 0; i < (int)n - 3; ++i) {
    char c = s[3 + i];
    if (c >= '0' && c <= '9') d[i] = c - '0'; else if (c >= 'A' && c <= 'F') d[i] = c - 'A' + 10; else if (c >= 'a' && c <= 'f') d[i] = c - 'a' + 10; else return false;
  }
  Look l;
  l.shape = d[0]; l.pattern = d[1];
  if (l.shape >= kShapeCount || l.pattern >= kPatterns || (l.rest = d[32]) >= kRests || (l.when = d[33]) > 2) return false;
  for (int c = 0; c < 3; ++c) { l.colour[c] = 0; for (int i = 0; i < 6; ++i) l.colour[c] = l.colour[c] << 4 | d[2 + c * 6 + i]; }
  for (int i = 0; i < 6; ++i) l.v[i] = kRange[i][0] + (kRange[i][1] - kRange[i][0]) * (d[20 + i * 2] * 16 + d[21 + i * 2]) / 255;
  if (n >= 39) l.bushy = d[34] * 16 + d[35];
  if ((l.wag = d[36]) > 3) return false;
  if (n >= 46) {
    if ((l.ear = d[37]) >= kEarCount || (l.mark = d[38] & 3) >= kMarks || d[38] > 7) return false;
    l.bare = d[38] & 4;
    l.earSize = d[39] * 16 + d[40]; l.earSpread = d[41] * 16 + d[42];
    if (n == 54) for (int i = 0; i < 4; ++i) l.earMove[i] = d[43 + i * 2] * 16 + d[44 + i * 2];
  }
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
  char b[64]; int n = snprintf(b, sizeof b, "T1:%X%X%06X%06X%06X", l.shape, l.pattern, l.colour[0], l.colour[1], l.colour[2]);
  for (int i = 0; i < 6; ++i) n += snprintf(b + n, sizeof b - n, "%02X", (int)std::lround(std::clamp((l.v[i] - kRange[i][0]) / (kRange[i][1] - kRange[i][0]), 0.f, 1.f) * 255));
  n += snprintf(b + n, sizeof b - n, "%d%d", l.rest, l.when); if (l.bushy != 128 || l.wag || l.ear) n += snprintf(b + n, sizeof b - n, "%02X", l.bushy);
  if (l.wag || l.ear) n += snprintf(b + n, sizeof b - n, "%d", l.wag);
  if (l.ear) n += snprintf(b + n, sizeof b - n, "%X%X%02X%02X", l.ear, l.mark + (l.bare ? 4 : 0), l.earSize, l.earSpread);
  bool moved = false; for (int m : l.earMove) moved |= m != 128;
  if (l.ear && moved) for (int m : l.earMove) n += snprintf(b + n, sizeof b - n, "%02X", m);
  return b;
}

// ---- automatic look: from race and sex ("HumanMale"), class, skin, hair colour and name. All of that is known to every
// client that sees the character, so everybody works out the same tail and nothing has to be sent. That only holds while
// everybody has the same tables and rules: any change here, or to the species' codes, gives people another tail until all have updated.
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
inline bool automatic(const char* model, int cls, int skin, int hair, const char* name, Look& l) {
  const AutoBody* b = autoBody(model); if (!b) return false;
  const char* pool[8]; int n = 0; for (const char* c : b->species) if (c) pool[n++] = c;
  if (n > 1 && cls > 0 && cls < 12) for (const char* c : kClassTails[cls]) if (c) pool[n++] = c;   // tauren keep the tail they have
  uint32_t k = 2166136261u; for (const char* p = name ? name : ""; *p; ++p) k = (k ^ (uint8_t)*p) * 16777619u;
  Look o; if (!n || !parse(pool[(k >> 8) % n], o) || !match(model, skin, hair, o)) return false;
  // a little longer or shorter, thinner or fuller than the next one
  o.v[0] *= .92f + .16f * (k >> 12 & 15) / 15; o.v[1] *= .92f + .16f * (k >> 18 & 15) / 15;
  parse(encode(o).c_str(), l); return true;   // exactly what its code says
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
// The ears' texture: left half the outside, right half the inside, from the base (top) to the tip.
inline std::string earKey(const Look& l) { char b[48]; snprintf(b, sizeof b, "ear2_%s%d_%06X_%06X_%06X", l.ear == kMishiEar ? "m" : "", l.mark, l.colour[0], l.colour[1], l.mark ? l.colour[2] : 0); return b; }
inline std::string earBlp(const uint8_t* coat, const Look& l) {
  std::vector<uint8_t> px(kW * kH * 3); uint32_t inner = mix(l.colour[1], 0xF0A8A0, .42);
  auto soft = [](double a, double b, double x) { x = std::clamp((x - a) / (b - a), 0., 1.); return x * x * (3 - 2 * x); };
  for (int y = 0; y < kH; ++y) for (int x = 0; x < kW; ++x) {
    int i = y * kW + x, h = kW / 2; bool inside = x >= h; double u = std::fabs((x % h + .5) / h * 2 - 1), t = (y + .5) / kH;
    if (l.ear == kMishiEar && (t /= .85) > 1.01) {     // silver, red, blue, green
      static const int k[4][3] = {{196, 198, 206}, {214, 58, 52}, {44, 124, 214}, {70, 176, 62}}; for (int c = 0; c < 3; ++c) px[i * 3 + c] = (uint8_t)k[x * 4 / kW][c]; continue;
    }
    double fur = coat[i * 3 + 1] / 128., rough = (fur - .85) * .35, in = inside ? 1 - soft(.62, .80, u + rough) : 0; in *= 1 - soft(.80, .95, t + rough);
    double mark = l.mark == 1 ? soft(.60, .72, t + rough) : l.mark == 2 ? soft(.80, .92, std::max(u, t) + rough) : 0;
    double rim = 0; if (l.mark == 3) {      // pale edges, and spots on the back
      double s = (x % h + .5) / h * 2 - 1; auto spot = [&](double a, double b, double r) { return 1 - soft(r * .8, r * 1.2, std::hypot(s - a, (t - b) * 1.1) + rough * .4); };
      rim = inside ? 1 : soft(.66, .80, std::max(u, t) + rough); if (!inside) mark = std::max({spot(.1, .24, .26), spot(-.22, .48, .12), spot(.2, .55, .09), spot(-.05, .64, .07)});
    }
    double shade = fur * (1 - in) + (.92 + .12 * t) * (.86 + .2 * u) * in; if (!inside) shade *= .92 + .1 * t;
    for (int c = 0; c < 3; ++c) {
      int s = 16 - c * 8; double v = ((l.colour[0] >> s & 255) * (1 - rim) + (l.colour[1] >> s & 255) * rim) * (1 - in) + (inner >> s & 255) * in; v = v * (1 - mark) + (l.colour[2] >> s & 255) * mark;
      px[i * 3 + c] = (uint8_t)std::clamp(v * shade, 0., 255.);
    }
  }
  return packBlp(px, kW, kH);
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
