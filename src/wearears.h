#pragma once
// The ears the Cataclysm worgen has by itself, in other sizes and places. They hang on bones of their own, his also with one for each tip, so once a
// body is animated those bones are moved: A = M^-1 * T * M for the ear's bone, and everything hanging on it follows. Rows times matrix, as the client has them.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <array>
#include <string>

namespace wearears {
typedef std::array<uint8_t, 6> Set;      // size, height, position, spread, turn, tilt; 128 is as it was
constexpr Set kUsual = {128, 128, 128, 128, 128, 128};
struct Bone { int ear, tip; }; const Bone kBones[2][2] = {{{53, 81}, {59, 84}}, {{58, -1}, {63, -1}}};      // [sex][left, right]; the pivots are in the model
const int kCount[2] = {193, 184};                       // bones of the model this was made for

inline bool parse(const char* s, Set& out) {             // twelve hex digits
  if (strlen(s) != 12) return false;
  for (int i = 0; i < 6; ++i) { int v = 0; for (int k = 0; k < 2; ++k) { char c = s[i * 2 + k]; int d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; if (d < 0) return false; v = v * 16 + d; } out[i] = (uint8_t)v; }
  return true;
}
inline std::string name(const Set& s) { char b[16]; snprintf(b, sizeof b, "%02X%02X%02X%02X%02X%02X", s[0], s[1], s[2], s[3], s[4], s[5]); return b; }

typedef std::array<double, 16> M4;
inline M4 mul(const M4& a, const M4& b) { M4 r{}; for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) for (int k = 0; k < 4; ++k) r[i * 4 + j] += a[i * 4 + k] * b[k * 4 + j]; return r; }
inline bool invert(const M4& m, M4& r) {                 // of a matrix that turns, sizes and moves
  double c0 = m[5] * m[10] - m[6] * m[9], c1 = m[6] * m[8] - m[4] * m[10], c2 = m[4] * m[9] - m[5] * m[8], det = m[0] * c0 + m[1] * c1 + m[2] * c2; if (!(std::fabs(det) > 1e-12)) return false;
  r = {c0 / det, (m[2] * m[9] - m[1] * m[10]) / det, (m[1] * m[6] - m[2] * m[5]) / det, 0, c1 / det, (m[0] * m[10] - m[2] * m[8]) / det, (m[2] * m[4] - m[0] * m[6]) / det, 0, c2 / det, (m[1] * m[8] - m[0] * m[9]) / det, (m[0] * m[5] - m[1] * m[4]) / det, 0, 0, 0, 0, 1};
  for (int j = 0; j < 3; ++j) r[12 + j] = -(m[12] * r[j] + m[13] * r[4 + j] + m[14] * r[8 + j]);
  return true;
}
inline double part(uint8_t v, double down, double up) { double x = (v - 128) / (v < 128 ? 128. : 127.); return x < 0 ? x * down : x * up; }
// In the model as it is stored: x forward, y to its left, z up. side: 0 the left ear, 1 the right one
inline M4 local(const Set& s, int sex, int side, const float* pivot) {
  const double r = sex ? .13 : .14, f = side ? -1 : 1, g = .0174532925, size = 1 + part(s[0], .6, .6), spread = -f * part(s[3], 25, 45) * g, tilt = part(s[5], 40, 40) * g, turn = f * part(s[4], 60, 60) * g;
  auto rx = [](double a) { double c = std::cos(a), n = std::sin(a); return M4{1, 0, 0, 0, 0, c, n, 0, 0, -n, c, 0, 0, 0, 0, 1}; };
  auto ry = [](double a) { double c = std::cos(a), n = std::sin(a); return M4{c, 0, -n, 0, 0, 1, 0, 0, n, 0, c, 0, 0, 0, 0, 1}; };
  auto rz = [](double a) { double c = std::cos(a), n = std::sin(a); return M4{c, n, 0, 0, -n, c, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; };
  M4 t = mul(mul(rz(turn), ry(tilt)), rx(spread)); for (int i = 0; i < 12; ++i) t[i] *= size;
  const double move[3] = {part(s[2], .5, .5) * r, 0, part(s[1], .4, .4) * r};
  for (int j = 0; j < 3; ++j) t[12 + j] = pivot[j] + move[j] - (pivot[0] * t[j] + pivot[1] * t[4 + j] + pivot[2] * t[8 + j]);
  return t;
}
// mats: the body's bones after animating it; pivot(bone): where a bone is in the stored model
template <typename P> void bend(float* mats, int sex, const Set& s, P pivot) {
  for (int side = 0; side < 2; ++side) {
    const Bone& b = kBones[sex][side]; M4 m, back; for (int i = 0; i < 16; ++i) m[i] = mats[b.ear * 16 + i]; if (!invert(m, back)) continue;
    const M4 a = mul(mul(back, local(s, sex, side, pivot(b.ear))), m);
    for (int k : {b.ear, b.tip}) if (k >= 0) { M4 w; for (int i = 0; i < 16; ++i) w[i] = mats[k * 16 + i]; w = mul(w, a); for (int i = 0; i < 16; ++i) mats[k * 16 + i] = (float)w[i]; }
  }
}
}  // namespace wearears
