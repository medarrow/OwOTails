#pragma once
// The Chimera: the head of another of the game's own models on the newer worgen's body. Everything of the game comes from the player's own client: its model is
// read, all but the head is cut away, and what is left is written to our models folder as one of ours (Head_*.m2). assets/heads.bin only says which points are
// the head, and how large and where it sits; .scratch/skins/heads.py makes it. The picture is painted in the colours of the player's fur.
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <string>
#include <vector>
#include "skins.h"
#include "wearears.h"

namespace chimera {
constexpr int kFurSlot = 2, kEyeSlot = 3;               // replaceable textures of ours: the client looks them up by number
struct Seat { float size, move[3]; };
struct Def { std::string name, model, picture; uint32_t bytes = 0, points = 0; int bone = 0; float pivot[3], tall, earZ, earBy; Seat seat[2]; std::string bits; bool has(uint32_t i) const { return i / 8 < bits.size() && (uint8_t)bits[i / 8] >> (i & 7) & 1; } };
inline std::vector<Def> parse(const std::string& d) {
  std::vector<Def> o; if (d.size() < 8 || memcmp(d.data(), "OWOH", 4)) return o; uint32_t n; memcpy(&n, &d[4], 4); size_t at = 8;
  auto text = [&](size_t k) { std::string s(d.data() + at, strnlen(d.data() + at, k)); at += k; return s; }; auto get = [&](void* p, size_t k) { memcpy(p, &d[at], k); at += k; };
  for (uint32_t i = 0; i < n && i < 32 && at + 216 <= d.size(); ++i) { Def e; e.name = text(16); e.model = text(64); e.picture = text(64); get(&e.bytes, 4); get(&e.points, 4); get(&e.bone, 4); get(e.pivot, 12); get(&e.tall, 4); get(&e.earZ, 4); get(&e.earBy, 4); get(e.seat, 32); uint32_t b; get(&b, 4); if (at + b > d.size()) return {}; e.bits.assign(&d[at], b); at += b; o.push_back(e); }
  return o;
}
inline std::string lower(std::string s) { for (char& c : s) c = (char)tolower((unsigned char)c); return s; }

// The head alone, as a model file; "" if this isn't the file it was made for.
inline std::string cut(std::string d, const Def& e) {
  auto u32 = [&](size_t o) -> uint32_t& { return *reinterpret_cast<uint32_t*>(&d[o]); }; auto u16 = [&](size_t o) -> uint16_t& { return *reinterpret_cast<uint16_t*>(&d[o]); };
  if (d.size() != e.bytes || d.size() < 0x144 || memcmp(d.data(), "MD20", 4) || u32(4) != 0x100 || u32(0x44) != e.points || (int)u32(0x34) <= e.bone) return "";
  auto fits = [&](size_t o, size_t n, size_t each) { return o <= d.size() && n <= (d.size() - o) / each; }; const uint32_t nv = u32(0x44), ov = u32(0x48); if (!fits(ov, nv, 0x30) || !fits(u32(0x50), u32(0x4C), 0x2C) || !fits(u32(0x60), u32(0x5C), 16)) return "";
  for (uint32_t v = 0; v < u32(0x4C); ++v) {
    const size_t s = u32(0x50) + v * 0x2C; const uint32_t nl = u32(s), ol = u32(s + 4), nt = u32(s + 8), ot = u32(s + 12), ns = u32(s + 0x18), os = u32(s + 0x1C); if (!fits(ol, nl, 2) || !fits(ot, nt, 2) || !fits(os, ns, 0x20)) return "";
    for (uint32_t i = 0; i < ns; ++i) {
      const size_t x = os + i * 0x20; const uint32_t first = u16(x + 8), n = u16(x + 10); if (first + n > nt) return ""; uint32_t to = first;
      for (uint32_t k = first; k + 2 < first + n; k += 3) { bool in = true; for (int j = 0; j < 3; ++j) { const uint16_t p = u16(ot + (k + j) * 2); if (p >= nl) return ""; in &= e.has(u16(ol + p * 2)); } if (in) for (int j = 0; j < 3; ++j) u16(ot + to++ * 2) = u16(ot + (k + j) * 2); }
      if (to == first && n >= 3) { for (int j = 1; j < 3; ++j) u16(ot + (first + j) * 2) = u16(ot + first * 2); to = first + 3; }      // nothing left: a triangle nobody sees, as an empty piece can't be drawn
      u16(x + 10) = (uint16_t)(to - first);
    }
  }
  for (uint32_t i = 0; i < nv; ++i) { float& z = *reinterpret_cast<float*>(&d[ov + i * 0x30 + 8]); if (z > e.earZ) z = e.earZ + (z - e.earZ) * e.earBy; }
  for (uint32_t i = 0; i < u32(0x5C); ++i) {
    const size_t t = u32(0x60) + i * 16; const uint32_t kind = u32(t), len = u32(t + 8), of = u32(t + 12); std::string n = kind == 0 && len > 1 && fits(of, len, 1) ? lower(std::string(&d[of], len - 1)) : ""; const bool eye = n.size() > 8 && n.substr(n.size() - 8) == "_eye.blp";
    if (kind == 11 || n == lower(e.picture)) u32(t) = kFurSlot, u32(t + 8) = 0; else if (eye) u32(t) = kEyeSlot, u32(t + 8) = 0;
  }
  for (size_t o : {0x114, 0x11C, 0x124, 0x12C, 0x134, 0x13C}) u32(o) = 0;      // no steps to be heard, lights, cameras, ribbons or sparks
  return d;
}

// A picture of the game's: DXT 1, 3 or 5
inline bool readDxt(const std::string& d, skins::Pic& p) {
  uint32_t h[37]; if (d.size() < 148) return false; memcpy(h, d.data(), sizeof h); if (memcmp(d.data(), "BLP2", 4) || h[1] != 1 || (h[2] & 255) != 2 || h[3] > 2048 || h[4] > 2048 || h[3] % 4 || h[4] % 4 || !h[3] || !h[4]) return false;
  const int kind = h[2] >> 16 & 255, block = kind == 0 && (h[2] >> 8 & 255) < 2 ? 8 : 16, w = h[3], hh = h[4]; if (h[5] + (size_t)w / 4 * (hh / 4) * block > d.size()) return false; p.w = w; p.h = hh; p.px.resize((size_t)w * hh * 3); p.alpha.clear(); if (block == 16) p.alpha.resize((size_t)w * hh);
  const uint8_t* q = reinterpret_cast<const uint8_t*>(d.data()) + h[5];
  for (int y = 0; y < hh; y += 4) for (int x = 0; x < w; x += 4, q += block) {
    const uint8_t* b = q + block - 8; const int a = b[0] | b[1] << 8, c = b[2] | b[3] << 8; int col[4][3]; auto open = [](int v, int* o) { o[0] = (v >> 11 & 31) * 255 / 31; o[1] = (v >> 5 & 63) * 255 / 63; o[2] = (v & 31) * 255 / 31; }; open(a, col[0]); open(c, col[1]);
    for (int k = 0; k < 3; ++k) if (block == 16 || a > c) col[2][k] = (2 * col[0][k] + col[1][k]) / 3, col[3][k] = (col[0][k] + 2 * col[1][k]) / 3; else col[2][k] = (col[0][k] + col[1][k]) / 2, col[3][k] = 0;
    const uint32_t bits = b[4] | b[5] << 8 | b[6] << 16 | (uint32_t)b[7] << 24; for (int i = 0; i < 16; ++i) for (int k = 0; k < 3; ++k) p.px[((size_t)(y + i / 4) * w + x + i % 4) * 3 + k] = (uint8_t)col[bits >> 2 * i & 3][k];
    if (block == 16) { uint64_t t = 0; for (int i = 0; i < 6; ++i) t |= (uint64_t)q[2 + i] << 8 * i; for (int i = 0; i < 16; ++i) { int v; if (kind == 7) { const int c = (int)(t >> 3 * i & 7), lo = q[0], hi = q[1]; v = c == 0 ? lo : c == 1 ? hi : lo > hi ? ((8 - c) * lo + (c - 1) * hi) / 7 : c == 6 ? 0 : c == 7 ? 255 : ((6 - c) * lo + (c - 1) * hi) / 5; } else v = (q[i / 2] >> (i & 1) * 4 & 15) * 17; p.alpha[(size_t)(y + i / 4) * w + x + i % 4] = (uint8_t)v; } }
  }
  return true;
}
// Where each point of the picture is on the head: x, y, z; x below -1e8 where it isn't. model: the cut file
inline std::vector<float> places(const std::string& d, int W, int H) {
  auto u32 = [&](size_t o) { uint32_t v; memcpy(&v, &d[o], 4); return v; }; auto u16 = [&](size_t o) { uint16_t v; memcpy(&v, &d[o], 2); return v; }; std::vector<float> P((size_t)W * H * 3, -1e9f);
  const size_t s = u32(0x50), ol = u32(s + 4), ot = u32(s + 12), os = u32(s + 0x1C), ou = u32(s + 0x24), ov = u32(0x48), tex = u32(0x60), look = u32(0x98); const uint32_t nu = u32(s + 0x20), nx = u32(0x5C), nk = u32(0x94);
  for (uint32_t u = 0; u < nu; ++u) {
    const uint32_t piece = u16(ou + u * 0x18 + 4), k = u16(ou + u * 0x18 + 0x10); if (piece >= u32(s + 0x18) || k >= nk || u16(look + k * 2) >= nx || u32(tex + u16(look + k * 2) * 16) != kFurSlot) continue;
    const uint32_t first = u16(os + piece * 0x20 + 8), n = u16(os + piece * 0x20 + 10);
    for (uint32_t t = first; t + 2 < first + n; t += 3) {
      float p[3][3], q[3][2]; for (int j = 0; j < 3; ++j) { const size_t v = ov + u16(ol + u16(ot + (t + j) * 2) * 2) * 0x30u; memcpy(p[j], &d[v], 12); memcpy(q[j], &d[v + 0x20], 8); }
      for (int c = 0; c < 2; ++c) { const float lo = std::floor(std::min({q[0][c], q[1][c], q[2][c]})); for (int j = 0; j < 3; ++j) q[j][c] = (q[j][c] - lo) * (c ? H : W) - .5f; }
      const float D = (q[1][1] - q[2][1]) * (q[0][0] - q[2][0]) + (q[2][0] - q[1][0]) * (q[0][1] - q[2][1]); if (std::fabs(D) < 1e-6f) continue;
      const int x1 = (int)std::floor(std::min({q[0][0], q[1][0], q[2][0]})) - 1, x2 = (int)std::ceil(std::max({q[0][0], q[1][0], q[2][0]})) + 1, y1 = (int)std::floor(std::min({q[0][1], q[1][1], q[2][1]})) - 1, y2 = (int)std::ceil(std::max({q[0][1], q[1][1], q[2][1]})) + 1; if (x2 - x1 > 2 * W || y2 - y1 > 2 * H) continue;
      for (int y = y1; y <= y2; ++y) for (int x = x1; x <= x2; ++x) {
        const float a = ((q[1][1] - q[2][1]) * (x - q[2][0]) + (q[2][0] - q[1][0]) * (y - q[2][1])) / D, b = ((q[2][1] - q[0][1]) * (x - q[2][0]) + (q[0][0] - q[2][0]) * (y - q[2][1])) / D, c = 1 - a - b; if (std::min({a, b, c}) < -.3f) continue;
        float* o = &P[((size_t)((y % H + H) % H) * W + (x % W + W) % W) * 3]; if (o[0] > -1e8f && std::min({a, b, c}) < 0) continue; for (int k = 0; k < 3; ++k) o[k] = a * p[0][k] + b * p[1][k] + c * p[2][k];
      }
    }
  }
  return P;
}
// The head in the colours of a fur: its dark parts in the main one, its pale parts in the belly's; for the leopard with spots. An empty string if there is nothing to paint.
inline std::string paint(const skins::Pic& from, const std::string& model, const Def& e, const skins::Skin& s) {
  if (s.pattern < 0 || from.w < 8) return ""; const int W = from.w * 2, H = from.h * 2, n = W * H; std::vector<uint8_t> px((size_t)n * 3);
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const double u = (x - .5) / 2, v = (y - .5) / 2; const int i = (int)std::floor(u), j = (int)std::floor(v); const double a = u - i, b = v - j; auto at = [&](int x, int y, int c) { return from.px[((size_t)std::clamp(y, 0, from.h - 1) * from.w + std::clamp(x, 0, from.w - 1)) * 3 + c]; }; for (int c = 0; c < 3; ++c) px[((size_t)y * W + x) * 3 + c] = (uint8_t)((at(i, j, c) * (1 - a) + at(i + 1, j, c) * a) * (1 - b) + (at(i, j + 1, c) * (1 - a) + at(i + 1, j + 1, c) * a) * b + .5); }
  const auto P = places(model, W, H); std::vector<float> l(n); for (int i = 0; i < n; ++i) l[i] = px[i * 3] * .3f + px[i * 3 + 1] * .59f + px[i * 3 + 2] * .11f; auto near_ = skins::blur(l, W, H, W * .009); std::vector<float> all; for (int i = 0; i < n; ++i) if (P[i * 3] > -1e8f) all.push_back(near_[i]); if (all.size() < 500) return "";
  auto part = [&](double t) { auto k = all.begin() + (size_t)(t * (all.size() - 1)); std::nth_element(all.begin(), k, all.end()); return std::log(*k + 8.); }; const double lo = part(.30), hi = part(.80); auto step = [](double v, double a, double b) { const double t = std::clamp((v - a) / (b - a), 0., 1.); return t * t * (3 - 2 * t); };
  double main_[3], pale[3], mark[3]; skins::rgb(s.colour[skins::kFur], main_); skins::rgb(s.colour[skins::kBelly] ? s.colour[skins::kBelly] : s.colour[skins::kFur], pale); skins::rgb(s.colour[skins::kMark], mark); const bool cat = e.name == "Cat";
  std::vector<std::array<double, 3>> dots;
  if (s.pattern == skins::kLeopard) {      // spread over the head and the same on both sides; nothing by chance, so everybody sees the same ones
    const double size = e.tall / 1.16; double lowest = 1e9, front = -1e9; for (int i = 0; i < n; ++i) if (P[i * 3] > -1e8f) lowest = std::min<double>(lowest, P[i * 3 + 2]), front = std::max<double>(front, P[i * 3]); uint32_t r = 4;
    for (int k = 0; k < 40000 && dots.size() < 150; ++k) { r = r * 1664525u + 1013904223u; const int i = (int)((uint64_t)r * n >> 32); if (P[i * 3] < -1e8f) continue; const double q[3] = {P[i * 3], P[i * 3 + 1], P[i * 3 + 2]}; if (q[0] > front - .17 * size || q[2] < lowest + .45 * size || std::fabs(q[1]) < .02 * size) continue;
      bool room = true; for (auto& d : dots) for (int m = -1; m < 2; m += 2) room &= std::hypot(q[0] - d[0], q[1] * m - d[1], q[2] - d[2]) > .155 * size; if (room) dots.push_back({q[0], q[1], q[2]}), dots.push_back({q[0], -q[1], q[2]}); }
  }
  const double size = e.tall / 1.16;
  for (int i = 0; i < n; ++i) {
    if (P[i * 3] < -1e8f) continue; const double x = P[i * 3], y = P[i * 3 + 1], z = P[i * 3 + 2], L = std::log(l[i] + 8.), N = std::log(near_[i] + 8.), hair = std::clamp(L - N, -.85, .85), k = std::clamp((step(N, lo, hi) - .5) * 1.7 + .5 + hair * .25, 0., 1.); double c[3]; for (int j = 0; j < 3; ++j) c[j] = main_[j] + (pale[j] - main_[j]) * k;
    double spot = 0; for (auto& d : dots) { const double r = .045 * size, a = std::hypot(x - d[0], y - d[1], z - d[2]); if (a < r * 1.3) spot = std::max(spot, 1 - step(a + hair * .01 * size, r * .75, r * 1.25)); } for (int j = 0; j < 3; ++j) c[j] += (mark[j] - c[j]) * spot;
    if (cat) { const double nose = step(x, 2.10, 2.125) * step(z, 2.32, 2.35) * (1 - step(z, 2.46, 2.49)) * (1 - step(std::fabs(y), .10, .13)); static const double pink[3] = {201, 138, 142}; for (int j = 0; j < 3; ++j) c[j] += (pink[j] - c[j]) * nose; }
    const int r = px[i * 3], g = px[i * 3 + 1], b = px[i * 3 + 2]; double keep = .9 * (1 - step(L, 2.9, 3.5)); if (!cat && g >= r && g > b * 1.15 && g > 50) keep = 1;      // black stays black, and green eyes green
    skins::shade(c, (float)hair, &px[i * 3], (float)keep);
  }
  std::vector<uint8_t> alpha; if (!from.alpha.empty()) { alpha.resize(n); for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) alpha[(size_t)y * W + x] = from.alpha[(size_t)(y / 2) * from.w + x / 2]; }
  return ::look::packBlp(px, W, H, alpha);
}
inline std::string eyes(const skins::Pic& from, uint32_t iris) {      // the coloured parts of an eye in another colour
  if (!from.w) return ""; std::vector<uint8_t> px = from.px; double c[3]; skins::rgb(iris, c);
  for (size_t i = 0; i + 2 < px.size(); i += 3) { const int hi = std::max({px[i], px[i + 1], px[i + 2]}), lo = std::min({px[i], px[i + 1], px[i + 2]}); if (hi && (hi - lo) > .35 * hi) for (int j = 0; j < 3; ++j) px[i + j] = (uint8_t)std::clamp(c[j] * hi / 255 * 1.15, 0., 255.); }
  return ::look::packBlp(px, from.w, from.h, from.alpha);
}

// mats: the head's own bones, animated wherever; afterwards they hang on the body's head bone. at: that bone in the stored body
inline bool seat(float* mats, int bones, const Def& e, int sex, const float* bodyBone, const float* at) {
  using namespace wearears; M4 own, back, on; for (int i = 0; i < 16; ++i) own[i] = mats[e.bone * 16 + i], on[i] = bodyBone[i]; if (!invert(own, back)) return false;
  const Seat& s = e.seat[sex]; const double f = s.size / e.tall; M4 l{f, 0, 0, 0, 0, f, 0, 0, 0, 0, f, 0, at[0] + s.move[0] - e.pivot[0] * f, at[1] + s.move[1] - e.pivot[1] * f, at[2] + s.move[2] - e.pivot[2] * f, 1}; const M4 a = mul(mul(back, l), on);
  for (int b = 0; b < bones; ++b) { M4 w; for (int i = 0; i < 16; ++i) w[i] = mats[b * 16 + i]; w = mul(w, a); for (int i = 0; i < 16; ++i) mats[b * 16 + i] = (float)w[i]; }
  return true;
}
}  // namespace chimera
