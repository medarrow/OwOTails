#pragma once
// The bodies of druid forms and the ghost wolf: where a tail goes on them, which bones their own tail hangs on, and the hind legs it must stay out of.
// Read off the game's models. `x, z` is where the bone at the root of the tail is in them: a model patch with other bones is left alone.
#include "body.h"
#include <cstring>

namespace beasts {
struct Kind {
  const char* name; int waist; float x, z;       // the bone the tail moves with, and its place
  float ax, az, size, lift;                       // where the tail starts, how big it is, and how much higher it is carried, in radians
  int fold[5]; float fx, fz;                     // the bones of its own tail, the root first (ended by -1): it says where the tail points, and all are folded away into this place in the rump
  int leg[4][2]; float thigh, shin;              // hind legs: from this bone to that one, upper and lower, for both sides; how thick they are
  float bx, bz, r;                               // the rump: a capsule from here .4 forwards
};
constexpr Kind kKinds[] = {
  {"DruidCat", 28, -.70f, 1.11f, -.98f, 1.17f, 1.25f, .35f, {48, 54, 59, 64, -1}, -.98f, 1.18f, {{49, 55}, {55, 60}, {50, 56}, {56, 61}}, .13f, .07f, -.82f, 1.02f, .19f},
  {"DruidCatTauren", 27, -.70f, 1.11f, -.98f, 1.17f, 1.25f, .35f, {43, 49, 54, 59, -1}, -.98f, 1.18f, {{44, 50}, {50, 55}, {45, 51}, {51, 56}}, .14f, .09f, -.82f, 1.02f, .19f},
  {"Tiger", 28, -.70f, 1.11f, -.98f, 1.17f, 1.25f, .35f, {43, 49, 54, 59, -1}, -.98f, 1.18f, {{44, 50}, {50, 55}, {45, 51}, {51, 56}}, .13f, .07f, -.82f, 1.02f, .19f},
  {"DruidBear", 19, -.62f, 1.53f, -1.20f, 1.50f, 1.75f, .3f, {23, 29, -1}, -1.12f, 1.48f, {{21, 27}, {27, 39}, {22, 28}, {28, 40}}, .24f, .16f, -.92f, 1.32f, .30f},
  {"DruidBearTauren", 19, -.62f, 1.53f, -1.20f, 1.50f, 1.75f, .3f, {23, 29, -1}, -1.12f, 1.48f, {{21, 27}, {27, 39}, {22, 28}, {28, 40}}, .24f, .16f, -.92f, 1.32f, .30f},
  {"DruidTravelAlliance_Low01", 1, -.49f, 1.85f, -.98f, 1.83f, 1.40f, .1f, {5, -1}, -.96f, 1.82f, {{13, 18}, {23, 28}, {14, 19}, {24, 29}}, .12f, .07f, -.80f, 1.62f, .22f},
  {"DruitSwiftTravelForm", 7, -.03f, 1.75f, -.71f, 1.85f, 1.35f, .1f, {19, -1}, -.68f, 1.84f, {{17, 21}, {21, 23}, {18, 22}, {22, 24}}, .11f, .07f, -.52f, 1.65f, .18f},
  {"SeaLion", 9, -1.21f, .45f, -1.50f, .50f, 1.25f, .2f, {-1}, 0, 0, {{-1}}, 0, 0, -1.30f, .36f, .22f},
  {"DruidOwlBear", 3, 0, 1.25f, -.76f, 1.30f, 1.30f, 0, {-1}, 0, 0, {{4, 11}, {11, 19}, {6, 13}, {13, 20}}, .20f, .14f, -.45f, 1.30f, .33f},
  {"DruidOwlBearTauren", 3, 0, 1.25f, -.76f, 1.30f, 1.30f, 0, {-1}, 0, 0, {{4, 11}, {11, 19}, {6, 13}, {13, 20}}, .20f, .14f, -.45f, 1.30f, .33f},
  {"Ent", 11, .21f, 1.33f, 0, 1.22f, 1.20f, 0, {-1}, 0, 0, {{-1}}, 0, 0, .22f, 1.10f, .18f},
  {"Wolf", 26, -.60f, 1.27f, -.80f, 1.26f, 1.35f, .3f, {42, 41, 40, 39, 38}, -.76f, 1.26f, {{36, 55}, {55, 60}, {37, 56}, {56, 61}}, .13f, .08f, -.62f, 1.10f, .19f},
};
inline const Kind* of(const char* path) {
  if (!path || _strnicmp(path, "Creature\\", 9)) return nullptr;
  const char* n = strrchr(path, '\\') + 1; size_t l = strcspn(n, ".");
  for (const Kind& k : kKinds) if (strlen(k.name) == l && !_strnicmp(k.name, n, l)) return &k;
  return nullptr;
}
// h: the model's header, base as in body::read
inline body::Info read(uintptr_t h, uintptr_t base, const Kind& k) {
  using body::P3; using body::at;
  body::Info o; const int nb = (int)at<uint32_t>(h + 0x34); const uintptr_t bones = base + at<uint32_t>(h + 0x38);
  auto pivot = [&](int i) { return at<P3>(bones + i * 0x6C + 0x60); };
  if (nb <= k.waist || nb > 1024) return o;
  if (P3 p = pivot(k.waist); std::fabs(p.x - k.x) > .03f || std::fabs(p.z - k.z) > .03f || std::fabs(p.y) > .05f) return o;
  for (int f : k.fold) { if (f < 0) break; if (f >= nb) return body::Info(); o.fold.push_back(f); }
  for (int i = 0; i < 4 && k.leg[0][0] >= 0; ++i) {
    int a = k.leg[i][0], b = k.leg[i][1]; if (a >= nb || b >= nb) return body::Info();
    o.limb[o.limbs++] = {a, pivot(a), pivot(b), i & 1 ? k.shin : k.thigh};
  }
  o.torso = o.limbs; o.limb[o.limbs++] = {k.waist, {k.bx, 0, k.bz}, {k.bx + .4f, 0, k.bz}, k.r};
  o.arm.assign(nb, 0); o.foldAt = {k.fx, 0, k.fz}; o.turn = o.fold.empty() ? -1 : o.fold[0]; o.lift = k.lift; o.lowest = -.15f; o.waist = k.waist; o.anchor = {k.ax, 0, k.az}; o.size = k.size; o.ok = true;
  return o;
}
}  // namespace beasts
