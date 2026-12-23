// A tail's look: the code it is shared as, and the fur texture made from it. No client code in here.
//
// Code: "T1:" + hex digits: shape 1, pattern 1, three colours of 6, then length, thickness, height, depth, tilt and
// floppiness of 2 each (00-FF across the ranges in kRange), and what it does when sitting or lying down, 1: 0 nothing,
// 1 curls around the right side, 2 the left. 36 characters.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace look {

struct Shape { const char* file; float radius; };   // same order and radii as SHAPES in tools/make_tail.py
constexpr Shape kShapes[] = {{"BigCat", .088f}, {"Cat", .042f}, {"Fox", .115f}, {"Wolf", .09f}, {"Curl", .08f},
                             {"Squirrel", .125f}, {"Rat", .026f}, {"Lizard", .088f}, {"Bunny", .078f}, {"Deer", .048f}};
constexpr int kRests = 3;
constexpr int kShapeCount = sizeof kShapes / sizeof *kShapes, kPatterns = 8;
constexpr float kRange[6][2] = {{.5f, 1.6f}, {.5f, 1.6f}, {-.2f, .2f}, {-.15f, .15f}, {-45, 45}, {0, 1}};

struct Look {
  int shape = 0, pattern = 4;
  uint32_t colour[3] = {0xCEC8BE, 0xEEEBE4, 0x343032};   // main, second, markings
  int rest = 1;
  float v[6] = {1, 1, 0, 0, 0, .5f};                     // length, thickness, height, depth (yards), tilt (degrees), floppiness
};

inline bool parse(const char* s, Look& o) {
  if (!s || strlen(s) != 36 || strncmp(s, "T1:", 3)) return false;
  uint8_t d[33];
  for (int i = 0; i < 33; ++i) {
    char c = s[3 + i];
    if (c >= '0' && c <= '9') d[i] = c - '0'; else if (c >= 'A' && c <= 'F') d[i] = c - 'A' + 10; else if (c >= 'a' && c <= 'f') d[i] = c - 'a' + 10; else return false;
  }
  Look l;
  l.shape = d[0]; l.pattern = d[1];
  if (l.shape >= kShapeCount || l.pattern >= kPatterns || (l.rest = d[32]) >= kRests) return false;
  for (int c = 0; c < 3; ++c) { l.colour[c] = 0; for (int i = 0; i < 6; ++i) l.colour[c] = l.colour[c] << 4 | d[2 + c * 6 + i]; }
  for (int i = 0; i < 6; ++i) l.v[i] = kRange[i][0] + (kRange[i][1] - kRange[i][0]) * (d[20 + i * 2] * 16 + d[21 + i * 2]) / 255;
  o = l; return true;
}

inline std::string textureKey(const Look& l) {
  char b[40]; snprintf(b, sizeof b, "%d_%06X_%06X_%06X", l.pattern, l.colour[0], l.colour[1], l.colour[2]); return b;
}

// ---- texture: the pattern (second colour, marking, shade per pixel) mixed with the colours, as a DXT1 BLP
constexpr int kW = 128, kH = 256;

inline void dxt1(const std::vector<uint8_t>& px, int w, int h, std::string& out) {
  for (int by = 0; by < h; by += 4)
    for (int bx = 0; bx < w; bx += 4) {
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

inline std::string makeBlp(const uint8_t* mask, const Look& l) {
  std::vector<uint8_t> px(kW * kH * 3);
  for (int i = 0; i < kW * kH; ++i) {
    int a = mask[i * 3], k = mask[i * 3 + 1], sh = mask[i * 3 + 2];
    for (int c = 0; c < 3; ++c) {
      int s = 16 - c * 8, m0 = l.colour[0] >> s & 255, m1 = l.colour[1] >> s & 255, m2 = l.colour[2] >> s & 255;
      int v = (m0 * (255 - a) + m1 * a) / 255; v = (v * (255 - k) + m2 * k) / 255;
      px[i * 3 + c] = (uint8_t)std::min(255, v * sh / 128);
    }
  }
  std::string data; uint32_t ofs[16] = {}, size[16] = {}; int w = kW, h = kH;
  for (int m = 0; m < 16; ++m) {
    ofs[m] = 1172 + (uint32_t)data.size(); dxt1(px, w, h, data); size[m] = 1172 + (uint32_t)data.size() - ofs[m];
    if (w == 1 && h == 1) break;
    int nw = std::max(1, w / 2), nh = std::max(1, h / 2); std::vector<uint8_t> q(nw * nh * 3);
    for (int y = 0; y < nh; ++y) for (int x = 0; x < nw; ++x) for (int c = 0; c < 3; ++c) {
      int x2 = std::min(x * 2 + 1, w - 1), y2 = std::min(y * 2 + 1, h - 1);
      q[(y * nw + x) * 3 + c] = (uint8_t)((px[(y * 2 * w + x * 2) * 3 + c] + px[(y * 2 * w + x2) * 3 + c] + px[(y2 * w + x * 2) * 3 + c] + px[(y2 * w + x2) * 3 + c]) / 4);
    }
    px.swap(q); w = nw; h = nh;
  }
  uint32_t head[37] = {}; memcpy(head, "BLP2", 4);
  head[1] = 1; head[2] = 0x01000002;   // DXT, no alpha, DXT1, with mipmaps
  head[3] = kW; head[4] = kH; memcpy(head + 5, ofs, 64); memcpy(head + 21, size, 64);
  return std::string(reinterpret_cast<char*>(head), 148) + std::string(1024, '\0') + data;
}

}  // namespace look
