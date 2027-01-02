// OwOTails: puts tails on characters in the 1.12.1 (5875) client.
//
// A tail is a model of its own, attached to the character's model as a child, the way the client attaches
// helmets and weapons (0x4798E1). No player model has an attachment point at the tailbone, so the tail uses one
// every player model has, and our hook on CM2Model::Animate places it on the waist bone instead: the tail's
// attachment index is "none" while the body is animated, so the client skips it, and once the body's bones are
// done we animate the tail ourselves and put the index back (without one it isn't drawn). The hook walks down from the outermost model, because weirdperformance.dll animates attached
// models (a rider on a mount, too) without going through 0x714260 again.
//
// The tail is looked up on the character each time instead of being remembered: the client frees and rebuilds
// character models whenever it likes, and the character's model owns the tail.
//
// Some offsets come from VanillaHelpers (https://github.com/isfir/VanillaHelpers) and WeirdUtils. MIT license.

#define NOMINMAX
#define VERSION "0.9.0"      // the first entry in src/ui/news.lua must be the same
#define BETA ""      // "" for a release. A beta keeps quiet about its version, so nobody is told to update to it
#include <windows.h>
#include <share.h>

#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <unordered_map>

#include "MinHook.h"
namespace { void logf(const char* f, ...); }
#define OWNEARS_LOG logf
#include "ownears.h"
#include "bighead.h"
#include "beasts.h"
#include "body.h"
#include "keephook.h"
#include "neck.h"
#include "conefit.h"
#include "look.h"
#include "pack.h"
#include "skins.h"
#include "tailsim.h"
#include "wearears.h"
#include "hides.h"
#include "chimera.h"
#include <thread>

namespace {

template <typename T> T rd(uintptr_t p) { return *reinterpret_cast<T*>(p); }
bool valid(uintptr_t p) { return p > 0x10000 && p < 0xFFFF0000; }

// ---------------------------------------------------------------------------------------------- client
const auto pFileLoad = reinterpret_cast<uint32_t(__stdcall*)(uintptr_t archive, const char* name, void** data, uint32_t* size, uint32_t extra, uint32_t flags, void*)>(0x648620);
const auto pFileUnload = reinterpret_cast<void(__stdcall*)(void* data)>(0x648700);
const auto pCreateModel = reinterpret_cast<uintptr_t(__thiscall*)(uintptr_t scene, const char* path, int flags)>(0x707350);
const auto pTexFlags = reinterpret_cast<uint32_t*(__thiscall*)(void*, uint32_t filter, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(0x58A980);
const auto pTextureCreate = reinterpret_cast<uintptr_t(__fastcall*)(const char* path, void* status, uint32_t flags, int, int)>(0x449D90);
const auto pTextureRelease = reinterpret_cast<void(__fastcall*)(uintptr_t tex)>(0x41AED0);
const auto pSetTexture = reinterpret_cast<void(__thiscall*)(uintptr_t model, int type, uintptr_t tex)>(0x710EC0);
const auto pAttach = reinterpret_cast<void(__thiscall*)(uintptr_t child, uintptr_t parent, int id)>(0x712F70);
const auto pDetach = reinterpret_cast<void(__fastcall*)(uintptr_t child)>(0x713020);  // drops the parent's reference
const auto pRelease = reinterpret_cast<void(__fastcall*)(uintptr_t model)>(0x7103A0);
void* const kItemStatus = reinterpret_cast<void*>(0xB424F0);  // the CStatus the client's item code passes

const auto pEnumVisible = reinterpret_cast<bool(__fastcall*)(bool(__fastcall*)(void*, void*, uint64_t), void*)>(0x468380);
const auto pObjectPtr = reinterpret_cast<uintptr_t(__fastcall*)(uint32_t mask, const char*, uint64_t guid, int)>(0x468460);
const auto pActivePlayer = reinterpret_cast<uint64_t(__fastcall*)()>(0x468550);
const auto pGuidFromName = reinterpret_cast<uint64_t(__fastcall*)(const char*)>(0x515970);

const auto pPlayerName = reinterpret_cast<const char*(__thiscall*)(uintptr_t unit, int)>(0x609210);

const auto pPlay = reinterpret_cast<void(__thiscall*)(uintptr_t model, int bone, int id, int variation, int ms, float speed, int, int)>(0x7121A0);
const auto pGeosetsChanged = reinterpret_cast<void(__thiscall*)(uintptr_t model)>(0x711880);
const auto pRegister = reinterpret_cast<void(__fastcall*)(const char*, uintptr_t)>(0x704120);
const auto pIsNumber = reinterpret_cast<int(__fastcall*)(void*, int)>(0x6F34D0);
const auto pToNumber = reinterpret_cast<double(__fastcall*)(void*, int)>(0x6F3620);
const auto pIsString = reinterpret_cast<int(__fastcall*)(void*, int)>(0x6F3510);
const auto pToString = reinterpret_cast<const char*(__fastcall*)(void*, int)>(0x6F3690);
const auto pPushNumber = reinterpret_cast<void(__fastcall*)(void*, double)>(0x6F3810);
const auto pPushNil = reinterpret_cast<void(__fastcall*)(void*)>(0x6F37F0);
const auto pType = reinterpret_cast<int(__fastcall*)(void*, int)>(0x6F3400);
const auto pRawGetI = reinterpret_cast<void(__fastcall*)(void*, int, int)>(0x6F3BC0);
const auto pToUserdata = reinterpret_cast<uintptr_t(__fastcall*)(void*, int)>(0x6F3740);
const auto pSetTop = reinterpret_cast<void(__fastcall*)(void*, int)>(0x6F3080);
const auto pExecute = reinterpret_cast<bool(__fastcall*)(const char* script, const char* name)>(0x704CD0);
const auto pPushString = reinterpret_cast<void(__fastcall*)(void*, const char*)>(0x6F3890);

enum : uint32_t {
  UnitModel = 0xD8, UnitFields = 8,   // all of the fields, from the object's own (+0x110 points past those: 0x18 further)
  UnitPos = 0x9B8, FrameModel = 0x318,
  MLoaded = 0x10, MUniform = 0x19C, MScale = 0x1A0, MPos = 0x1AC, MScene = 0x2C, MShared = 0x30, MFrame = 0x40, MBones = 0x94, MView = 0xFC, MParent = 0x1CC, MAttachId = 0x1D0,
  MAttachIndex = 0x1D4, MFirstChild = 0x1DC, MNextSibling = 0x1E4,
  SceneTime = 0x0C, SceneView = 0x9C, SceneInvView = 0xDC,
  SPath = 0x20, SHeader = 0x130, SSkin = 0x138,
};
constexpr uint32_t kPlayer = 0x10;
constexpr int kAttachId = 35;   // on every player model, and not one that gear or spell effects are known to use
constexpr uint32_t kNoIndex = 0xFFFF;

// ------------------------------------------------------------------------------------------------ state
CRITICAL_SECTION g_cs;
FILE* g_log = nullptr;
// After a fault: the lock may still be held by this thread.
void unlockAfterFault() { while (g_cs.OwningThread == reinterpret_cast<HANDLE>(static_cast<uintptr_t>(GetCurrentThreadId()))) LeaveCriticalSection(&g_cs); }
using look::Look;
struct Choice { bool on = true; Look look; };
std::map<uint64_t, Choice> g_show;               // players who chose (a tail, or none)
std::map<std::string, Look> g_defaults;          // tails of players who did not, by name
std::set<std::string> g_none;                    // players who want no tail, by name
std::set<std::string> g_autos;                   // players outside that guild with an automatic tail: they have the mod and never chose, by name
std::set<std::string> g_ignored;                 // on the ignore list: silent, and the plate of their collar says IGNORED
std::string g_guild = "OwO";                     // everybody in this guild gets an automatic tail
struct Auto { uint64_t key = 0; bool ok = false; Look look; };
std::map<uint64_t, Auto> g_auto;                 // by player
struct Guild { bool known = false, ours = false; DWORD asked = 0; };
std::map<uint32_t, Guild> g_guilds;              // by guild number
bool g_all = false; Look g_allLook;              // every player (test switch)
// What a tail is doing right now, and until when.
enum Act { kNothing, kWagging, kFlick, kPuffed, kDrooping };
struct Acting { Act act = kNothing; DWORD since = 0, ms = 0; double zest = 0; bool on(DWORD now) const { return act && now - since < ms; } };
struct Idle { DWORD next = 0, still = 0, seen = 0; float at[2] = {}; };
std::map<uint64_t, Acting> g_acting;             // by player
std::map<uint64_t, Idle> g_idle;                 // when each player's tail wags by itself
struct FrameTail { Look look; std::string name; double wind = 0; Acting acting; };
std::map<uintptr_t, FrameTail> g_frames;         // UI model frames whose character gets a tail
// Every other frame that shows a player, whichever addon made it: whose character it is, and the body the client put together for it.
struct Preview { uint64_t guid = 0; uintptr_t body = 0; bool on = false, tail = false; int drawn = 0; Look look; std::string name; };
std::map<uintptr_t, Preview> g_previews;
std::set<uintptr_t> g_rounds;                    // round 3D portraits: the head is fitted into the circle with its ears
std::set<uintptr_t> g_windows;                   // the game's own windows: these wear it even when other previews are switched off
bool g_previewsOn = true; constexpr int kPreviewTails = 12;      // of more frames than this at once, only the largest have tails too: those cost the most
#ifdef OWO_DEV
double g_previewMs = 0;                          // what the previews take per frame, smoothed
#endif
const char kDir[] = "Interface\\AddOns\\OwOTails\\";   // the client reads loose files here without an MPQ
std::vector<uint8_t> g_masks;                    // coats.bin
bool g_uiRun = false;                            // the embedded Lua has run in this Lua state
// Test measurements, per tail (OwOTailStat).
struct Stat { int frames = 0, meshChecks = 0, clipped = 0; double clip = 0, lean = 0, jerk = 0, gap = 9, ground = 9, body[4] = {}, side[2] = {}, rise[2] = {9, -9}; tail::V3 prev[2], pose[2]; };
bool g_measure = false;
#ifdef OWO_DEV
FILE* g_rec = nullptr;                           // OwOTailRecord: everything a tail's physics is given, for dev/tests/replay.cpp
struct Rec { uint32_t size; char name[28]; uintptr_t tail; int frames, verts, lying; double dt, side, rest, wind, scale; tail::V3 hips, across, legs, back; tail::Tuning feel; tail::Input in; tail::V3 x[tail::kPts]; } g_now;
std::vector<float> g_recVerts;
#endif
struct Tune { float fwd = 0, up = 0, side = 0, pitch = 0, scale = 1; } g_tune;
std::map<std::string, body::Info> g_bodies;   // by character model path
// How somebody sits: the game's own state, or in a model frame the animation shown there. Seats are the same height for everybody.
struct Seat { int state = -1; bool world = false, water = false;      // -1: not known
  double height() const { return state == 4 ? .38 : state == 2 || state == 5 ? .50 : state == 6 ? .71 : 0; } };
struct Live { Look look; bool dead = false, out = true; double grown = 1; DWORD grownAt = 0; Seat seat; double low = 0, rest = 0, sat = 0, water = 0, afloat = 0; std::string shown; double wind = 0; Acting acting; tail::Mood mood; Stat stat; tail::State sim; uintptr_t body = 0; uint32_t ms = 0; DWORD seen = 0; };
std::unordered_map<uintptr_t, Live> g_live;    // by tail model
tail::Tuning g_phys;
bool g_physOn = true;
// Viewing limits, set by the options (OwOTailView). Frames in the UI are not limited.
struct View { bool show = true, others = true; int most = 15; double range = 40, move = 40; bool hd = false, wag = true, autos = true; } g_view;
int g_combat = -1;                             // test switch: everybody in combat (1) or not (0)
int g_wanted = 0, g_shown = 0;                 // other players' tails, for OwOTailInfo
LONGLONG g_simTicks = 0; int g_simRuns = 0;
float g_lean = 0;                              // how far the last tail's tip was from its pose, for tests
int g_attached = 0, g_detached = 0, g_placed = 0, g_faults = 0;

void logf(const char* f, ...) {
  if (!g_log) return;
  SYSTEMTIME t; GetLocalTime(&t);
  fprintf(g_log, "%02d:%02d:%02d ", t.wHour, t.wMinute, t.wSecond);
  va_list a; va_start(a, f); vfprintf(g_log, f, a); va_end(a);
  fputc('\n', g_log); fflush(g_log);
}

const char* pathOf(uintptr_t model) {
  uintptr_t sh = model ? rd<uintptr_t>(model + MShared) : 0;
  return valid(sh) ? reinterpret_cast<const char*>(sh + SPath) : "";
}
bool isOurs(uintptr_t model, const char* kind) {   // "Tail_" or "Ears_"
  const char* p = pathOf(model); size_t n = strlen(p);
  for (size_t i = 0; i + 14 <= n; ++i) if (!_strnicmp(p + i, "OwOTails\\", 9) && !_strnicmp(p + i + (_strnicmp(p + i + 9, "models\\", 7) ? 9 : 16), kind, 5)) return true;
  return false;
}
bool isTail(uintptr_t model) { return isOurs(model, "Tail_"); }
bool isEars(uintptr_t model) { return isOurs(model, "Ears_"); }
bool isCollar(uintptr_t model) { return isOurs(model, "Neck_"); }
bool isGlow(uintptr_t model) { return isOurs(model, "Eyes_"); }
bool isHead(uintptr_t model) { return isOurs(model, "Head_"); }
bool isWorgen(const char* p) {
  std::string s(p); for (char& c : s) c = (char)tolower((unsigned char)c);
#ifdef OWO_DEV   // the test copies that wg_make.py puts in Data
  if (s.find("hufmcitizen") != std::string::npos) return true;
#endif
  return s.find("worgen") != std::string::npos;
}
bool isPlayerBody(uintptr_t model) {
  const char* p = pathOf(model);
  return !_strnicmp(p, "character\\", 10) || isWorgen(p);
}

bool isBeast(uintptr_t model) { return beasts::of(pathOf(model)) != nullptr; }

uintptr_t findOurs(uintptr_t body, const char* kind) {
  int n = 0;
  for (uintptr_t c = rd<uintptr_t>(body + MFirstChild); valid(c) && n < 64; c = rd<uintptr_t>(c + MNextSibling), ++n)
    if (isOurs(c, kind)) return c;
  return 0;
}
uintptr_t findTail(uintptr_t body, bool ears = false) { return findOurs(body, ears ? "Ears_" : "Tail_"); }

// -------------------------------------------------------------------------------------------- placement
// Under the lock.
const body::Info& bodyInfo(uintptr_t model) {
  const char* path = pathOf(model);
  auto it = g_bodies.find(path);
  if (it == g_bodies.end()) {
    uintptr_t sh = rd<uintptr_t>(model + MShared), h = rd<uintptr_t>(sh + SHeader), skin = rd<uintptr_t>(sh + SSkin);
    it = g_bodies.emplace(path, valid(h) && valid(skin) ? beasts::of(path) ? beasts::read(h, 0, *beasts::of(path)) : body::read(h, skin, 0, isWorgen(path) ? 1.02f : .95f) : body::Info()).first;
    const body::Info& n = it->second;
    logf("body %s: %s waist %d anchor %.3f %.3f %.3f size %.2f limbs %d", path, n.ok ? "ok" : "none", n.waist, n.anchor.x, n.anchor.y, n.anchor.z, n.size, n.limbs);
    for (int i = 0; i < n.limbs; ++i) logf("  limb %d: bone %d radius %.3f", i, n.limb[i].bone, n.limb[i].r);
  }
  return it->second;
}

// out = (scale, pitch, move to the anchor) * bone matrix; row vectors, as the client uses
bool placement(uintptr_t tail, float* out) {
  uintptr_t body = rd<uintptr_t>(tail + MParent);
  if (!valid(body) || !rd<uint32_t>(body + MLoaded)) return false;
  uintptr_t mats = rd<uintptr_t>(body + MBones);
  if (!valid(mats)) return false;
  EnterCriticalSection(&g_cs);
  const body::Info a = bodyInfo(body); Tune t = g_tune; ++g_placed;
  auto lv = g_live.find(tail);
  if (lv != g_live.end()) { const float* v = lv->second.look.v; t.scale *= v[0]; t.up += v[2]; t.fwd -= v[3]; t.pitch -= v[4] * 0.0174533f;
    // tails that only show in combat grow out and draw back in
    Live& l = lv->second; DWORD now = GetTickCount(); double dt = std::min<DWORD>(now - l.grownAt, 100) * .001; l.grownAt = now;
    l.grown = std::clamp(l.grown + (l.out ? dt / .45 : -dt / .7), 0., 1.); t.scale *= (float)std::max(.02, l.grown * l.grown * (3 - 2 * l.grown)); }
  LeaveCriticalSection(&g_cs);
  if (!a.ok) return false;
  t.pitch -= a.lift; float s = a.size * t.scale, c = cosf(t.pitch) * s, n = sinf(t.pitch) * s;
  const float L[4][3] = {{c, 0, n}, {0, s, 0}, {-n, 0, c}, {a.anchor.x + t.fwd, a.anchor.y + t.side, a.anchor.z + t.up}};
  const float* b = reinterpret_cast<const float*>(mats + a.waist * 0x40);
  // A druid form: its animations say where its own tail points, and ours takes that direction, from the bone at the root (which may be shrunk already).
  float turned[16]; memcpy(turned, b, sizeof turned);
  auto size = [](const float* q) { return std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]); };
  if (a.turn >= 0) for (int r = 0; r < 3; ++r) {
    const float* m = reinterpret_cast<const float*>(mats + a.turn * 0x40) + r * 4; const float was = size(m);
    if (was > 1e-6f) for (int k = 0; k < 3; ++k) turned[r * 4 + k] = m[k] * size(b + r * 4) / was;
  }
  // It never points further down than this, seen from the body: in a gallop the hips tip so far that it would swing in under the belly.
  if (a.lowest > -2) {
    const float* v = reinterpret_cast<const float*>(body + MView); const float *X = v, *Z = v + 8; const float nx = size(X), nz = size(Z), n = size(turned);
    if (nx > 1e-6f && nz > 1e-6f && n > 1e-6f) {
      auto along = [](const float* q, const float* e, float l) { return (q[0] * e[0] + q[1] * e[1] + q[2] * e[2]) / l; };
      const float up = std::atan2(-along(turned, Z, nz), along(turned, X, nx)), by = up < a.lowest && up > -2.2f ? up - a.lowest : 0;
      if (by) for (int r = 0; r < 3; ++r) {
        float* q = turned + r * 4; const float x = along(q, X, nx), z = along(q, Z, nz), x2 = x * cosf(by) - z * sinf(by), z2 = x * sinf(by) + z * cosf(by);
        for (int k = 0; k < 3; ++k) q[k] += (x2 - x) * X[k] / nx + (z2 - z) * Z[k] / nz;
      }
    }
  }
  // Every bone of its own tail then shrinks into the rump. These are this one body's matrices, made anew for every frame.
  for (int f : a.fold) {
    float* m = reinterpret_cast<float*>(mats + f * 0x40); const float p[3] = {a.foldAt.x, a.foldAt.y, a.foldAt.z}, tiny = .02f;
    for (int k = 0; k < 3; ++k) {
      float at = b[12 + k], own = 0;
      for (int r = 0; r < 3; ++r) at += p[r] * b[r * 4 + k], m[r * 4 + k] = turned[r * 4 + k] * tiny, own += p[r] * m[r * 4 + k];
      m[12 + k] = at - own;
    }
  }
  for (int r = 0; r < 4; ++r)
    for (int k = 0; k < 4; ++k) { const float* q = r < 3 ? turned : b; out[r * 4 + k] = L[r][0] * q[k] + L[r][1] * q[4 + k] + L[r][2] * q[8 + k] + (r == 3 ? b[12 + k] : 0); }
  return true;
}
bool placementSafe(uintptr_t tail, float* out) {
  __try { return rd<int>(tail + MAttachId) == kAttachId && valid(rd<uintptr_t>(tail + MParent)) && isTail(tail) && placement(tail, out); }
  __except (EXCEPTION_EXECUTE_HANDLER) { unlockAfterFault(); ++g_faults; return false; }
}

// --------------------------------------------------------------------------------------------- physics
tail::V3 apply(tail::V3 p, const float* m) {
  return {p.x * m[0] + p.y * m[4] + p.z * m[8] + m[12], p.x * m[1] + p.y * m[5] + p.z * m[9] + m[13], p.x * m[2] + p.y * m[6] + p.z * m[10] + m[14]};
}
tail::V3 turn(tail::V3 p, const float* m) {
  return {p.x * m[0] + p.y * m[4] + p.z * m[8], p.x * m[1] + p.y * m[5] + p.z * m[9], p.x * m[2] + p.y * m[6] + p.z * m[10]};
}
tail::V3 vec(body::P3 p) { return {p.x, p.y, p.z}; }

struct Widths { double r[tail::kPts] = {}; };
const Widths& widths(uintptr_t tailModel, uintptr_t h) {
  static std::map<std::string, Widths> known;
  auto it = known.find(pathOf(tailModel));
  if (it != known.end()) return it->second;
  using namespace tail;
  Widths& w = known[pathOf(tailModel)]; double n[kPts] = {}; V3 p[kPts]; uintptr_t bones = rd<uintptr_t>(h + 0x38);
  for (int k = 0; k < kSeg; ++k) p[k] = vec(rd<body::P3>(bones + (k + 1) * 0x6C + 0x60));
  p[kSeg] = p[kSeg - 1] * 2 - p[kSeg - 2];
  uint32_t solid = rd<uint32_t>(h + 0x44); uintptr_t part = valid(rd<uintptr_t>(h + 0x50)) ? rd<uintptr_t>(rd<uintptr_t>(h + 0x50) + 0x1C) : 0;
  if (valid(part)) solid = std::min<uint32_t>(solid, rd<uint16_t>(part + 6));   // lightning around it has no weight
  for (uint32_t i = 0; i < solid; ++i) {
    V3 v = vec(rd<body::P3>(rd<uintptr_t>(h + 0x48) + i * 0x30)); int best = 0; double d = 1e9;
    for (int k = 0; k < kPts; ++k) if (len(v - p[k]) < d) d = len(v - p[k]), best = k;
    double across = 1e9; for (int k = 1; k < kPts; ++k) across = std::min(across, len(v - closest({p[k - 1], p[k], 0}, v)));
    w.r[best] += across; ++n[best];
  }
  for (int k = 0; k < kPts; ++k) w.r[k] = n[k] ? w.r[k] / n[k] : 0;
  // the low-poly tails have stretches without a vertex: in between the ones around them
  for (int k = 0; k < kPts; ++k) if (!n[k]) {
    int a = k, b = k; while (a >= 0 && !n[a]) --a; while (b < kPts && !n[b]) ++b;
    w.r[k] = a < 0 && b >= kPts ? .02 : a < 0 ? w.r[b] : b >= kPts ? w.r[a] : w.r[a] + (w.r[b] - w.r[a]) * (k - a) / (b - a);
  }
  return w;
}

// Test measurements for one tail and frame. `clip` checks the visible body: how deep its vertices reach into the
// tail, away from the root, whatever the collision shapes say.
void measure(Live& l, const tail::Input& in, const body::Info& info, uintptr_t body, const float* inv, double dt, double scale) {
  using namespace tail;
  Stat& s = l.stat; const V3* x = l.sim.x;
  s.lean = std::max(s.lean, len(x[kSeg] - in.pose[kSeg]));
  // Sudden changes of the tip's movement, beyond those the body itself made in the last frames (dances do flips).
  s.body[s.frames & 3] = s.frames > 2 ? len((in.pose[kSeg] - s.pose[0]) - (s.pose[0] - s.pose[1])) : 0;
  if (s.frames > 6 && dt > 0) s.jerk = std::max(s.jerk, len((x[kSeg] - s.prev[0]) - (s.prev[0] - s.prev[1])) - *std::max_element(s.body, s.body + 4));
  s.prev[1] = s.prev[0]; s.prev[0] = x[kSeg]; s.pose[1] = s.pose[0]; s.pose[0] = in.pose[kSeg];
  if (in.ground) for (int k = 2; k < kPts; ++k) s.ground = std::min(s.ground, x[k].z - in.groundZ);
  if (s.frames++ % 3) return;
  uintptr_t sh = rd<uintptr_t>(body + MShared), h = rd<uintptr_t>(sh + SHeader), skin = rd<uintptr_t>(sh + SSkin), mats = rd<uintptr_t>(body + MBones);
  uint32_t nv = rd<uint32_t>(h + 0x44), ns = rd<uint32_t>(skin + 0x18); uintptr_t verts = rd<uintptr_t>(h + 0x48), sub = rd<uintptr_t>(skin + 0x1C), list = rd<uintptr_t>(skin + 4);
  int first = 2; while (first < kPts && len(x[first] - x[0]) < 2.2 * in.r[first] + .06 * scale) ++first;   // where the tail is clear of its root
  double deepest = -9, gap = 9;   // deepest: 1 = the body reaches the middle of the tail
  for (uint32_t g = 0; g < ns; ++g) {
    uintptr_t q = sub + g * 0x20; int id = rd<uint16_t>(q);
    if (id != 0 && id != 501 && id != 1301) continue;    // skin, bare feet, bare legs
    for (uint32_t v = rd<uint16_t>(q + 4), e = v + rd<uint16_t>(q + 6); v < e; ++v) {
      uint32_t i = rd<uint16_t>(list + v * 2); if (i >= nv) continue;
      uintptr_t p = verts + i * 0x30; V3 m = vec(rd<body::P3>(p)), w;
      for (int b = 0; b < 4; ++b) if (uint8_t a = rd<uint8_t>(p + 12 + b)) w = w + apply(m, reinterpret_cast<const float*>(mats + rd<uint8_t>(p + 16 + b) * 0x40)) * (a / 255.);
      w = apply(w, inv); gap = std::min(gap, len(w - x[0]));
      if (rd<uint8_t>(p + 16) < info.arm.size() && info.arm[rd<uint8_t>(p + 16)]) continue;   // hands brush past
#ifdef OWO_DEV
      if (g_rec && len(w - x[0]) < 1.6 * scale) for (double q : {w.x - in.pose[0].x, w.y - in.pose[0].y, w.z - in.pose[0].z}) g_recVerts.push_back((float)q);
#endif
      for (int k = first; k < kPts; ++k) deepest = std::max(deepest, 1 - len(w - closest({x[k - 1], x[k], 0}, w)) / in.r[k]);
    }
  }
  ++s.meshChecks; s.clip = std::max(s.clip, deepest); s.clipped += deepest > .75; s.gap = std::min(s.gap, gap / scale);
}

// Swings the tail: reads the pose the client has just animated and moves its bone matrices (bone -> view space).
void simulate(uintptr_t tailModel) {
  using namespace tail;
  uintptr_t scene = rd<uintptr_t>(tailModel + MScene), body = rd<uintptr_t>(tailModel + MParent), h = rd<uintptr_t>(rd<uintptr_t>(tailModel + MShared) + SHeader);
  float* mats = rd<float*>(tailModel + MBones);
  if (!valid(reinterpret_cast<uintptr_t>(mats)) || !valid(h) || (rd<uint32_t>(h + 0x34) != kPts && rd<uint32_t>(h + 0x34) != kPts + kSeg)) return;
  bool tufted = rd<uint32_t>(h + 0x34) > kPts;   // a second set of bones, lying on the first, for the edges of the fur collars
  const float *view = reinterpret_cast<const float*>(scene + SceneView), *inv = reinterpret_cast<const float*>(scene + SceneInvView);
  uintptr_t bones = rd<uintptr_t>(h + 0x38);
  auto pivot = [&](int i) { return vec(rd<body::P3>(bones + i * 0x6C + 0x60)); };
  // point k is the pivot of bone k + 1; the last one is the tip
  // The edges' bones start each frame where the tail's own are, whatever the client left in them.
  if (tufted) memcpy(mats + kPts * 16, mats + 16, kSeg * 64);
  V3 pv[kPts]; Input in;
  for (int k = 0; k < kSeg; ++k) pv[k] = apply(pivot(k + 1), mats + (k + 1) * 16);
  pv[kSeg] = apply(pivot(kSeg) * 2 - pivot(kSeg - 1), mats + kSeg * 16);
  if (len(pv[0]) > g_view.move) return;   // from the camera
  for (int k = 0; k < kPts; ++k) in.pose[k] = apply(pv[k], inv);

  LARGE_INTEGER t0, t1; QueryPerformanceCounter(&t0);
  V3 out[kPts]; bool on; double thick = 1, bushy = 1;
  EnterCriticalSection(&g_cs);
  const body::Info& info = bodyInfo(body);
  uintptr_t bm = rd<uintptr_t>(body + MBones);
  double scale = len(turn({0, 0, 1}, reinterpret_cast<const float*>(body + MView)));
  Live& l = g_live[tailModel];
  thick = l.look.v[1] / l.look.v[0]; bushy = look::tuftReach(l.look);
  // the tail's thickness along its length, from its mesh
  const Widths& wide = widths(tailModel, h);
  double grown = len(pv[1] - pv[0]) / std::max(1e-6, len(pivot(2) - pivot(1))) * thick;
  for (int k = 0; k < kPts; ++k) in.r[k] = .85 * wide.r[k] * grown;
  for (int i = 0; i < info.limbs; ++i) {
    const float* m = reinterpret_cast<const float*>(bm + info.limb[i].bone * 0x40);
    in.cap[in.caps++] = {apply(apply(vec(info.limb[i].a), m), inv), apply(apply(vec(info.limb[i].b), m), inv), info.limb[i].r * scale};
  }
  // The ground is where the outermost model (the mount, if any) stands. Not while it is tilted, as when swimming.
  uintptr_t root = body;
  for (int n = 0; n < 8 && valid(rd<uintptr_t>(root + MParent)); ++n) root = rd<uintptr_t>(root + MParent);
  const float* rv = reinterpret_cast<const float*>(root + MView);
  V3 up = turn(turn({0, 0, 1}, rv), inv);
  in.ground = up.z > .9 * len(up);
  in.groundZ = apply(apply({0, 0, 0}, rv), inv).z;

  uint32_t ms = rd<uint32_t>(scene + SceneTime);
  uint32_t away = GetTickCount() - l.seen;   // not drawn: off screen, or the client stuttered
  if (l.body != body || away > 5000) l.sim.init = false, l.low = l.rest = 0;
  double dt = (int32_t)(ms - l.ms) * .001;
  double weight = 1; tail::WagStyle style{look::kWag[l.look.shape][0], look::kWag[l.look.shape][1], look::kWag[l.look.shape][2]};
  {
    DWORD now = GetTickCount(); const Acting& a = l.acting; bool go = g_view.wag && l.look.wag < 3 && !l.dead && a.on(now);
    double hz = a.act == kFlick ? std::max(style.hz, 2.5) : style.hz;
    l.mood.ease(go && (a.act == kWagging || a.act == kFlick) ? a.zest : 0, go && a.act == kPuffed ? a.zest : 0, go && a.act == kDrooping ? a.zest : 0, a.act == kFlick, hz, dt);
    V3 across = unit(turn(turn({0, 1, 0}, reinterpret_cast<const float*>(body + MView)), inv), {0, 1, 0});
    double t = std::clamp(dt, 0., .1), to = l.seat.water && !l.dead;      // in the water it floats, whatever it weighs
    l.water = away > 5000 || !l.sim.init ? to : l.water + std::clamp(to - l.water, -t * .8, t * .8); l.afloat = std::fmod(l.afloat + t, 6283.1853);
    weight = look::gravity(l.look) * (1 - l.water);
    if (l.look.shape == 8 || l.look.shape == 9) weight = 1 + (weight - 1) * .4;      // stubby
    weigh(in, weight, unit(turn(turn({-1, 0, 0}, reinterpret_cast<const float*>(body + MView)), inv), {-1, 0, 0}), across, l.afloat);
    express(in, l.mood, style, across);
    bushy *= 1 + .45 * l.mood.puff; thick *= 1 + .2 * l.mood.puff;
  }
#ifdef OWO_DEV
  if (g_rec) { g_now = Rec(); g_now.in = in; g_recVerts.clear(); }
#endif
  // Sitting or lying: the hips stay close to the ground for a moment.
  if (info.hips >= 0 && in.caps == info.limbs) {
    const Capsule& hc = in.cap[info.hips]; V3 hips = lerp(hc.a, hc.b, .5), legs{};
    double up = l.seat.height() * (l.seat.world ? 1 : scale); bool chair = in.ground && up > 0 && !l.dead && !valid(rd<uintptr_t>(body + MParent));
    if (chair) { up = std::min(up, std::max(.1, hips.z - in.groundZ - .04)); l.sat = up; }
    bool low = chair || in.ground && l.look.rest && !l.dead && hips.z - in.groundZ < .42 * info.limb[info.hips].a.z * scale;
    l.low = low ? l.low + std::clamp(dt, 0., .1) : 0;
    if (away > 500 && low) l.low = 1, l.rest = 1, l.sim.init = l.sim.init && l.body == body;   // was already sitting: no uncurling
    l.rest = std::clamp(l.rest + (l.low > .3 ? 1 : -1) * std::clamp(dt, 0., .1) * 1.8, 0., 1.);
    for (int k = 0; k < info.hips; ++k) legs = legs + (in.cap[k].b - hips) * (1. / info.hips);
    bool lying = info.torso >= 0 && std::fabs(unit(in.cap[info.torso].b - in.cap[info.torso].a, {0, 0, 1}).z) < .5;
    V3 across = hc.a - hc.b;   // towards the right side
    double w = l.rest * l.rest * (3 - 2 * l.rest);
    if (l.rest <= 0 || (!chair && low)) l.sat = 0;
    if (l.sat > 0) in.groundZ += l.sat * (chair ? 1 : w);      // the seat is there at once; getting up it sinks away
    if (l.look.rest) curl(in, hips, across, legs, lying, l.look.rest == 1 ? 1 : -1, w, l.sat > 0);
    else if (l.sat > 0) perch(in, apply(apply({0, 0, 0}, reinterpret_cast<const float*>(body + MView)), inv), unit(turn(turn({-1, 0, 0}, reinterpret_cast<const float*>(body + MView)), inv), {-1, 0, 0}), .50, w);
#ifdef OWO_DEV
    g_now.hips = hips; g_now.across = across; g_now.legs = legs; g_now.lying = lying; g_now.side = l.look.rest == 1 ? 1 : -1;
#endif
    thump(in, l.mood, l.rest);
  }

  // On a mount the tail lies on its back.
  if (uintptr_t mount = rd<uintptr_t>(body + MParent); valid(mount) && rd<uint32_t>(mount + MLoaded)) if (uintptr_t mm = rd<uintptr_t>(mount + MBones); valid(mm)) {
    static std::map<std::string, body::Info> known; auto it = known.find(pathOf(mount));
    if (it == known.end()) {
      uintptr_t sh = rd<uintptr_t>(mount + MShared), mh = rd<uintptr_t>(sh + SHeader), skin = rd<uintptr_t>(sh + SSkin);
      it = known.emplace(pathOf(mount), valid(mh) && valid(skin) ? body::mountBack(mh, skin, 0) : body::Info()).first; logf("mount %s: %d pieces", pathOf(mount), it->second.limbs);
      for (int i = 0; i < it->second.limbs; ++i) { const body::Limb& b = it->second.limb[i]; logf("  bone %d from %.2f %.2f to %.2f %.2f radius %.2f", b.bone, b.a.x, b.a.z, b.b.x, b.b.z, b.r); }
    }
    double size = len(turn({0, 0, 1}, reinterpret_cast<const float*>(mount + MView)));
    for (int i = 0; i < it->second.limbs && in.caps < kMaxCaps; ++i) { const body::Limb& b = it->second.limb[i]; const float* m = reinterpret_cast<const float*>(mm + b.bone * 0x40); in.cap[in.caps++] = {apply(apply(vec(b.a), m), inv), apply(apply(vec(b.b), m), inv), b.r * size}; }
  }
  if (l.rest < 1) {
    Input clear = in; clearPose(clear, unit(turn(turn({-1, 0, 0}, reinterpret_cast<const float*>(body + MView)), inv), {-1, 0, 0}));
    double k = 1 - l.rest;
    for (int i = 1; i < kPts; ++i) in.pose[i] = in.pose[i] + (clear.pose[i] - in.pose[i]) * k;
  }
  if (l.wind != 0) in.wind = unit(turn(turn({-1, 0, 0}, rv), inv), {}) * l.wind;

  on = g_physOn;
  Tuning feel = g_phys;
  double stiff = std::pow(1.6, 1 - 2 * l.look.v[5]) * ((l.look.shape == 8 || l.look.shape == 9) ? 2 : 1);   // stubby tails barely swing
  feel.freqRoot *= stiff; feel.freqTip *= stiff; feel.damping *= 1.5 - l.look.v[5];
  feel = brisk(weighed(feel, weight, l.water), l.mood, style.hz);
  if (on) step(l.sim, in, dt, feel); else l.sim.init = false;
  l.ms = ms; l.body = body; l.seen = GetTickCount();
  for (int k = 0; k < kPts && on; ++k) out[k] = l.sim.x[k];
  if (g_measure && on) {
    measure(l, in, info, body, inv, dt, scale);
#ifdef OWO_DEV
    if (g_rec) {
      const char* n = pathOf(body); if (const char* q = strrchr(n, '\\')) n = q + 1; strncpy_s(g_now.name, n, _TRUNCATE);
      g_now.size = sizeof g_now; g_now.tail = tailModel; g_now.frames = l.stat.frames; g_now.verts = (int)g_recVerts.size() / 3; g_now.dt = dt; g_now.rest = l.rest; g_now.wind = l.wind; g_now.scale = scale; g_now.feel = feel;
      g_now.back = unit(turn(turn({-1, 0, 0}, reinterpret_cast<const float*>(body + MView)), inv), {-1, 0, 0}); g_now.in.wind = in.wind; memcpy(g_now.x, l.sim.x, sizeof g_now.x);
      fwrite(&g_now, sizeof g_now, 1, g_rec); fwrite(g_recVerts.data(), 4, g_recVerts.size(), g_rec);
    }
#endif
    V3 across = unit(turn(turn({0, 1, 0}, reinterpret_cast<const float*>(body + MView)), inv), {0, 1, 0}); double y = dot(l.sim.x[kSeg] - l.sim.x[0], across), z = l.sim.x[kSeg].z - l.sim.x[0].z;
    if (l.stat.frames > 6) l.stat.side[y > 0] = std::max(l.stat.side[y > 0], std::fabs(y)), l.stat.rise[0] = std::min(l.stat.rise[0], z), l.stat.rise[1] = std::max(l.stat.rise[1], z);
  }
  if (on) g_lean = (float)len(out[kSeg] - in.pose[kSeg]);
  if (g_live.size() > 200)
    for (auto it = g_live.begin(); it != g_live.end();) it = it->second.body && GetTickCount() - it->second.seen > 60000 ? g_live.erase(it) : std::next(it);
  QueryPerformanceCounter(&t1); g_simTicks += t1.QuadPart - t0.QuadPart; ++g_simRuns;
  LeaveCriticalSection(&g_cs);
  if (!on) for (int k = 0; k < kPts; ++k) out[k] = in.pose[k];

  V3 at = pv[0], ex{1, 0, 0}, ey{0, 1, 0}, ez{0, 0, 1};
  // Each bone starts from the turn of the one before it, so a tail that is curled right round doesn't twist.
  auto turned = [&](V3 p) { return ex * p.x + ey * p.y + ez * p.z; };
  for (int k = 0; k < kSeg; ++k) {
    // turn bone k + 1 about its pivot, from the posed direction to the simulated one, in view space
    V3 seg = pv[k + 1] - pv[k], u0 = unit(seg, {0, 0, -1}), u = turned(u0), d = unit(turn(out[k + 1] - out[k], view), u), ax = cross(u, d);
    double c = dot(u, d), f = c > -.999 ? 1 / (1 + c) : 0;
    auto swing = [&](V3 p) { return p * c + cross(ax, p) + ax * (dot(ax, p) * f); };
    ex = swing(ex); ey = swing(ey); ez = swing(ez);
    for (int twin = 0; twin <= (int)tufted; ++twin) {
    double wide = twin ? thick * bushy : thick;
    auto rot = [&](V3 p) { return turned(p * wide + u0 * (dot(p, u0) * (1 - wide))); };   // thicker across, not along
    float* m = mats + (twin ? kPts + k : k + 1) * 16;
    for (int row = 0; row < 4; ++row) {
      V3 p{m[row * 4], m[row * 4 + 1], m[row * 4 + 2]};
      p = row < 3 ? rot(p) : rot(p - pv[k]) + at;
      m[row * 4] = (float)p.x, m[row * 4 + 1] = (float)p.y, m[row * 4 + 2] = (float)p.z;
    }
    }
    at = at + d * len(seg);
  }
}

// ------------------------------------------------------------------------------------------------- ears
struct EarSet {
  Look look; Acting acting; tail::Mood mood; std::string shown; body::Head head; uint64_t key = 0; float out[2] = {}, low[2] = {};   // low: the same for its root; out: how far from the head's middle each ear stands
  DWORD at = 0, next[2] = {}, since[2] = {};      // twitches
};
std::unordered_map<uintptr_t, EarSet> g_ears;     // by ear model
float earPlace(const Look& l) { return std::clamp(look::kEars[l.ear].place + (l.earSpread - 128) / 127.f * 16, 4.f, 85.f) * .0174533f; }

float earMove(const Look& l, int i) { return (l.earMove[i] - 128) / 127.f; }     // -1 to 1

// Where the ears of this body go: on its skull, or on the hair it has now. Main thread, under the lock.
void placeEars(EarSet& e, uintptr_t body) {
  uintptr_t sh = rd<uintptr_t>(body + MShared), h = rd<uintptr_t>(sh + SHeader), skin = rd<uintptr_t>(sh + SSkin); const int* on = rd<const int*>(body + 0x98);
  if (!valid(h) || !valid(skin)) return;
  bool known = valid(reinterpret_cast<uintptr_t>(on)); uint32_t ns = rd<uint32_t>(skin + 0x18); uintptr_t sub = rd<uintptr_t>(skin + 0x1C);
  uint64_t key = h * 31ull + e.look.ear * 1000 + e.look.earSpread + e.look.earMove[1] * 100003ull;
  for (uint32_t s = 0; s < ns && s < 512 && known; ++s) if (rd<uint16_t>(sub + s * 0x20) < 100) key = key * 1099511628211ull + (on[s] != 0);
  uintptr_t helmet = 0;
  for (uintptr_t c = rd<uintptr_t>(body + MFirstChild), n = 0; valid(c) && n < 64; c = rd<uintptr_t>(c + MNextSibling), ++n)
    if (rd<int>(c + MAttachId) == 11 && rd<uint32_t>(c + MLoaded)) helmet = c;
  uintptr_t hh = helmet ? rd<uintptr_t>(rd<uintptr_t>(helmet + MShared) + SHeader) : 0, hs = helmet ? rd<uintptr_t>(rd<uintptr_t>(helmet + MShared) + SSkin) : 0;
  if (!valid(hh) || !valid(hs)) hh = 0;
  key = key * 1099511628211ull + hh;
  if (key == e.key) return;
  e.key = key; e.head = body::readHead(h, skin, 0); const body::Head& d = e.head; if (d.bone < 0) return;
  const float a = earPlace(e.look), front = .7f * earMove(e.look, 1), round = std::sqrt(1 - front * front) * d.r, least = round * .6f;      // the head is narrower towards the face and the back
  for (int s = 0; s < 2; ++s) {
    float hit[5]; int n = 0;      // the middle one of five lines around the place: a single spike of hair must not lift the ear
    for (int k = 0; k < 5; ++k) {
      float b = a + (k == 1 ? -.2f : k == 2 ? .2f : 0); body::P3 from = d.middle; from.x += front * d.r + (k == 3 ? .25f * d.r : k == 4 ? -.25f * d.r : 0);
      float o = body::through(h, skin, 0, from, s ? -sinf(b) : sinf(b), cosf(b), d.r * 2.2f, true, [&](int i, int id) { return id == 0 || !known || on[i]; });
      if (o > least) hit[n++] = o;
    }
    // On a helmet they stand on its outside; the roots stay in the head.
    float shell[3]; int m = 0;
    for (int k = 0; k < 3 && hh; ++k) {
      float b = a + (k == 1 ? -.2f : k == 2 ? .2f : 0); body::P3 from{d.middle.x + front * d.r - d.top.x, d.middle.y - d.top.y, d.middle.z - d.top.z};
      float o = body::through(hh, hs, 0, from, s ? -sinf(b) : sinf(b), cosf(b), d.r * 3, true, [](int, int) { return true; });
      if (o > least) shell[m++] = o;
    }
    std::sort(shell, shell + m);
    std::sort(hit, hit + n); e.low[s] = n ? hit[0] : round; e.out[s] = n ? std::min(hit[n / 2], e.low[s] + .3f * d.r) : round;
    if (m) e.out[s] = std::max(e.out[s], std::min(shell[m / 2], e.low[s] + 1.2f * d.r));
  }
  logf("ears on %s: bone %d middle %.3f %.3f %.3f radius %.3f at %.3f %.3f", pathOf(body), d.bone, d.middle.x, d.middle.y, d.middle.z, d.r, e.out[0], e.out[1]);
}
bool headMatrix(uintptr_t ears, float* out) {
  uintptr_t body = rd<uintptr_t>(ears + MParent), mats = valid(body) && rd<uint32_t>(body + MLoaded) ? rd<uintptr_t>(body + MBones) : 0; if (!valid(mats)) return false;
  EnterCriticalSection(&g_cs); auto e = g_ears.find(ears); body::Head d = e != g_ears.end() ? e->second.head : body::Head(); LeaveCriticalSection(&g_cs);
  if (d.bone < 0) return false;
  const float* b = reinterpret_cast<const float*>(mats + d.bone * 0x40); memcpy(out, b, 64);
  tail::V3 m = apply(vec(d.middle), b); out[12] = (float)m.x; out[13] = (float)m.y; out[14] = (float)m.z; return true;
}
// Puts each ear's bone in its place. head: the matrix from headMatrix, whose origin is the middle of the head.
void poseEars(uintptr_t ears, const float* head) {
  float* mats = rd<float*>(ears + MBones); uintptr_t h = rd<uintptr_t>(rd<uintptr_t>(ears + MShared) + SHeader);
  if (!valid(reinterpret_cast<uintptr_t>(mats)) || !valid(h) || rd<uint32_t>(h + 0x34) != 5) return;
  using namespace tail; constexpr double deg = 3.14159265358979 / 180;
  EnterCriticalSection(&g_cs);
  auto it = g_ears.find(ears); if (it == g_ears.end()) { LeaveCriticalSection(&g_cs); return; }
  EarSet& e = it->second; DWORD now = GetTickCount(); const Acting& a = e.acting; bool go = g_view.wag && a.on(now);
  e.mood.ease(go && (a.act == kWagging || a.act == kFlick) ? a.zest : 0, go && a.act == kPuffed ? 1 : 0, go && a.act == kDrooping ? 1 : 0, false, 1, e.at ? (now - e.at) * .001 : 0); e.at = now;
  const look::Ear& k = look::kEars[e.look.ear]; double normal = e.head.r / .08, size = normal * (.4 + 1.2 * e.look.earSize / 255.), place = earPlace(e.look);
  double r[2], low[2], twitch[2];
  for (int s = 0; s < 2; ++s) {
    if (!e.next[s] || (int32_t)(now - e.next[s]) > 30000) e.next[s] = now + 1000 + rand() % 9000;
    if ((int32_t)(now - e.next[s]) >= 0) { e.since[s] = now; e.next[s] = now + (rand() % 3 ? 3000 + rand() % 12000 : 350); }   // now and then twice in a row
    double t = (now - e.since[s]) / 260.; twitch[s] = g_view.wag && e.look.wag < 3 && e.since[s] && t < 1 ? std::sin(3.14159 * t) * (1 - .4 * t) : 0;
    r[s] = e.out[s] - .10 * e.head.r;      // the base sinks in a little
    low[s] = e.low[s] - .10 * e.head.r;
  }
  Mood m = e.mood; double spread = (e.look.earSpread - 128) / 127. * 28, front = .7 * earMove(e.look, 1) * e.head.r, lift = .5 * earMove(e.look, 0) * e.head.r, spin = 90 * earMove(e.look, 2), tilt = 50 * earMove(e.look, 3);
  LeaveCriticalSection(&g_cs);
  for (int i = 0; i < 4; ++i) {     // the ears, then their roots, which stay as they are
    int s = i & 1; if (i == 2) m = Mood();
    if (i > 1) twitch[s] = 0, r[s] = low[s], size = std::min(size, normal);   // big ears would push theirs out of the other side
    double side = s ? -1 : 1, point = side * deg * (k.point + spread + 38 * m.droop + 14 * m.puff - 6 * m.wag + 7 * twitch[s]), yaw = side * deg * (k.yaw + spin + 30 * m.puff + 32 * twitch[s]), back = deg * (4 - tilt + 48 * m.puff + 12 * m.droop + 6 * twitch[s]);
    V3 at{front, side * std::sin(place) * r[s], std::cos(place) * r[s] + (i > 1 ? std::min(lift, 0.) : lift)};
    float* out = mats + (i + 1) * 16;
    for (int row = 0; row < 4; ++row) {
      V3 v = row == 3 ? at : V3{row == 0 ? size : 0., row == 1 ? size : 0., row == 2 ? size : 0.};
      if (row < 3) { v = rotate(v, {0, 0, 1}, yaw); v = rotate(v, {0, 1, 0}, -back); v = rotate(v, {1, 0, 0}, -point); }
      v = row == 3 ? apply(v, head) : turn(v, head);
      out[row * 4] = (float)v.x; out[row * 4 + 1] = (float)v.y; out[row * 4 + 2] = (float)v.z; out[row * 4 + 3] = row == 3 ? 1.f : 0.f;
    }
  }
}
bool headSafe(uintptr_t ears, float* out) { __try { return headMatrix(ears, out); } __except (EXCEPTION_EXECUTE_HANDLER) { unlockAfterFault(); ++g_faults; return false; } }

// ------------------------------------------------------------------------------------------------- collars
enum Part { kBand, kStuds, kSpikes, kFrontStuds, kFrontSpikes, kBell, kPlate, kPlateAside, kRound, kHeart, kBone, kCowbell, kConePart, kParts };
struct Bob { tail::V3 d{0, 0, -1}, v{}, lag{}; };      // something hanging: which way, how fast that turns, and the same a moment ago
struct Collar {
  Look look; std::string name, shown; const neck::Ring* ring = nullptr; conefit::Cone cone; uint64_t coneKey = 0; int who = 0;     // who: 0 in a frame, 1 you, 2 somebody else
  Bob bob[2]; tail::V3 at[2], speed[2]; uint32_t ms = 0; DWORD seen = 0, rang = 0, gap = 450;
};
std::unordered_map<uintptr_t, Collar> g_collars;      // by collar model
struct Rings { bool mine = true, others = true, voices = true; } g_rings;
enum CueKind { kVoice, kMyBell, kOtherBell };
struct Loudness { double mine = 1, others = 1, voices = 1, bellYards = 20, voiceReach = 1, falloff = 1; } g_loud;      // from the options; falloff: how strongly it gets quieter with distance, 1 as in nature
struct Said { DWORD at = 0; int what = 0; }; std::unordered_map<uint64_t, Said> g_said;      // who made which sound when
struct Cue { std::string name; tail::V3 at; uint64_t guid; double full, most; bool flat; double loud = 1; int what = 0; DWORD from = 0; int kind = kVoice; };      // a sound to play: loud up to `full` yards, gone at `most`; it moves with guid; from: not before then; flat: in a window, not in the world
std::vector<Cue> g_cues; double g_shake = 0;           // g_shake: the bell's strongest shake, for tests

const neck::Ring* neckOf(uintptr_t body, int height) {
  static std::map<std::pair<std::string, int>, neck::Ring> known; if (known.size() > 600) { for (auto& c : g_collars) c.second.ring = nullptr; known.clear(); }
  auto key = std::make_pair(std::string(pathOf(body)), height); auto it = known.find(key);
  if (it == known.end()) {
    uintptr_t sh = rd<uintptr_t>(body + MShared), h = rd<uintptr_t>(sh + SHeader), skin = rd<uintptr_t>(sh + SSkin);
    it = known.emplace(key, valid(h) && valid(skin) ? neck::measure(h, skin, 0, (height - 128) / 127. * .9) : neck::Ring()).first; const neck::Ring& r = it->second;
    if (height == 128) logf("neck of %s: %s %.3f at %.3f %.3f", pathOf(body), r.ok ? "ok" : "none", r.r, r.mid.x, r.mid.z);
  }
  return it->second.ok ? &it->second : nullptr;
}
// The cone of shame around what this body shows on its head now. key: of what the cone in `to` was made for. Main thread.
void fitCone(uintptr_t body, const neck::Ring& ring, int height, uint64_t& key, conefit::Cone& to) {
  uintptr_t sh = rd<uintptr_t>(body + MShared), h = rd<uintptr_t>(sh + SHeader), skin = rd<uintptr_t>(sh + SSkin); const int* on = rd<const int*>(body + 0x98); if (!valid(h) || !valid(skin)) return;
  const bool known = valid(reinterpret_cast<uintptr_t>(on)); const uint32_t ns = rd<uint32_t>(skin + 0x18); const uintptr_t sub = rd<uintptr_t>(skin + 0x1C);
  uint64_t k = 14695981039346656037ull + height; auto mix = [&](uint64_t v) { k = (k ^ v) * 1099511628211ull; };
  for (const char* p = pathOf(body); *p; ++p) mix((uint8_t)*p);
  for (uint32_t s = 0; s < ns && s < 512 && known; ++s) { const int id = rd<uint16_t>(sub + s * 0x20); if (id < 400 || id / 100 == 7) mix(on[s] != 0 ? s + 1 : 0); }      // the face, hair, beards and ears: nothing else is on the head
  uintptr_t helmet = 0;
  for (uintptr_t c = rd<uintptr_t>(body + MFirstChild), n = 0; valid(c) && n < 64; c = rd<uintptr_t>(c + MNextSibling), ++n) if (rd<int>(c + MAttachId) == 11 && rd<uint32_t>(c + MLoaded)) helmet = c;
  const uintptr_t hh = helmet ? rd<uintptr_t>(rd<uintptr_t>(helmet + MShared) + SHeader) : 0, hs = helmet ? rd<uintptr_t>(rd<uintptr_t>(helmet + MShared) + SSkin) : 0; const bool worn = valid(hh) && valid(hs);
  if (worn) for (const char* p = pathOf(helmet); *p; ++p) mix((uint8_t)*p);
  if (k == key) return;
  static std::unordered_map<uint64_t, conefit::Cone> made; auto it = made.find(k);
  if (it == made.end()) {
    if (made.size() > 400) made.clear();
    std::vector<tail::V3> more; if (worn) { const body::Head d = body::readHead(h, skin, 0); if (d.bone >= 0) more = conefit::pointsOf(hh, hs, 0, {d.top.x, d.top.y, d.top.z}); }
    it = made.emplace(k, conefit::fit(h, skin, 0, ring, [&](int s, int id) { return known ? on[s] != 0 : id == 0; }, more)).first; const conefit::Cone& c = it->second;
    logf("cone on %s%s%s: %s, leans %.0f, %.3f high, %.3f by %.3f", pathOf(body), worn ? " with " : "", worn ? pathOf(helmet) : "", c.ok ? "ok" : "none", c.tilt, c.high, c.a, c.b);
  }
  EnterCriticalSection(&g_cs); key = k; to = it->second; LeaveCriticalSection(&g_cs);
}
// The matrix that carries the skin at this point of the neck, evened out with its neighbours: a band is stiff.
void neckMatrix(const neck::Ring& r, int col, const float* bones, float* out) {
  for (int i = 0; i < 16; ++i) out[i] = 0;
  for (int k = -2; k <= 2; ++k) { const neck::Bind& b = r.bind[(col + k + 2 * neck::kCols) % neck::kCols]; for (int j = 0; j < 4; ++j) if (b.w[j] > 0) for (int i = 0; i < 16; ++i) out[i] += (float)(b.w[j] * (k ? .15 : .4)) * bones[b.bone[j] * 16 + i]; }
}
bool collarMatrix(uintptr_t c, float* out) {
  uintptr_t body = rd<uintptr_t>(c + MParent), mats = valid(body) && rd<uint32_t>(body + MLoaded) ? rd<uintptr_t>(body + MBones) : 0; if (!valid(mats)) return false;
  EnterCriticalSection(&g_cs); auto e = g_collars.find(c); const neck::Ring* r = e != g_collars.end() ? e->second.ring : nullptr; LeaveCriticalSection(&g_cs);
  if (!r) return false;
  neckMatrix(*r, 0, reinterpret_cast<const float*>(mats), out); tail::V3 m = apply(r->mid, out); out[12] = (float)m.x; out[13] = (float)m.y; out[14] = (float)m.z; out[15] = 1; return true;
}
bool collarSafe(uintptr_t c, float* out) { __try { return collarMatrix(c, out); } __except (EXCEPTION_EXECUTE_HANDLER) { unlockAfterFault(); ++g_faults; return false; } }

void jingle(int kind, uint32_t ticked, bool loud, tail::V3 at, int who) {
  int pick = look::choose(ticked, 0, 4 + kind, (uint32_t)rand(), 0); if (pick < 0) return;      // bells ring by the physics here, which nobody shares: any will do
  EnterCriticalSection(&g_cs);
  if (g_cues.size() < 8) g_cues.push_back({look::kVoices[4 + kind][pick].file, at, who == 1 ? pActivePlayer() : 0, 4, 20, !who, loud ? .5 : .3, 0, 0, who == 2 ? kOtherBell : kMyBell});
  LeaveCriticalSection(&g_cs);
}
// Bends the band around the neck, and lets the bell and the tag swing.
void poseCollar(uintptr_t c) {
  using namespace tail; uintptr_t body = rd<uintptr_t>(c + MParent), h = rd<uintptr_t>(rd<uintptr_t>(c + MShared) + SHeader), scene = rd<uintptr_t>(c + MScene); float* mats = rd<float*>(c + MBones); const float* bones = rd<const float*>(body + MBones);
  if (!valid(reinterpret_cast<uintptr_t>(mats)) || !valid(reinterpret_cast<uintptr_t>(bones)) || !valid(h) || rd<uint32_t>(h + 0x34) != 2 * neck::kCols + 3) return;
  const float *view = reinterpret_cast<const float*>(scene + SceneView), *inv = reinterpret_cast<const float*>(scene + SceneInvView);
  EnterCriticalSection(&g_cs);
  auto it = g_collars.find(c); if (it == g_collars.end() || !it->second.ring) { LeaveCriticalSection(&g_cs); return; }
  Collar& e = it->second; const neck::Ring& r = *e.ring; const Look& l = e.look; const double R = r.r, wide = .5 + l.neck[1] / 255., size = .6 + .8 * l.neck[2] / 255., around = 1 + (l.neck[4] - 128) * (l.neck[4] < 128 ? .4 / 128 : .8 / 127);
  auto put = [&](int bone, V3 x, V3 y, V3 z, V3 at) { float* m = mats + bone * 16; int i = 0; for (V3 v : {x, y, z, at}) { m[i] = (float)v.x; m[i + 1] = (float)v.y; m[i + 2] = (float)v.z; m[i + 3] = i == 12 ? 1.f : 0.f; i += 4; } };
  V3 s[neck::kCols]; float m[neck::kCols][16]; for (int k = 0; k < neck::kCols; ++k) s[k] = r.mid + r.dir(k) * (r.out[k] * around + .04 * R), neckMatrix(r, k, bones, m[k]);
  auto out = [&](int k) { return cross(unit(s[(k + 1) % neck::kCols] - s[(k + neck::kCols - 1) % neck::kCols], {0, 1, 0}), r.up); };
  for (int k = 0; k < neck::kCols; ++k) { V3 x = out(k), y = cross(r.up, x); put(k + 1, turn(x * R, m[k]), turn(y * R, m[k]), turn(r.up * (R * wide), m[k]), apply(s[k], m[k]));
    if (l.collar == look::kCone && e.cone.ok) {      // from the band, which goes with the neck, to the rim, which goes with the head
      const float* H = bones + e.cone.head * 16; V3 X, Z, from = apply(s[k], m[k]); conefit::strip(from, apply(e.cone.rim[k] + r.dir(k) * (r.out[k] * std::max(0., around - 1)), H), unit(turn(x, m[k]), {1, 0, 0}), wide, X, Z);
      put(k + neck::kCols + 3, X, turn(y * R, m[k]), Z, from);
    } else if (l.collar == look::kCone) put(k + neck::kCols + 3, turn(x * (R * r.cone[0] * (.5 + .5 * wide)), m[k]), turn(y * R, m[k]), turn(r.up * (R * wide * r.cone[1]), m[k]), apply(s[k], m[k])); }

  uint32_t ms = rd<uint32_t>(scene + SceneTime); double dt = (int32_t)(ms - e.ms) * .001; DWORD now = GetTickCount(); bool fresh = now - e.seen > 500 || dt < 0 || dt > .5; e.ms = ms; e.seen = now;
  const bool plate = l.tag == 1, hangs = l.tag > 1; const double cols[2] = {plate ? 2.5 : hangs ? 1.5 : 0, l.bell ? -1.5 : 0}, reach[2] = {.36, .32}, rad[2] = {.26, .03};
  for (int b = 0; b < 2; ++b) {
    if (b ? !hangs : !l.bell) continue;
    int c0 = (int)std::floor(cols[b]), k = (c0 + neck::kCols) % neck::kCols, n = (k + 1) % neck::kCols; double f = cols[b] - c0; const float* M = m[f < .5 ? k : n];
    V3 X = unit(lerp(out(k), out(n), f), {1, 0, 0}), S = lerp(s[k], s[n], f); auto world = [&](V3 p) { return apply(apply(p, M), inv); };
    V3 A = world(S + X * (.10 * R) - r.up * (.13 * R * wide)), ahead = unit(world(S + X) - world(S), {1, 0, 0}); double unitLen = len(world(S + r.up * R) - world(S)) * size, L = reach[b] * unitLen;
    // what is under it: from the band down over the chest
    int j = f < .5 ? k : n; V3 under[4] = {world(S + X * (.10 * R) - r.up * (.2 * R * wide))}; for (int i = 0; i < 3; ++i) under[i + 1] = world(r.mid + r.dir(j) * (r.out[j] + r.chest[j][i]) - V3{0, 0, (i + 1) * .5 * R});
    Bob& q = e.bob[b]; auto rest = [&](V3 d, V3* v) {
      for (int i = 0; i < 3; ++i) {
        V3 a = under[i], g = under[i + 1] - a; double w = len(g); if (w < 1e-6) continue; g = g * (1 / w); V3 up = unit(ahead - g * dot(ahead, g), ahead), p = A + d * L; double t = dot(p - a, g), in = rad[b] * unitLen - dot(p - a, up);
        if (t < -.2 * w || t > 1.2 * w || in <= 0 || in > L * 1.5) continue;
        d = unit(p + up * in - A, d); if (v) { double hit = dot(*v, up); if (hit < 0) *v = *v - up * (hit * 1.25); *v = *v - d * dot(*v, d); }
      }
      return d;
    };
    if (fresh || len(A - e.at[b]) > 3 || !g_physOn || len(apply(A, view)) > g_view.move) { q = Bob(); for (int i = 0; i < 4; ++i) q.d = rest(q.d, nullptr); e.speed[b] = {}; }
    else if (dt > 0) {
      V3 v = (A - e.at[b]) * (1 / dt), was = e.speed[b]; e.speed[b] = was + (v - was) * (1 - std::exp(-dt / .045)); V3 pull = (e.speed[b] - was) * (-1 / (dt * 10.7)) + e.speed[b] * -.03; double p = len(pull); if (p > 1.6) pull = pull * (1.6 / p);
      pull.z -= 1; const double loose = l.neck[3] / 255., pace = 10 + 3 * b, damp = .42 - .34 * loose; int steps = std::max(1, (int)std::ceil(dt * 120)); double g = dt / steps;
      for (int i = 0; i < steps; ++i) { V3 a = (pull - q.d * dot(pull, q.d)) * (pace * pace) - q.v * (2 * damp * pace); q.v = q.v + a * g; q.d = unit(q.d + q.v * g, {0, 0, -1}); q.v = q.v - q.d * dot(q.v, q.d); q.d = rest(q.d, &q.v); }
      if (!b) {        // the little ball inside doesn't follow at once
        q.lag = q.lag + (q.v - q.lag) * (1 - std::exp(-dt / .06)); double shake = len(q.v - q.lag); g_shake = std::max(g_shake, shake);
        if (shake > 1.6 && l.bell % 4 && !g_ignored.count(e.name) && now - e.rang > e.gap && (e.who == 2 ? g_rings.others && len(apply(A, view)) < g_loud.bellYards + 30 : g_rings.mine)) e.gap = now - e.rang > 5000 ? 450 : std::min<DWORD>(3500, e.gap + 350 + rand() % 200), e.rang = now, jingle(l.bell % 4, l.sounds[4 + l.bell % 4], shake > 5, A, e.who);      // less and less often on a long run
      }
    }
    e.at[b] = A; V3 z = q.d * -1., x = unit(ahead - z * dot(ahead, z), {1, 0, 0}), y = cross(z, x);
    put(neck::kCols + 1 + b, turn(x * unitLen, view), turn(y * unitLen, view), turn(z * unitLen, view), apply(A, view));
  }
  LeaveCriticalSection(&g_cs);
}

// ------------------------------------------------------------------------------------------------- the light of a worgen's eyes
// On the Cataclysm worgen: where the eye is, which way it looks, and the bone of the head that carries it.
struct EyeAt { int bone, bones; tail::V3 at, out; }; const EyeAt kEyeAt[2] = {{51, 100, {.4285, .0705, 2.4185}, {.65, .66, -.35}}, {53, 100, {.2990, .0640, 2.1860}, {.80, .55, -.20}}};
int cataSex(uintptr_t body) { const char* p = pathOf(body); return strstr(p, "Worgen_M") ? 0 : strstr(p, "Worgen_F") ? 1 : -1; }
std::unordered_map<uintptr_t, std::pair<int, uint32_t>> g_glows;      // by glow model: how strong, and the colour
bool glowMatrix(uintptr_t c, float* out) {
  uintptr_t body = rd<uintptr_t>(c + MParent), mats = valid(body) && rd<uint32_t>(body + MLoaded) ? rd<uintptr_t>(body + MBones) : 0; int sex = valid(mats) ? cataSex(body) : -1; if (sex < 0) return false;
  uintptr_t h = rd<uintptr_t>(rd<uintptr_t>(body + MShared) + SHeader); if (!valid(h) || (int)rd<uint32_t>(h + 0x34) <= kEyeAt[sex].bone) return false;
  memcpy(out, reinterpret_cast<const float*>(mats + kEyeAt[sex].bone * 0x40), 64); tail::V3 m = kEyeAt[sex].at; m.y = 0; m = apply(m, out); out[12] = (float)m.x; out[13] = (float)m.y; out[14] = (float)m.z; return true;
}
// The bones are as the camera sees them: right, up, away from it. So a square stays turned to it by itself; it shrinks as the eye looks away.
void poseGlow(uintptr_t c) {
  using namespace tail; uintptr_t body = rd<uintptr_t>(c + MParent), h = rd<uintptr_t>(rd<uintptr_t>(c + MShared) + SHeader); float* mats = rd<float*>(c + MBones); int sex = cataSex(body);
  if (!valid(reinterpret_cast<uintptr_t>(mats)) || !valid(h) || rd<uint32_t>(h + 0x34) != 3 || sex < 0) return;
  EnterCriticalSection(&g_cs); auto it = g_glows.find(c); int strong = it == g_glows.end() ? 0 : it->second.first; LeaveCriticalSection(&g_cs);
  const EyeAt& e = kEyeAt[sex]; const float* m = rd<const float*>(body + MBones) + e.bone * 16; static const double sizes[skins::kGlows] = {0, .045, .075, .120}; const double unitLen = len(turn({0, 0, 1}, m)), t = GetTickCount() * .001, breath = 1 + .05 * std::sin(t * 2.1) + .02 * std::sin(t * 7.3);
  for (int s = 0; s < 2; ++s) {
    V3 p = e.at, n = e.out; if (s) p.y = -p.y, n.y = -n.y;
    V3 at = apply(p + n * .012, m), to = unit(at * -1., {0, 0, -1}); double seen = std::clamp((dot(unit(turn(n, m), to), to) + .30) / .60, 0., 1.), size = sizes[std::clamp(strong, 0, skins::kGlows - 1)] * unitLen * breath * seen; at = at + to * (.030 * unitLen);
    float* out = mats + (s + 1) * 16; for (int i = 0; i < 16; ++i) out[i] = 0; out[0] = out[5] = out[10] = (float)size; out[12] = (float)at.x; out[13] = (float)at.y; out[14] = (float)at.z; out[15] = 1;
  }
}
bool glowSafe(uintptr_t c, float* out) { __try { return glowMatrix(c, out); } __except (EXCEPTION_EXECUTE_HANDLER) { unlockAfterFault(); ++g_faults; return false; } }

// The worgen's own ears (wearears.h): by body, how they are worn, and the ear's matrix as we left it, so that it isn't done twice when the client did not animate anew.
struct WornEars { wearears::Set set; float left[16] = {}; }; std::unordered_map<uintptr_t, WornEars> g_wornEars;
void bendEars(uintptr_t body, int) {
  EnterCriticalSection(&g_cs); auto it = g_wornEars.find(body); const bool any = it != g_wornEars.end(); WornEars w; if (any) w = it->second; LeaveCriticalSection(&g_cs);
  const int sex = any && rd<uint32_t>(body + MLoaded) ? cataSex(body) : -1; if (sex < 0) return;
  float* mats = rd<float*>(body + MBones); uintptr_t h = rd<uintptr_t>(rd<uintptr_t>(body + MShared) + SHeader); if (!valid(reinterpret_cast<uintptr_t>(mats)) || !valid(h) || (int)rd<uint32_t>(h + 0x34) != wearears::kCount[sex]) return;
  float* ear = mats + wearears::kBones[sex][0].ear * 16; if (!memcmp(ear, w.left, 64)) return;
  const uintptr_t bones = rd<uintptr_t>(h + 0x38); wearears::bend(mats, sex, w.set, [&](int i) { return reinterpret_cast<const float*>(bones + i * 0x6C + 0x60); });
  EnterCriticalSection(&g_cs); it = g_wornEars.find(body); if (it != g_wornEars.end()) memcpy(it->second.left, ear, 64); LeaveCriticalSection(&g_cs);
}
void setWornEars(uintptr_t body, const wearears::Set* want) {      // null: as they are
  if (want && (*want == wearears::kUsual || cataSex(body) < 0)) want = nullptr;
  EnterCriticalSection(&g_cs); if (!want) g_wornEars.erase(body); else { if (g_wornEars.size() > 400) g_wornEars.clear(); g_wornEars[body].set = *want; } LeaveCriticalSection(&g_cs);
}

// The Chimera's head (chimera.h): a model of its own on the body, its bones moved so that it sits on the body's head bone
std::vector<chimera::Def> g_headDefs; std::map<uintptr_t, int> g_worn;      // g_worn: by head model, which one of them
int headBone(uintptr_t body, uintptr_t* header = nullptr) { uintptr_t h = rd<uintptr_t>(rd<uintptr_t>(body + MShared) + SHeader); if (!valid(h)) return -1; if (header) *header = h; const uintptr_t b = rd<uintptr_t>(h + 0x38); for (uint32_t i = 0, n = rd<uint32_t>(h + 0x34); i < n && i < 1000; ++i) if (rd<int>(b + i * 0x6C) == 6) return (int)i; return -1; }
bool seatMatrix(uintptr_t c, float* out) {
  uintptr_t body = rd<uintptr_t>(c + MParent), mats = valid(body) && rd<uint32_t>(body + MLoaded) ? rd<uintptr_t>(body + MBones) : 0; if (!valid(mats) || cataSex(body) < 0) return false;
  const int b = headBone(body); if (b < 0) return false; memcpy(out, reinterpret_cast<const float*>(mats + b * 0x40), 64); return true;
}
bool seatSafe(uintptr_t c, float* out) { __try { return seatMatrix(c, out); } __except (EXCEPTION_EXECUTE_HANDLER) { unlockAfterFault(); ++g_faults; return false; } }
void poseHead(uintptr_t c) {
  uintptr_t body = rd<uintptr_t>(c + MParent), h = rd<uintptr_t>(rd<uintptr_t>(c + MShared) + SHeader), bh = 0; const int sex = cataSex(body), b = headBone(body, &bh); float *mats = rd<float*>(c + MBones), *on = rd<float*>(body + MBones);
  EnterCriticalSection(&g_cs); auto it = g_worn.find(c); const int which = it == g_worn.end() ? 0 : it->second; LeaveCriticalSection(&g_cs);
  if (sex < 0 || b < 0 || !which || which > (int)g_headDefs.size() || !valid(h) || !valid(reinterpret_cast<uintptr_t>(mats)) || !valid(reinterpret_cast<uintptr_t>(on)) || (int)rd<uint32_t>(h + 0x34) <= g_headDefs[which - 1].bone) return;
  chimera::seat(mats, rd<uint32_t>(h + 0x34), g_headDefs[which - 1], sex, on + b * 16, reinterpret_cast<const float*>(rd<uintptr_t>(bh + 0x38) + b * 0x6C + 0x60));
}

typedef void(__fastcall* AnimateFn)(uintptr_t, void*, const float*, void*, void*, float);
AnimateFn oAnimate = nullptr;
template <typename F> void eachChild(uintptr_t model, F f) {
  int n = 0;
  for (uintptr_t c = rd<uintptr_t>(model + MFirstChild); valid(c) && n < 64; c = rd<uintptr_t>(c + MNextSibling), ++n) f(c);
}
bool ours(uintptr_t c) { return rd<int>(c + MAttachId) == kAttachId && (isTail(c) || isEars(c) || isCollar(c) || isGlow(c) || isHead(c)); }

void hideTails(uintptr_t model, int depth) {
  eachChild(model, [depth](uintptr_t c) {
    if (ours(c)) *reinterpret_cast<uint32_t*>(c + MAttachIndex) = kNoIndex;
    else if (depth < 4) hideTails(c, depth + 1);
  });
}
uint32_t attachIndex(uintptr_t body) {
  uintptr_t h = rd<uintptr_t>(rd<uintptr_t>(body + MShared) + SHeader); uint32_t n = rd<uint32_t>(h + 0x10C);
  auto at = [&](uint32_t id) { return id < n ? rd<uint16_t>(rd<uintptr_t>(h + 0x110) + id * 2) : (uint16_t)kNoIndex; };
  if (at(kAttachId) != (uint16_t)kNoIndex) return at(kAttachId);
  // Creature bodies lack that point. The tail is placed by its own matrix, so any point will do for it to be drawn.
  for (uint32_t id = 0; id < n && id < 64; ++id) if (at(id) != (uint16_t)kNoIndex) return at(id);
  return kNoIndex;
}
// Animate itself skips a model it has already done this frame.
void animateOurs(uintptr_t c, uintptr_t model) {
    float m[16];
    bool ears = isEars(c), collar = !ears && isCollar(c), glow = !ears && !collar && isGlow(c), head = !ears && !collar && !glow && isHead(c); if (!(ears ? headSafe(c, m) : head ? seatSafe(c, m) : glow ? glowSafe(c, m) : collar ? collarSafe(c, m) : placementSafe(c, m))) return;
    uint32_t stamp = rd<uint32_t>(c + MFrame);
    oAnimate(c, nullptr, m, reinterpret_cast<void*>(model + MScale), reinterpret_cast<void*>(model + MPos), rd<float>(model + MUniform));
    *reinterpret_cast<uint32_t*>(c + MAttachIndex) = attachIndex(model);
    if (rd<uint32_t>(c + MLoaded) && rd<uint32_t>(c + MFrame) != stamp) { if (ears) poseEars(c, m); else if (collar) poseCollar(c); else if (glow) poseGlow(c); else if (head) poseHead(c); else simulate(c); }   // animated just now, not already done
}
void animateTails(uintptr_t model, int depth) {
  eachChild(model, [model, depth](uintptr_t c) { if (ours(c)) animateOurs(c, model); else if (depth < 4) { if (!g_wornEars.empty()) bendEars(c, 0); animateTails(c, depth + 1); } });
}
// The client can also ask for one of ours by itself (0x714000 sees to it that a model has its place this frame), and would put it on point 35: in the right hand.
int g_strays = 0;
void animateStray(uintptr_t c, int) {
  *reinterpret_cast<uint32_t*>(c + MAttachIndex) = kNoIndex; if (g_strays++ < 20) logf("stray %s", pathOf(c));
  if (uintptr_t body = rd<uintptr_t>(c + MParent); rd<uint32_t>(body + MLoaded)) animateOurs(c, body);      // if there is no place for it yet, it isn't drawn
}
bool oursSafe(uintptr_t c) { __try { return valid(rd<uintptr_t>(c + MParent)) && ours(c); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void tailsSafe(void (*f)(uintptr_t, int), uintptr_t model) { __try { f(model, 0); } __except (EXCEPTION_EXECUTE_HANDLER) { unlockAfterFault(); ++g_faults; } }

// A body in a portrait can be drawn smaller and elsewhere, see portraitFit. Done here, in the matrix it is drawn with. The model's own cameras go where the body
// goes, so only once the camera has been aimed: the client animates the copy for a flat portrait twice, first for the camera and then for the picture.
using body::Fit;
std::map<uintptr_t, Fit> g_fits; std::pair<uintptr_t, Fit> g_photoFit; int g_photoPass = 0;      // by body: in round 3D portraits; the one whose picture is taken right now
const Fit* fitOf(uintptr_t body) { if (g_photoFit.first == body) return g_photoPass++ ? &g_photoFit.second : nullptr; if (g_fits.empty()) return nullptr; auto f = g_fits.find(body); return f == g_fits.end() ? nullptr : &f->second; }
void __fastcall hkAnimate(uintptr_t self, void* edx, const float* parent, void* scale, void* pos, float uni) {
  bool any = g_attached && valid(self); float fitted[16];
  if (any && oursSafe(self)) { tailsSafe(&animateStray, self); return; }
  if (const Fit* f = any && parent ? fitOf(self) : nullptr) {
    const float* own = reinterpret_cast<const float*>(self + 0xBC); float at[3];      // the body's own matrix comes in between: a frame makes it smaller and may turn it
    for (int k = 0; k < 3; ++k) at[k] = f->at[0] * own[k] + f->at[1] * own[4 + k] + f->at[2] * own[8 + k] + own[12 + k] * (1 - f->size);
    for (int k = 0; k < 4; ++k) { for (int i = 0; i < 3; ++i) fitted[i * 4 + k] = parent[i * 4 + k] * f->size; fitted[12 + k] = parent[12 + k] + at[0] * parent[k] + at[1] * parent[4 + k] + at[2] * parent[8 + k]; }
    parent = fitted;
  }
  if (any) tailsSafe(&hideTails, self);
  oAnimate(self, edx, parent, scale, pos, uni);
  const bool worn = valid(self) && !g_wornEars.empty(); if (worn) tailsSafe(&bendEars, self);
  if (any || worn) tailsSafe(&animateTails, self);
}

// ------------------------------------------------------------------------------------------- attaching
std::string gamePath(const std::string& p) { char b[MAX_PATH]; GetModuleFileNameA(nullptr, b, MAX_PATH); *(strrchr(b, '\\') + 1) = 0; return b + p; }

std::string readFile(const std::string& path) {
  std::string s; FILE* f = nullptr;
  if (fopen_s(&f, path.c_str(), "rb") || !f) return s;
  char b[65536]; while (size_t n = fread(b, 1, sizeof b, f)) s.append(b, n);
  fclose(f); return s;
}

// Our files are inside the DLL (build.cmd puts the assets folder there). The client can only read them from disk, so at start
// the ones that are missing or different are written to our folder. coats.bin is used straight from the DLL.
std::string resource(HMODULE m, const char* name, const char* type) {
  HRSRC r = FindResourceA(m, name, type); if (!r) return "";
  return std::string(static_cast<const char*>(LockResource(LoadResource(m, r))), SizeofResource(m, r));
}
int g_unpacked = 0, g_unpackFailed = 0;
BOOL CALLBACK unpackOne(HMODULE m, LPCSTR type, LPSTR name, LONG_PTR) {
  if (IS_INTRESOURCE(name)) return TRUE;
  std::string file = gamePath(std::string(kDir) + (!strcmp(type, "OWO_ICON") ? "icons\\" : !strcmp(type, "OWO_SOUND") ? "sounds\\" : "models\\") + name + (!strcmp(type, "OWO_ICON") ? ".blp" : !strcmp(type, "OWO_SOUND") ? ".wav" : ".m2")), data = resource(m, name, type);
  if (readFile(file) == data) return TRUE;
  // written beside it first and then swapped in: another client may be starting or reading the same file
  std::string part = file + "." + std::to_string(GetCurrentProcessId()); FILE* f = nullptr;
  bool ok = !fopen_s(&f, part.c_str(), "wb") && f && fwrite(data.data(), 1, data.size(), f) == data.size();
  if (f) ok = !fclose(f) && ok;
  ok = ok && MoveFileExA(part.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING);
  if (ok) ++g_unpacked; else { ++g_unpackFailed; logf("cannot write %s (%lu)", file.c_str(), GetLastError()); DeleteFileA(part.c_str()); }
  return TRUE;
}
void unpack(HMODULE m) {
  std::string dir; for (const char* d : {"Interface", "\\AddOns", "\\OwOTails"}) CreateDirectoryA(gamePath(dir += d).c_str(), nullptr);
  for (const char* d : {"\\models", "\\icons", "\\sounds", "\\fur"}) CreateDirectoryA(gamePath(dir + d).c_str(), nullptr);
  EnumResourceNamesA(m, "OWO_MODEL", &unpackOne, 0); EnumResourceNamesA(m, "OWO_ICON", &unpackOne, 0); EnumResourceNamesA(m, "OWO_SOUND", &unpackOne, 0);
  std::string c = resource(m, "COATS", "OWO_DATA"); g_masks.assign(c.begin(), c.end());
  skins::maker.maps.data = resource(m, "SKINS", "OWO_DATA"); skins::maker.maps.reach = resource(m, "REACH", "OWO_DATA"); skins::maker.from = gamePath(std::string(kDir) + "worgen\\"); skins::g_deep = skins::exists(skins::maker.from + "male\\large\\skin00.blp") && skins::exists(skins::maker.from + "female\\large\\skin00.blp"); skins::maker.to = gamePath(std::string(kDir) + "skins\\"); CreateDirectoryA(skins::maker.to.c_str(), nullptr); if (int n = skins::tidy(skins::maker.to)) logf("%d old furs removed", n);
  if (!skins::maker.maps.ok()) logf("skins.bin: unusable");
  if (!skins::maker.maps.reaches()) logf("reach.bin: unusable");
  g_headDefs = chimera::parse(resource(m, "HEADS", "OWO_DATA")); if (g_headDefs.empty()) logf("heads.bin: unusable");
  if (g_masks.size() != (size_t)(look::kPatterns + 2) * look::kW * look::kH * 3) logf("coats.bin: %u bytes, unusable", (unsigned)g_masks.size()), g_masks.clear();
  logf("files: %d written, %d failed", g_unpacked, g_unpackFailed);
}

// Where the client looks up a file (0x647E60). It only knows the loose files under Interface that were there when it
// started, and reads no models from there. So for our folder the disk is asked instead, with "OwOTails\Tail_..." meaning
// a model; every other file goes the client's own way (or customassets.dll's). May run on the client's loading thread.
int(__fastcall* oLocate)(const char* path, char* out, uint32_t size, uint32_t flags, int* type, int* archive);
int __fastcall hkLocate(const char* path, char* out, uint32_t size, uint32_t flags, int* type, int* archive) {
  static const char dir[] = "Interface\\AddOns\\OwOTails\\", models[] = "OwOTails\\";
  bool model = path && !_strnicmp(path, models, sizeof models - 1);
  if (path && out && type && !_strnicmp(path, "Item\\ObjectComponents\\Head\\", 27)) {      // a worgen's helmet (cata.h)
    std::string n = path + 27; size_t dot = n.find_last_of('.');
    if (dot != std::string::npos && dot > 4 && !_strnicmp(n.c_str() + dot - 4, "_Wo", 3)) if (std::string full = gamePath(std::string(kDir) + "worgen\\helmets\\" + n.substr(0, dot) + ".m2"); full.size() < size && GetFileAttributesA(full.c_str()) != INVALID_FILE_ATTRIBUTES) {
      memcpy(out, full.c_str(), full.size() + 1); *type = 0; if (archive) *archive = 0;
      return 1;
    }
  }
  if (path && out && type && (model || !_strnicmp(path, dir, sizeof dir - 1))) {
    std::string full;
    // the menu shows a few of Windows' own fonts: read where they are, never copied
    if (!model) for (const char* f : {"comicbd.ttf", "georgiab.ttf", "impact.ttf", "courbd.ttf", "segoescb.ttf"}) if (!_stricmp(path + sizeof dir - 1, (std::string("fonts\\") + f).c_str())) { char win[MAX_PATH]; if (GetWindowsDirectoryA(win, MAX_PATH)) full = std::string(win) + "\\Fonts\\" + f; }
    if (full.empty()) full = gamePath(model ? std::string(kDir) + "models\\" + (path + sizeof models - 1) : path);
    if (full.size() < size && GetFileAttributesA(full.c_str()) != INVALID_FILE_ATTRIBUTES) {
      memcpy(out, full.c_str(), full.size() + 1); *type = 0;   // 0 = a file on disk
      if (archive) *archive = 0;
      return 1;
    }
  }
  return oLocate(path, out, size, flags, type, archive);
}

// The fur texture for a look, made the first time it is needed. kind: 0 fur, 1 a lightning bolt, 2 glowing cracks, 3 surges.
std::string furTexture(const Look& l, int kind = 0) {
  char light[40]; snprintf(light, sizeof light, "%s_%d_%06X", kind == 1 ? "bolt" : kind == 2 ? "glow" : "surge", kind == 2 ? l.pattern : 0, l.colour[2]);
  std::string rel = std::string(kDir) + "fur\\" + (kind ? light : look::textureKey(l)) + ".blp", full = gamePath(rel);
  if (GetFileAttributesA(full.c_str()) != INVALID_FILE_ATTRIBUTES) return rel;
  if (g_masks.empty()) return "";
  CreateDirectoryA(gamePath(std::string(kDir) + "fur").c_str(), nullptr);
  size_t mi = (size_t)(kind == 3 ? look::kPatterns : l.pattern) * look::kW * look::kH * 3; if (mi + look::kW * look::kH * 3 > g_masks.size()) return "";
  const uint8_t* mask = &g_masks[mi]; std::string blp = kind ? look::lightBlp(mask, l.colour[2], kind >= 2) : look::makeBlp(mask, &g_masks[(look::kPatterns + 1) * look::kW * look::kH * 3], l); FILE* f = nullptr;
  if (fopen_s(&f, full.c_str(), "wb") || !f) { logf("cannot write %s", full.c_str()); return ""; }
  fwrite(blp.data(), 1, blp.size(), f); fclose(f);
  return rel;
}

void wearTexture(uintptr_t model, int slot, const std::string& path) {
  uint32_t flags = 0;
  pTexFlags(&flags, 3, 0, 0, 0, 0, 0, 1, 0);
  if (uintptr_t tex = pTextureCreate(path.c_str(), kItemStatus, flags, 1, 1))   // last 1: loose files allowed
    { pSetTexture(model, slot, tex); pTextureRelease(tex); }
}
void dress(uintptr_t tail, const Look& l) {
  bool storm = !strcmp(look::kShapes[l.shape].file, "Scorpion");
  for (int kind = 0; kind < (storm ? 4 : 1); ++kind) {
  std::string path = furTexture(l, kind);
  if (path.empty()) return;
  wearTexture(tail, kind ? 10 + kind : 2, path);
  }
}

// Hides the tail a body has by itself (tauren) while it wears one of ours. The client keeps a switch per mesh piece
// (+0x98; +0x9C for its second skin) and sets them again when gear changes, so this runs on every update.
// always: also when it wasn't us who hid it. A model frame starts as a copy of the character, whose tail may be hidden.
void hideOwnTail(uintptr_t body, bool hide, bool always = false) {
  struct Skins { std::vector<int> piece[2]; std::vector<int> twin[2]; };
  static std::map<std::string, Skins> known;        // by path: addresses get reused
  static std::map<uintptr_t, uintptr_t> hidden;     // body -> its header
  auto was = hidden.find(body);
  if (!hide && !always && was == hidden.end()) return;
  uintptr_t sh = rd<uintptr_t>(body + MShared), h = rd<uintptr_t>(sh + SHeader);
  if (!hide && was != hidden.end() && was->second != h) { hidden.erase(was); return; }   // another model lives there now
  auto it = known.find(pathOf(body));
  if (it == known.end()) {
    it = known.insert({pathOf(body), {}}).first;
    if (valid(rd<uintptr_t>(sh + SSkin))) it->second.piece[0] = body::ownTail(h, rd<uintptr_t>(sh + SSkin), 0);
    if (valid(rd<uintptr_t>(h + 0x50))) it->second.piece[1] = body::ownTail(h, rd<uintptr_t>(h + 0x50), 0);
    for (int k = 0; k < 2; ++k) if (!it->second.piece[k].empty()) it->second.twin[k] = body::tailTwins(k ? rd<uintptr_t>(h + 0x50) : rd<uintptr_t>(sh + SSkin), 0, it->second.piece[k]);
    if (!it->second.piece[0].empty()) logf("%s has a tail of its own (%u pieces)", pathOf(body), (unsigned)it->second.piece[0].size());
  }
  bool changed = false;
  for (int k = 0; k < 2; ++k) {
    int* on = rd<int*>(body + 0x98 + k * 4);
    if (!valid(reinterpret_cast<uintptr_t>(on))) continue;
    for (size_t j = 0; j < it->second.piece[k].size(); ++j) {
      int i = it->second.piece[k][j], t = it->second.twin[k][j], want = !hide && (t < 0 ? t == -1 : on[t] != 0);
      if ((on[i] != 0) != (want != 0)) on[i] = want, changed = true;
    }
  }
  if (!hide) hidden.erase(body); else if (changed) hidden[body] = h;
  if (changed) pGeosetsChanged(body);
}

// ---- the ears a body has by itself
// A model file was read, and nothing uses it yet: make the ears of a character's body something that can be switched off.
struct OwnEars { uintptr_t header; std::unique_ptr<ownears::Fix> fix; };
std::map<uintptr_t, OwnEars> g_ownEars;     // by the client's shared model; kept, as the client reads from it
typedef int(__fastcall* SkinFn)(uintptr_t shared, void*);
SkinFn oSkin = nullptr;
struct BigHead { uintptr_t header; std::unique_ptr<bighead::Head> head; };
std::map<uintptr_t, BigHead> g_bigHeads;     // the same for the second head of the newer worgen
int addHead(uintptr_t shared, const char* p) {
  uintptr_t h = rd<uintptr_t>(shared + SHeader); if (!valid(h) || rd<uint32_t>(h + 4) != 0x100) return 0;
  auto head = bighead::make(h, 0); if (!head) { logf("%s: no second head, the face stays small", p); return 0; }
  logf("%s: second head of %d triangles in %u pieces, from list %d", p, head->count, (unsigned)head->sharp.size(), head->view); bighead::use(h, *head); g_bigHeads[shared] = {h, std::move(head)}; return 0;
}
int splitEars(uintptr_t shared) {
  const char* p = reinterpret_cast<const char*>(shared + SPath); if (strstr(p, "\\Worgen_M") || strstr(p, "\\Worgen_F")) return addHead(shared, p);      // ours is known by its whole path on the disk if (_strnicmp(p, "Character\\", 10)) return 0;
  uintptr_t h = rd<uintptr_t>(shared + SHeader); if (!valid(h) || rd<uint32_t>(h + 4) != 0x100) return 0;
  auto fix = ownears::make(h, 0, p); if (!fix) return 0;
  logf("%s: own ears can be hidden (%d triangles split off, %d to close up%s)", p, fix->ears, fix->cap, fix->patch ? ", tail hole patched" : "");
  ownears::use(h, *fix); g_ownEars[shared] = {h, std::move(fix)}; return 0;
}
int splitEarsSafe(uintptr_t shared) { __try { return splitEars(shared); } __except (EXCEPTION_EXECUTE_HANDLER) { return 1; } }
int __fastcall hkSkin(uintptr_t shared, void*) { if (splitEarsSafe(shared)) logf("could not read the ears of a model"); return oSkin(shared, nullptr); }

// Hides or shows them, like the tail above. 2 as the switch of the closing piece means it was us: when the client dresses
// the character again it writes 0 or 1, and then we look anew whether it wants the ears hidden, under a helmet.
void hideOwnEars(uintptr_t body, bool hide) {
  struct Was { uintptr_t header; std::vector<int> ears, tiny; std::vector<std::array<int, 2>> own, cap; bool on; };
  static std::map<uintptr_t, Was> hidden;
  auto was = hidden.find(body); if (!hide && was == hidden.end()) return;
  uintptr_t sh = rd<uintptr_t>(body + MShared), h = rd<uintptr_t>(sh + SHeader), skin = rd<uintptr_t>(sh + SSkin); int* on = rd<int*>(body + 0x98);
  if (was != hidden.end() && was->second.header != h) { hidden.erase(was); was = hidden.end(); if (!hide) return; }
  if (!valid(skin) || !valid(reinterpret_cast<uintptr_t>(on))) return;
  uint32_t ns = rd<uint32_t>(skin + 0x18); uintptr_t subs = rd<uintptr_t>(skin + 0x1C); if (!valid(subs) || ns > 512) return;
  bool changed = false; auto put = [&](int i, int v) { if ((uint32_t)i < ns && on[i] != v) on[i] = v, changed = true; };
  if (was == hidden.end()) {
    if (hidden.size() > 400) hidden.clear();
    Was w{h}; for (uint32_t s = 0; s < ns; ++s) { int id = rd<uint16_t>(subs + s * 0x20); if (id == 702) w.ears.push_back(s); else if (id == 701) w.tiny.push_back(s); }
    auto f = g_ownEars.find(sh); if (f != g_ownEars.end() && f->second.header == h && skin == rd<uintptr_t>(h + 0x50)) w.own = f->second.fix->own, w.cap = f->second.fix->caps;
    for (auto& c : w.cap) w.tiny.erase(std::remove(w.tiny.begin(), w.tiny.end(), c[0]), w.tiny.end());
    w.on = false; for (int i : w.ears) w.on |= on[i] != 0; if (w.ears.empty()) w.on = true;
    was = hidden.insert({body, std::move(w)}).first;
  }
  Was& w = was->second;
  if (!w.cap.empty() && !w.ears.empty() && on[w.cap[0][0]] < 2 && on[w.ears[0]]) w.on = true;
  else if (!w.cap.empty() && !w.ears.empty() && on[w.cap[0][0]] == 1) w.on = false;
  for (int i : w.ears) put(i, !hide && w.on);
  for (int i : w.tiny) put(i, !hide && !w.on);
  for (auto& i : w.own) put(i[0], !hide && on[i[1]]);
  for (auto& i : w.cap) put(i[0], hide ? on[i[1]] ? 2 : 0 : !w.on);
  if (!hide) hidden.erase(was);
  if (changed) pGeosetsChanged(body);
}

// The second head with the large picture of a face, or the usual one ("").
void setFace(uintptr_t body, const std::string& picture) {
  if (cataSex(body) < 0) return;
  static std::map<uintptr_t, std::pair<uintptr_t, std::string>> worn; auto it = worn.find(body); if (picture.empty() && it == worn.end()) { if (g_bigHeads.empty()) return; }
  uintptr_t sh = rd<uintptr_t>(body + MShared), h = rd<uintptr_t>(sh + SHeader), skin = rd<uintptr_t>(sh + SSkin); int* on = rd<int*>(body + 0x98); auto g = g_bigHeads.find(sh);
  if (g == g_bigHeads.end() || g->second.header != h || !valid(skin) || !valid(reinterpret_cast<uintptr_t>(on)) || skin != rd<uintptr_t>(h + 0x50) + g->second.head->view * 0x2C) return;
  const bighead::Head& b = *g->second.head; const uintptr_t* tex = rd<const uintptr_t*>(body + 0xA4); bool want = !picture.empty() && valid(reinterpret_cast<uintptr_t>(tex));
  if (want && (it == worn.end() || it->second.first != h || it->second.second != picture || !tex[b.texture])) {
    if (worn.size() > 400) worn.clear();
    wearTexture(body, bighead::kTexture, picture); worn[body] = {h, picture}; tex = rd<const uintptr_t*>(body + 0xA4);
  }
  want = want && tex[b.texture]; if (!want && it != worn.end() && picture.empty()) worn.erase(it);
  bool changed = false; auto put = [&](int i, bool v) { if ((on[i] != 0) != v) on[i] = v, changed = true; }; for (int i : b.sharp) put(i, want); for (int i : b.usual) put(i, !want);
  if (changed) pGeosetsChanged(body);
}

struct Played { uintptr_t model = 0; int id = 0; DWORD at = 0; } g_played;      // what OwOTailPlay shows
bool swims(uintptr_t unit) { uintptr_t m = rd<uintptr_t>(unit + 0x118); return valid(m) && rd<uint32_t>(m + 0x40) & 0x200000; }      // the movement flags, everybody's
Seat seatOf(uintptr_t unit) { uintptr_t f = rd<uintptr_t>(unit + UnitFields); return {valid(f) ? (int)(rd<uint32_t>(f + 0x228) & 0xFF) : -1, true, swims(unit)}; }     // UNIT_FIELD_BYTES_1: 1 floor, 2 and 4-6 chairs, 3 asleep
Seat seatShown(uintptr_t model) { return {g_played.model == model && GetTickCount() - g_played.at < 500 && g_played.id >= 102 && g_played.id <= 104 ? g_played.id - 98 : -1, false, g_played.model == model && GetTickCount() - g_played.at < 500 && g_played.id >= 41 && g_played.id <= 45}; }

bool bodyKnown(uintptr_t body) { EnterCriticalSection(&g_cs); bool ok = bodyInfo(body).ok; LeaveCriticalSection(&g_cs); return ok; }
// Not drawn until our hook has given it its place: this often happens after the body was animated, and the client would draw it in the right hand once.
void hang(uintptr_t model, uintptr_t body) {
  pAttach(model, body, kAttachId); *reinterpret_cast<uint32_t*>(model + MAttachIndex) = kNoIndex; pRelease(model);      // the body holds the only reference now
}
// Makes the body's tail match: none (null), or this look. Main thread only.
// out: false draws it back in, and takes it off once it is gone. Only the world uses that.
void setTail(uintptr_t body, const Look* want, double wind, bool dead = false, bool out = true, bool grow = false, const Acting* acting = nullptr, Seat seat = {}) {
  const bool beast = want && isBeast(body);
  if (want && (want->when == 2 || !(beast ? want->beast && bodyKnown(body) : isPlayerBody(body)))) want = nullptr;
  uintptr_t tail = findTail(body);
  if (want && !out) {
    EnterCriticalSection(&g_cs);
    auto l = g_live.find(tail); bool gone = !tail || l == g_live.end() || l->second.grown <= 0 || GetTickCount() - l->second.grownAt > 1000;
    LeaveCriticalSection(&g_cs);
    if (gone) want = nullptr;
  }
  std::string file = want ? std::string(g_view.hd ? "HD_" : "LP_") + look::kShapes[want->shape].file : "";
  if (tail && want) {   // another shape needs another model
    const char* p = strstr(pathOf(tail), "ail_"); 
    if (!p || _stricmp(p + 4, file.c_str())) { pDetach(tail); tail = 0; ++g_detached; }
  }
  if (tail && !want) { pDetach(tail); ++g_detached; }
  if (!beast) hideOwnTail(body, want != nullptr);
  if (!want) return;
  bool fresh = !tail;
  if (fresh) {
    tail = pCreateModel(rd<uintptr_t>(body + MScene), (std::string("OwOTails\\Tail_") + file + ".m2").c_str(), 0);
    if (!tail) return;
    if (!isTail(tail)) {   // files missing: the client hands out its error cube
      pRelease(tail);
      static bool told = false; if (!told) {
        told = true; logf("tail models missing");
        pExecute("DEFAULT_CHAT_FRAME:AddMessage('OwO Tails: the tail models could not be loaded. Can the game write to its folder Interface/AddOns/OwOTails?', 1, .3, .3)", "OwOTails");
      }
      return;
    }
  }
  EnterCriticalSection(&g_cs);
  Live& l = g_live[tail];
  if (fresh) { l = Live(); l.grownAt = GetTickCount(); if (grow) l.grown = 0; }
  l.out = out;
  l.acting = acting ? *acting : Acting();
  l.look = *want; l.wind = wind; l.dead = dead; l.seat = seat; std::string key = look::textureKey(*want); bool same = l.shown == key; l.shown = key;
  LeaveCriticalSection(&g_cs);
  if (!same) dress(tail, *want);
  // no tufts at all: the collars, the second piece of the model, are switched off
  if (look::tufted(want->shape, g_view.hd) && rd<uint32_t>(tail + MLoaded)) {
    bool changed = false;
    for (int k = 0; k < 2; ++k) { int* on = rd<int*>(tail + 0x98 + k * 4); if (valid(reinterpret_cast<uintptr_t>(on)) && (on[1] != 0) != (want->bushy > 0)) on[1] = want->bushy > 0, changed = true; }
    if (changed) pGeosetsChanged(tail);
  }
  if (!fresh) return;
  hang(tail, body);
  if (g_attached++ < 60) logf("attached %s to %s (index %d)", pathOf(tail), pathOf(body), rd<int>(tail + MAttachIndex));
}

// The same for the ears.
void setEars(uintptr_t body, const Look* want, const Acting* acting) {
  if (want && (!want->ear || !isPlayerBody(body))) want = nullptr;
  hideOwnEars(body, want && want->bare);
  uintptr_t ears = findTail(body, true); std::string file = want ? look::kEars[want->ear].file : "";
  if (ears) {
    const char* p = want ? strstr(pathOf(ears), "Ears_") : nullptr; size_t n = file.size();
    if (!p || _strnicmp(p + 5, file.c_str(), n) || (p[5 + n] && p[5 + n] != '.')) { pDetach(ears); EnterCriticalSection(&g_cs); g_ears.erase(ears); LeaveCriticalSection(&g_cs); ears = 0; }
  }
  if (!want) return;
  bool fresh = !ears;
  if (fresh) {
    ears = pCreateModel(rd<uintptr_t>(body + MScene), ("OwOTails\\Ears_" + file + ".m2").c_str(), 0); if (!ears) return;
    if (!isEars(ears)) { pRelease(ears); return; }
  }
  EnterCriticalSection(&g_cs);
  if (g_ears.size() > 400) g_ears.clear();
  EarSet& e = g_ears[ears]; if (fresh) e = EarSet();
  e.look = *want; e.acting = acting ? *acting : Acting(); placeEars(e, body);
  std::string key = look::earKey(*want); bool same = e.shown == key; e.shown = key;
  LeaveCriticalSection(&g_cs);
  if (!same && !g_masks.empty()) {
    std::string rel = std::string(kDir) + "fur\\" + key + ".blp", full = gamePath(rel);
    if (GetFileAttributesA(full.c_str()) == INVALID_FILE_ATTRIBUTES) {
      std::string blp = look::earBlp(&g_masks[(look::kPatterns + 1) * look::kW * look::kH * 3], *want); FILE* f = nullptr;
      if (fopen_s(&f, full.c_str(), "wb") || !f) logf("cannot write %s", full.c_str()); else fwrite(blp.data(), 1, blp.size(), f), fclose(f);
    }
    wearTexture(ears, 2, rel);
  }
  if (!fresh) return;
  hang(ears, body);
  if (g_attached++ < 60) logf("attached %s to %s", pathOf(ears), pathOf(body));
}

// The fonts for the collar. Three are the game's own, which GDI only knows after they were read from its files.
const char* fontName(int font) {
  static const struct { const char *name, *file; } fonts[8] = {{"Comic Sans MS"}, {"Friz Quadrata TT", "Fonts\\FRIZQT__.TTF"}, {"Morpheus", "Fonts\\MORPHEUS.TTF"}, {"Skurri", "Fonts\\SKURRI.TTF"}, {"Georgia"}, {"Impact"}, {"Courier New"}, {"Segoe Script"}};
  static bool read[8]; const auto& f = fonts[font & 7];
  if (f.file && !read[font & 7]) {
    read[font & 7] = true; void* data = nullptr; uint32_t size = 0; DWORD n = 0;
    if (pFileLoad(0, f.file, &data, &size, 0, 1, 0) && data) { if (!AddFontMemResourceEx(data, size, nullptr, &n)) logf("font %s not usable", f.file); pFileUnload(data); } else logf("font %s not found", f.file);
  }
  return f.name;
}
// Words for the plate or a tag, as large as fits: how much ink each point has.
std::vector<uint8_t> letters(std::string text, int w, int h, double fill, int face) {
  std::vector<uint8_t> out(w * h); constexpr int S = 4; std::vector<std::string> lines(1);
  if (text.size() > 11 && text.find('\n') == std::string::npos) { size_t best = 0; for (size_t i = 1; i < text.size(); ++i) if (text[i] == ' ' && std::abs((int)i * 2 - (int)text.size()) < std::abs((int)best * 2 - (int)text.size())) best = i; if (best) text[best] = '\n'; }
  for (char c : text) if (c == '\n') { if (lines.size() < 3) lines.emplace_back(); } else lines.back() += c;
  BITMAPINFO bi = {}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w * S, -h * S, 1, 32, BI_RGB}; uint32_t* px = nullptr; HDC dc = CreateCompatibleDC(nullptr); HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, reinterpret_cast<void**>(&px), nullptr, 0);
  if (dc && bm && px) {
    HGDIOBJ old = SelectObject(dc, bm); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, 0xFFFFFF);
    for (int size = h * S; size > 8; size -= 4) {
      HFONT font = CreateFontA(-size, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, fontName(face)); HGDIOBJ was = SelectObject(dc, font);
      int wide = 0, high = (int)(size * 1.12); for (auto& s : lines) { SIZE e = {}; GetTextExtentPoint32A(dc, s.c_str(), (int)s.size(), &e); wide = std::max<int>(wide, e.cx); }
      bool fits = wide <= w * S * fill && high * (int)lines.size() <= h * S * .92;
      if (fits) { TEXTMETRICA tm; GetTextMetricsA(dc, &tm); int y = (h * S - high * (int)lines.size()) / 2 - (tm.tmHeight - high) / 2 - size / 14; for (auto& s : lines) { SIZE e = {}; GetTextExtentPoint32A(dc, s.c_str(), (int)s.size(), &e); TextOutA(dc, (w * S - e.cx) / 2, y, s.c_str(), (int)s.size()); y += high; } GdiFlush(); }
      SelectObject(dc, was); DeleteObject(font); if (fits) break;
    }
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { int sum = 0; for (int j = 0; j < S; ++j) for (int i = 0; i < S; ++i) sum += px[(y * S + j) * w * S + x * S + i] & 255; out[y * w + x] = (uint8_t)(sum / (S * S)); }
    SelectObject(dc, old);
  }
  if (bm) DeleteObject(bm); if (dc) DeleteDC(dc); return out;
}
// The cone of shame, for those on the ignore list. Only this player sees it: nothing is sent.
bool g_coneOn = true;
bool shamed(const char* name) { return g_coneOn && g_view.show && name && !g_ignored.empty() && g_ignored.count(name); }
// The same for the collar. name: whose it is, for a plate without words.
void setCollar(uintptr_t body, const Look* want, const char* name, int who) {
  static Look cone; if (who != 1 && isPlayerBody(body) && shamed(name)) { cone = want ? *want : Look(); if (!cone.collar) cone.tag = 1, cone.bell = 0, cone.neckColour[0] = 0x3E6FA8; cone.collar = look::kCone; want = &cone; }
  if (want && (!want->collar || !isPlayerBody(body))) want = nullptr;
  uintptr_t c = findOurs(body, "Neck_"); const neck::Ring* ring = want ? neckOf(body, want->neck[0]) : nullptr;
  if (!ring) { if (c) { pDetach(c); EnterCriticalSection(&g_cs); g_collars.erase(c); LeaveCriticalSection(&g_cs); } return; }
  bool fresh = !c; if (fresh) { c = pCreateModel(rd<uintptr_t>(body + MScene), "OwOTails\\Neck_Collar.m2", 0); if (!c) return; if (!isCollar(c)) { pRelease(c); return; } }
  EnterCriticalSection(&g_cs);
  if (g_collars.size() > 400) g_collars.clear();
  Collar& e = g_collars[c]; if (fresh) e = Collar(); e.look = *want; e.name = name ? name : ""; e.ring = ring; e.who = who;
  std::string text = want->tag ? g_ignored.count(e.name) ? "IGNORED" : want->words.empty() ? e.name : want->words : "", key; uint32_t hash = 2166136261u; for (char x : text) hash = (hash ^ (uint8_t)x) * 16777619u;
  char b[96]; snprintf(b, sizeof b, "neck2%s%s_%06X_%06X_%06X_%08X", want->bell > 4 ? "c" : "", want->collar == look::kCone ? "k" : "", want->neckColour[0], want->neckColour[1], want->neckColour[2], text.empty() ? 0 : hash ^ (want->font * 8 + want->ink) * 0x9E3779B1u); key = b; bool same = e.shown == key; e.shown = key;
  LeaveCriticalSection(&g_cs);
  if (want->collar == look::kCone) fitCone(body, *ring, want->neck[0], e.coneKey, e.cone);
  if (!same) {
    std::string rel = std::string(kDir) + "fur\\" + key + ".blp", full = gamePath(rel);
    if (GetFileAttributesA(full.c_str()) == INVALID_FILE_ATTRIBUTES) {
      std::string blp = look::collarBlp(*want, letters(text, 160, 64, .78, want->font), letters(text.size() > 4 ? text.substr(0, 1) : text, 64, 64, .55, want->font)); FILE* f = nullptr;
      if (fopen_s(&f, full.c_str(), "wb") || !f) logf("cannot write %s", full.c_str()); else fwrite(blp.data(), 1, blp.size(), f), fclose(f);
    }
    wearTexture(c, 2, rel);
  }
  if (rd<uint32_t>(c + MLoaded)) {
    const int s = want->collar, t = want->tag; const bool on[kParts] = {true, s == 2, s == 3, s == 2 && t != 1, s == 3 && t != 1, want->bell > 0 && want->bell < 5, t == 1 && !want->bell, t == 1 && want->bell, t == 2, t == 3, t == 4, want->bell > 4, s == look::kCone}; bool changed = false;
    for (int k = 0; k < 2; ++k) { int* sw = rd<int*>(c + 0x98 + k * 4); if (valid(reinterpret_cast<uintptr_t>(sw))) for (int i = 0; i < kParts; ++i) if ((sw[i] != 0) != on[i]) sw[i] = on[i], changed = true; }
    if (changed) pGeosetsChanged(c);
  }
  if (!fresh) return;
  hang(c, body); if (g_attached++ < 60) logf("attached %s to %s", pathOf(c), pathOf(body));
}

// And for the light of the eyes; null takes it off.
void setGlow(uintptr_t body, const skins::Eyes* want) {
  if (want && (!want->glow || cataSex(body) < 0)) want = nullptr;
  uintptr_t c = findOurs(body, "Eyes_"); if (!want) { if (c) { pDetach(c); EnterCriticalSection(&g_cs); g_glows.erase(c); LeaveCriticalSection(&g_cs); } return; }
  bool fresh = !c; if (fresh) { c = pCreateModel(rd<uintptr_t>(body + MScene), "OwOTails\\Eyes_Glow.m2", 0); if (!c) return; if (!isGlow(c)) { pRelease(c); return; } }
  EnterCriticalSection(&g_cs); if (g_glows.size() > 400) g_glows.clear(); auto it = g_glows.find(c); const bool same = !fresh && it != g_glows.end() && it->second.second == want->light; g_glows[c] = {want->glow, want->light}; LeaveCriticalSection(&g_cs);
  if (!same) {
    char n[40]; snprintf(n, sizeof n, "fur\\glow1_%06X.blp", want->light & 0xFFFFFF); std::string rel = std::string(kDir) + n, full = gamePath(rel);
    if (GetFileAttributesA(full.c_str()) == INVALID_FILE_ATTRIBUTES && !skins::write(full, skins::glowBlp(want->light))) logf("cannot write %s", full.c_str());
    wearTexture(c, 2, rel);
  }
  if (!fresh) return;
  hang(c, body); if (g_attached++ < 60) logf("attached %s to %s", pathOf(c), pathOf(body));
}

// ---- the Chimera's head
std::string clientFile(const std::string& name) { void* d = nullptr; uint32_t n = 0; std::string s; if (pFileLoad(0, name.c_str(), &d, &n, 0, 1, 0) && d) { s.assign(static_cast<const char*>(d), n); pFileUnload(d); } return s; }
// Its model file, cut out of the client's own once per start. False if the client has another one.
bool headReady(int which) {
  static std::map<int, bool> done; auto it = done.find(which); if (it != done.end()) return it->second; if (which < 1 || which > (int)g_headDefs.size()) return false;
  const chimera::Def& e = g_headDefs[which - 1]; const std::string m = chimera::cut(clientFile(e.model), e), full = gamePath(std::string(kDir) + "models\\Head_" + e.name + ".m2"); const bool ok = !m.empty() && (readFile(full) == m || skins::write(full, m));
  if (!ok) logf("no %s head: %s", e.name.c_str(), m.empty() ? "the client's model is another one" : "cannot write it"); return done[which] = ok;
}
// Its pictures: painted on a thread of their own, as it takes a moment; until then the game's
std::string headPicture(int which, const skins::Skin* s, bool eye) {
  const chimera::Def& e = g_headDefs[which - 1]; const std::string game = eye ? e.picture.substr(0, e.picture.size() - 4) + "_eye.blp" : e.picture; if (!s || (eye ? !s->eyes.own() : s->pattern < 0)) return game;
  char b[96]; if (eye) snprintf(b, sizeof b, "head1_%s_eye_%06X.blp", e.name.c_str(), s->eyes.iris & 0xFFFFFF); else snprintf(b, sizeof b, "head1_%s%s_%06X_%06X_%06X.blp", e.name.c_str(), s->pattern == skins::kLeopard ? "_spots" : "", s->colour[skins::kFur] & 0xFFFFFF, s->colour[skins::kBelly] & 0xFFFFFF, s->pattern == skins::kLeopard ? s->colour[skins::kMark] & 0xFFFFFF : 0);
  const std::string rel = std::string(kDir) + "fur\\" + b, full = gamePath(rel); if (GetFileAttributesA(full.c_str()) != INVALID_FILE_ATTRIBUTES) return rel;
  static std::set<std::string> asked; if (asked.size() < 2000 && asked.insert(full).second) {
    std::string from = clientFile(game), model = eye ? "" : readFile(gamePath(std::string(kDir) + "models\\Head_" + e.name + ".m2")); const skins::Skin own = *s;
    std::thread([from, model, full, own, eye, which] { skins::Pic p; if (!chimera::readDxt(from, p)) return; const std::string o = eye ? chimera::eyes(p, own.eyes.iris) : model.empty() ? "" : chimera::paint(p, model, g_headDefs[which - 1], own); if (!o.empty()) skins::write(full, o); }).detach();
  }
  return game;
}
// Which pieces of the body go: face, hair on the head, mane, beard and ears. What the client had shown is put back afterwards.
void hideHead(uintptr_t body, bool hide) {
  struct Was { uintptr_t header; std::map<int, int> had; }; static std::map<uintptr_t, Was> hidden; auto w = hidden.find(body); if (!hide && w == hidden.end()) return;
  uintptr_t sh = rd<uintptr_t>(body + MShared), h = rd<uintptr_t>(sh + SHeader), skin = rd<uintptr_t>(sh + SSkin); int* on = rd<int*>(body + 0x98); if (w != hidden.end() && w->second.header != h) { hidden.erase(w); if (!hide) return; w = hidden.end(); }
  if (!valid(skin) || !valid(reinterpret_cast<uintptr_t>(on))) return; const uint32_t ns = rd<uint32_t>(skin + 0x18); const uintptr_t subs = rd<uintptr_t>(skin + 0x1C); if (!valid(subs) || ns > 512) return; bool changed = false;
  if (!hide) { for (auto [i, v] : w->second.had) if ((uint32_t)i < ns && !on[i] && v) on[i] = v, changed = true; hidden.erase(w); if (changed) pGeosetsChanged(body); return; }
  if (w == hidden.end()) { if (hidden.size() > 400) hidden.clear(); w = hidden.insert({body, {h, {}}}).first; }
  std::set<int> gone; auto g = g_bigHeads.find(sh); if (g != g_bigHeads.end() && g->second.header == h) for (auto* v : {&g->second.head->usual, &g->second.head->sharp, &g->second.head->crown}) gone.insert(v->begin(), v->end());
  for (uint32_t i = 0; i < ns; ++i) { const int id = rd<uint16_t>(subs + i * 0x20); if (((id > 0 && id < 300) || gone.count(i)) && on[i]) w->second.had[i] = on[i], on[i] = 0, changed = true; }
  if (changed) pGeosetsChanged(body);
}
void setHead(uintptr_t body, int want, const skins::Skin* fur) {      // 0: the body's own
  if (want && (cataSex(body) < 0 || !headReady(want))) want = 0;
  uintptr_t c = findOurs(body, "Head_"); if (c) { EnterCriticalSection(&g_cs); const bool same = want && g_worn[c] == want; if (!same) g_worn.erase(c); LeaveCriticalSection(&g_cs); if (!same) pDetach(c), c = 0; }
  static std::map<uintptr_t, std::string> shown; hideHead(body, want != 0); if (!want) return;
  const bool fresh = !c; if (fresh) { c = pCreateModel(rd<uintptr_t>(body + MScene), ("OwOTails\\Head_" + g_headDefs[want - 1].name + ".m2").c_str(), 0); if (!c) return; if (!isHead(c)) { pRelease(c); return; } EnterCriticalSection(&g_cs); if (g_worn.size() > 400) g_worn.clear(); g_worn[c] = want; LeaveCriticalSection(&g_cs); }
  const std::string a = headPicture(want, fur, false), b = g_headDefs[want - 1].name == "Cat" ? headPicture(want, fur, true) : ""; if (shown.size() > 400) shown.clear(); std::string& is = shown[c]; if (fresh || is != a + b) { is = a + b; wearTexture(c, chimera::kFurSlot, a); if (!b.empty()) wearTexture(c, chimera::kEyeSlot, b); }
  if (!fresh) return; hang(c, body); if (g_attached++ < 60) logf("attached %s to %s", pathOf(c), pathOf(body));
}

// ---- wagging. Emotes come from the server's packet, so this works in every language and for everybody in sight.
DWORD between(double a, double b) { return (DWORD)(1000 * (a + (b - a) * rand() / RAND_MAX)); }
void act(uint64_t guid, Act what, double seconds, double zest) { if (guid && what) g_acting[guid] = {what, GetTickCount(), (DWORD)(seconds * 1000), zest}; }
// ---- sounds with a place in the world. The game's own FMOD plays them and turns them with the camera, whose place the game tells it all the
// time. How loud they are is worked out here, from the character, because the camera may be far behind it.
struct Fmod {
  void*(__stdcall* load)(int index, const char* data, uint32_t mode, int offset, int length); signed char(__stdcall* range)(void*, float, float); int(__stdcall* play)(int channel, void* sample, void* dsp, signed char paused);
  signed char(__stdcall* place)(int channel, const float* at, const float* speed); signed char(__stdcall* volume)(int channel, int); signed char(__stdcall* pause)(int channel, signed char); signed char(__stdcall* playing)(int channel); signed char(__stdcall* stop)(int channel);
  signed char(__stdcall* levels)(int channel, float* l, float* r); bool ok = false;
} g_fmod;
struct Playing { int channel; Cue cue; int id = 0; }; std::vector<Playing> g_playing; std::map<std::string, void*> g_samples; std::string g_heard;
void(__stdcall* oFmodClose)(); void __stdcall hkFmodClose() { g_playing.clear(); g_samples.clear(); oFmodClose(); }      // the game restarts its sound: the samples are gone with it
void findFmod() {
  HMODULE m = GetModuleHandleA("fmod.dll"); if (!m) return; auto get = [&](auto& f, const char* name) { f = reinterpret_cast<std::remove_reference_t<decltype(f)>>(GetProcAddress(m, name)); return f != nullptr; };
  void* close = reinterpret_cast<void*>(GetProcAddress(m, "_FSOUND_Close@0"));
  g_fmod.ok = close && get(g_fmod.load, "_FSOUND_Sample_Load@20") && get(g_fmod.range, "_FSOUND_Sample_SetMinMaxDistance@12") && get(g_fmod.play, "_FSOUND_PlaySoundEx@16") && get(g_fmod.place, "_FSOUND_3D_SetAttributes@12") &&
    get(g_fmod.volume, "_FSOUND_SetVolume@8") && get(g_fmod.pause, "_FSOUND_SetPaused@8") && get(g_fmod.playing, "_FSOUND_IsPlaying@4") && get(g_fmod.stop, "_FSOUND_StopSound@4") && get(g_fmod.levels, "_FSOUND_GetCurrentLevels@12") &&
    MH_CreateHook(close, reinterpret_cast<void*>(&hkFmodClose), reinterpret_cast<void**>(&oFmodClose)) == MH_OK && MH_EnableHook(close) == MH_OK;
}
struct Shown { int id; std::string name; const char* type; uint64_t guid; double yards, volume; bool flat; };      // for /tails debug sound
std::vector<Shown> g_soundLog; bool g_showSounds = false; int g_soundId = 0;
double setting(const char* name, double other) { static const auto find = reinterpret_cast<uintptr_t(__fastcall*)(const char*)>(0x63DEC0); uintptr_t v = find(name); return valid(v) ? rd<float>(v + 0x24) : other; }
bool whereIs(uint64_t guid, tail::V3& at) {
  uintptr_t u = guid ? pObjectPtr(kPlayer, nullptr, guid, 0) : 0; if (!valid(u)) return false;
  at = {rd<float>(u + UnitPos), rd<float>(u + UnitPos + 4), rd<float>(u + UnitPos + 8) + 1.5}; return true;
}
// 0 to 1, at this many yards
double loudness(const Cue& c, double d) {
  const double reach = c.flat ? 1 : c.kind == kOtherBell ? g_loud.bellYards / 20 : c.kind == kVoice ? g_loud.voiceReach : 1, full = c.full * reach, most = c.most * reach, mine = c.kind == kOtherBell ? g_loud.others : c.kind == kMyBell ? g_loud.mine : g_loud.voices;
  return std::clamp(std::pow(full / std::max(full, d), g_loud.falloff) * std::clamp((most - d) / (most * .3), 0., 1.) * c.loud * mine * (c.name.find('\\') == std::string::npos ? 1 : .7), 0., 1.);
}
void tune(int channel, Cue& c) {
  tail::V3 me; whereIs(c.guid, c.at); if (!whereIs(pActivePlayer(), me)) me = c.at; if (c.flat) c.at = me;
  double d = tail::len(c.at - me), v = loudness(c, d) * setting("SoundVolume", 1); float at[3] = {(float)-c.at.y, (float)c.at.z, (float)c.at.x};
  g_fmod.volume(channel, (int)std::lround(255 * std::clamp(v, 0., 1.))); g_fmod.place(channel, at, nullptr);
  char b[160]; snprintf(b, sizeof b, "%s %.1f yards, volume %d", c.name.c_str(), d, (int)std::lround(255 * std::clamp(v, 0., 1.))); g_heard = b;
}
void* sample(const std::string& name) {      // ours are in this DLL, the game's come from its own files
  void*& s = g_samples[name]; if (s || !g_fmod.ok) return s;
  static HMODULE self = nullptr; if (!self) GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(&sample), &self);
  if (name.find('\\') == std::string::npos) { std::string d = resource(self, name.c_str(), "OWO_SOUND"); if (!d.empty()) s = g_fmod.load(-1, d.data(), 0x8000, 0, (int)d.size()); }
  else if (!name.compare(0, 7, "worgen\\")) { std::string d; if (FILE* f = _fsopen(gamePath(std::string(kDir) + name).c_str(), "rb", _SH_DENYNO)) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) d.append(b, n); fclose(f); } if (!d.empty()) s = g_fmod.load(-1, d.data(), 0x8000, 0, (int)d.size()); }
  else { void* d = nullptr; uint32_t n = 0; if (pFileLoad(0, ("Sound\\" + name).c_str(), &d, &n, 0, 1, 0) && d) { s = g_fmod.load(-1, static_cast<const char*>(d), 0x8000, 0, (int)n); pFileUnload(d); } }
  if (s) g_fmod.range(s, 100000, 1000000); else logf("sound %s not loaded", name.c_str());      // no fading by FMOD
  return s;
}
void playCues() {      // on the main thread, every frame
  for (size_t i = 0; i < g_playing.size();) if (g_fmod.playing(g_playing[i].channel)) tune(g_playing[i].channel, g_playing[i].cue), ++i; else g_playing.erase(g_playing.begin() + i);
  if (g_cues.empty()) return;
  EnterCriticalSection(&g_cs); std::vector<Cue> cues; cues.swap(g_cues); LeaveCriticalSection(&g_cs); if (!pActivePlayer()) return;
  for (Cue& c : cues) {
    if (c.from && (int)(GetTickCount() - c.from) < 0) { EnterCriticalSection(&g_cs); g_cues.push_back(c); LeaveCriticalSection(&g_cs); continue; }
    if (c.from) whereIs(c.guid, c.at);
    if (!g_fmod.ok) { pExecute(("PlaySoundFile('Interface\\\\AddOns\\\\OwOTails\\\\sounds\\\\" + c.name + ".wav')").c_str(), "OwOTails"); continue; }
    if (c.flat) for (size_t i = 0; i < g_playing.size(); ++i) if (g_playing[i].cue.flat) g_fmod.stop(g_playing[i].channel), g_playing.erase(g_playing.begin() + i--);      // one preview at a time
    if (setting("MasterSoundEffects", 1) == 0) continue;
    if (tail::V3 me; !c.flat && whereIs(pActivePlayer(), me) && loudness(c, tail::len(c.at - me)) < .004) continue;      // too far away, or turned down
    if (c.kind == kOtherBell && std::count_if(g_playing.begin(), g_playing.end(), [](const Playing& p) { return p.cue.kind == kOtherBell; }) >= 6) continue;      // a raid full of bells
    void* s = sample(c.name); if (!s) continue;
    int channel = g_fmod.play(-1, s, nullptr, 1); if (channel < 0) continue;
    tune(channel, c); g_fmod.pause(channel, 0); g_playing.push_back({channel, c, ++g_soundId});
    if (tail::V3 me = c.at; g_showSounds && g_soundLog.size() < 50) { whereIs(pActivePlayer(), me); const double d = tail::len(c.at - me); const char* type = c.what > 0 && c.what < 6 ? look::kKindNames[c.what - 1] : c.kind == kMyBell || c.kind == kOtherBell ? "bell" : c.flat ? "preview" : "worgen"; g_soundLog.push_back({g_soundId, c.name, type, c.guid, d, loudness(c, d), c.flat}); }
  }
}
// A voice. Not again while it still sounds.
const Look* lookOf(uint64_t g, uintptr_t u, uint64_t me);
bool ignored(uintptr_t unit) { const char* n = g_ignored.empty() || !valid(unit) ? nullptr : pPlayerName(unit, 0); return n && g_ignored.count(n); }
namespace worgen { std::string recording(uintptr_t unit, const char* line, uint32_t take); }
uint32_t halfMinute() { FILETIME t; GetSystemTimeAsFileTime(&t); return (uint32_t)(((uint64_t)t.dwHighDateTime << 32 | t.dwLowDateTime) / 300000000ull); }      // world time, so the same everywhere
// how: 0 an emote or guild chat, 1 said (quieter, and not as far), 2 yelled (carries further)
void say(uint64_t guid, int what, int how = 0) {
  static const double reach[] = {1, .6, 1.5}, loud[] = {1, .6, 1};
  static const struct { const char* name; DWORD ms; double full, most; } sounds[] = {{""}, {"purr", 3000, 5, 30}, {"meow", 900, 8, 45}, {"bark", 700, 10, 60}, {"pant", 2300, 5, 30}, {"howl", 3000, 15, 100}};
  if (!what) return;
  static std::map<std::pair<uint64_t, int>, std::pair<uint32_t, int>> made; if (made.size() > 2000) made.clear();      // counted even when it isn't heard: the others count it too
  uint32_t half = halfMinute(); auto& count = made[{guid, what}]; if (count.first != half) count = {half, 0}; const int nth = count.second++;
  uint64_t me = pActivePlayer(); uintptr_t u = pObjectPtr(kPlayer, nullptr, guid, 0); tail::V3 at, my; if (!g_rings.voices || !whereIs(guid, at) || !whereIs(me, my)) return;
  if (ignored(u)) return; const Look* l = lookOf(guid, u, me); const auto& k = sounds[what]; if ((l && l->voice == 3) || tail::len(at - my) > k.most * reach[how] * g_loud.voiceReach) return;
  DWORD now = GetTickCount(); if (g_said.size() > 500) g_said.clear(); Said& s = g_said[guid]; if (s.what && now - s.at < sounds[s.what].ms) return;
  for (Playing& p : g_playing) if (p.cue.guid == guid && p.cue.what == s.what && s.what) return;
  int pick = look::choose(l ? l->sounds[what - 1] : look::kStandard[what - 1], guid, what, half, nth); if (pick < 0) return;
  s = {now, what}; EnterCriticalSection(&g_cs); std::string own = what == 5 && valid(u) ? worgen::recording(u, "howl", half + nth) : "";      // a worgen howls like one
  g_cues.push_back({own.empty() ? look::kVoices[what - 1][pick].file : own, at, guid, k.full * reach[how], k.most * reach[how], false, loud[how], what}); LeaveCriticalSection(&g_cs);
}
// What somebody's emote does to a tail. mine: they used it themselves; otherwise it was used on them.
void emote(uint64_t guid, uint32_t id, bool mine) {
  auto in = [id](std::initializer_list<int> l) { for (int i : l) if (id == (uint32_t)i) return true; return false; };
  if (in({56, 58, 62, 79, 110, 111, 122, 134, 225, 328, 364})) act(guid, kWagging, mine ? 3 : 6, mine ? .7 : 1);   // hug, kiss, massage, scratch, comfort, cuddle, praise, soothe, love, flirt, pat
  else if (in({60, 45, 23, 76, 20, 52, 21, 5, 24, 26, 243, 343, 15, 54, 34, 365, 100, 123, 163, 205, 121})) act(guid, kWagging, 4, .85);   // laughing, cheering, clapping, happy, dance, victory, purr, smile, bark, pounce
  else if (in({101, 55, 48, 53, 17, 102, 97, 363, 78, 33, 19, 7, 67, 114, 126})) act(guid, kWagging, 2.2, .6);   // greetings, thanks, wink, nod
  else if (in({142, 73, 116, 96, 13, 132, 9, 137, 49, 91, 2, 43})) act(guid, kFlick, .5, .9);                 // tickle, poke, lick, tap, bonk, sniff, bite, tease, surprised
  else if (in({204, 75, 88, 98, 3, 129, 46, 183, 136, 305})) act(guid, kPuffed, 4, 1);                            // growl, roar, snarl, threaten, angry, shoo, glare, taunt, charge
  else if (in({130, 89, 77, 113, 119, 133, 42, 203})) act(guid, mine ? kPuffed : kDrooping, mine ? 2 : 5, mine ? .5 : 1);   // slap, spit, rude, insult, mock, snub, frown
  else if (mine && in({31, 65, 85, 103, 28, 223, 71, 14, 99, 6, 84, 69})) act(guid, kDrooping, 5, .9);        // cry, mourn, sigh, whine, cower, scared, plead, bored, tired, shy, panic
}
bool __fastcall collect(void* ctx, void*, uint64_t guid) { static_cast<std::vector<uint64_t>*>(ctx)->push_back(guid); return true; }

// ---- automatic tails
enum : uint32_t { FBytes0 = 0x90, FGuild = 0x2FC, FBytes = 0x304 };   // race, class, sex; guild number; skin, face, hair style, hair colour
const auto pGuildRecord = reinterpret_cast<uintptr_t(__thiscall*)(uintptr_t cache, uint32_t id, const uint64_t* who, uintptr_t done, void*, int)>(0x560E30);   // as GetGuildInfo does it (0x4C9330)
bool autoLook(uint64_t guid, Look& l, bool keep) {
  static const char* races[] = {"", "Human", "Orc", "Dwarf", "NightElf", "Scourge", "Tauren", "Gnome", "Troll", "Goblin", "BloodElf"};
  uintptr_t u = guid ? pObjectPtr(kPlayer, nullptr, guid, 0) : 0, f = valid(u) ? rd<uintptr_t>(u + UnitFields) : 0; if (!valid(f)) return false;
  uint32_t who = rd<uint32_t>(f + FBytes0), bytes = rd<uint32_t>(f + FBytes), race = who & 255; const char* name = pPlayerName(u, 0);
  if (!race || race > 10 || (!keep && (!name || !*name || !_stricmp(name, "Unknown")))) return false;
  uint32_t sex = who >> 16 & 255, skin = bytes & 255, hair = bytes >> 24;
  // Matching somebody's colours goes by what is on the screen, which morphs can change: race, sex, hair colour, skin
  if (uintptr_t c = keep ? rd<uintptr_t>(u + 0xD30) : 0; valid(c) && rd<uint32_t>(c + 0x18) - 1 < 10) race = rd<uint32_t>(c + 0x18), sex = rd<uint32_t>(c + 0x1C), hair = rd<uint32_t>(c + 0x20), skin = rd<uint32_t>(c + 0x24);
  std::string model = std::string(races[race]) + (sex ? "Female" : "Male");
  return keep ? look::match(model.c_str(), skin, hair, l) : look::automatic(model.c_str(), who >> 8 & 255, skin, hair, name, l);
}
// In the guild whose members all have tails? The client knows every visible player's guild number, and the names it has shown.
bool inGuild(uint64_t g, uintptr_t fields) {
  if (g_guild == "*") return true;     // test switch
  uint32_t id = rd<uint32_t>(fields + FGuild); if (!id || g_guild.empty()) return false;
  Guild& k = g_guilds[id]; DWORD now = GetTickCount();
  if (!k.known && (!k.asked || now - k.asked > 3000)) {
    k.asked = now | 1; uint64_t who = g;
    if (uintptr_t r = pGuildRecord(0xC0E1EC, id, &who, 0x4C9470, nullptr, 0)) k.known = true, k.ours = g_guild == reinterpret_cast<const char*>(r + 4), logf("guild %u is '%s'", id, reinterpret_cast<const char*>(r + 4));
  }
  return k.ours;
}
// asked: also outside that guild
const Look* guildLook(uint64_t g, uintptr_t fields, bool asked) {
  if (!valid(fields) || (!asked && !inGuild(g, fields))) return nullptr;
  uint64_t key = (uint64_t)rd<uint32_t>(fields + FBytes) << 32 | (rd<uint32_t>(fields + FBytes0) & 0xFFFFFF) | 1ull << 31;
  if (g_auto.size() > 1000) g_auto.clear();
  Auto& a = g_auto[g];
  if (a.key != key) { a.ok = autoLook(g, a.look, false); a.key = a.ok ? key : 0; if (a.ok) logf("automatic tail for %s: %s", pPlayerName(pObjectPtr(kPlayer, nullptr, g, 0), 0), look::encode(a.look).c_str()); }
  return a.ok ? &a.look : nullptr;
}

uint64_t playerNamed(const char* name) {
  std::vector<uint64_t> guids; pEnumVisible(&collect, &guids);
  for (uint64_t g : guids) { uintptr_t u = pObjectPtr(kPlayer, nullptr, g, 0); const char* n = valid(u) ? pPlayerName(u, 0) : nullptr; if (n && !_stricmp(n, name)) return g; }
  return 0;
}
void heardEmote(uintptr_t msg) {   // SMSG_TEXT_EMOTE: guid, text emote, variation, length, target's name. Only looked at, not read.
  uint32_t at = rd<uint32_t>(msg + 0x14), size = rd<uint32_t>(msg + 0x10); if (size < at + 20 || size > at + 400) return;
  uintptr_t p = rd<uintptr_t>(msg + 4) - rd<uint32_t>(msg + 8) + at; if (!valid(p)) return;
  uint64_t from = rd<uint64_t>(p); uint32_t id = rd<uint32_t>(p + 8), n = std::min(rd<uint32_t>(p + 16), size - at - 20); char name[64] = "";
  if (n && n < sizeof name) memcpy(name, reinterpret_cast<const char*>(p + 20), n);
  emote(from, id, true); say(from, look::says(id, true, nullptr));
  if (*name) if (uint64_t to = playerNamed(name)) if (to != from) { emote(to, id, false); uintptr_t u = pObjectPtr(kPlayer, nullptr, to, 0); say(to, look::says(id, false, valid(u) ? lookOf(to, u, pActivePlayer()) : nullptr)); }
  logf("emote %u at '%s'", id, name);
}
typedef int(__fastcall* EmoteFn)(void*, uint32_t, uint32_t, uintptr_t);
EmoteFn oEmote = nullptr;
int __fastcall hkEmote(void* a, uint32_t op, uint32_t time, uintptr_t msg) {
  __try { if (valid(msg)) heardEmote(msg); } __except (EXCEPTION_EXECUTE_HANDLER) { ++g_faults; }
  return oEmote(a, op, time, msg);
}
// A calm wag now and then while standing around.
void idle(uint64_t g, uintptr_t unit, const Look& l, bool dead, bool fighting) {
  DWORD now = GetTickCount(); Idle& i = g_idle[g]; float x = rd<float>(unit + UnitPos), y = rd<float>(unit + UnitPos + 4);
  auto later = [&] { return now + (l.wag == 1 ? between(4, 12) : between(20, 60)); };
  if (!i.next || now - i.seen > 10000) i = {now + between(3, 20), now, now, {x, y}};
  i.seen = now;
  if (std::fabs(x - i.at[0]) + std::fabs(y - i.at[1]) > .05f || dead || fighting) i.still = now, i.at[0] = x, i.at[1] = y;
  if ((int32_t)(now - i.next) < 0 || now - i.still < 2500) return;
  i.next = later();
  auto a = g_acting.find(g); if (a == g_acting.end() || !a->second.on(now)) act(g, kWagging, between(15, 40) * .0001, .35 + .3 * rand() / RAND_MAX);
}
const Acting* actingOf(uint64_t g) { auto a = g_acting.find(g); return a == g_acting.end() ? nullptr : &a->second; }

// What this player is to wear: set for them, chosen by them, made for them or automatic. Null: nothing.
const Look* lookOf(uint64_t g, uintptr_t u, uint64_t me) {
  auto it = g_show.find(g);
  const Look* want = g_all ? &g_allLook : nullptr;
  if (it != g_show.end()) want = it->second.on ? &it->second.look : nullptr;
  else if (!want) if (const char* name = pPlayerName(u, 0)) {
    auto d = g_defaults.find(name);
    if (d != g_defaults.end()) want = &d->second;
    else if ((g == me || g_view.autos) && !g_none.count(name)) want = guildLook(g, rd<uintptr_t>(u + UnitFields), g == me || g_autos.count(name));
  }
  return want && !g_all && !look::allowed(want->shape, want->pattern, pPlayerName(u, 0)) ? nullptr : want;
}

bool nearby(uintptr_t a, uintptr_t b) { double d2 = 0; for (int k = 0; k < 3; ++k) { double d = rd<float>(a + UnitPos + k * 4) - rd<float>(b + UnitPos + k * 4); d2 += d * d; } return d2 < 60 * 60; }
#include "cata.h"
#include "sheet.h"
#include "worgen.h"
#include "herd.h"
void dressHead(uintptr_t body, uintptr_t unit, bool close, bool glow) {      // face, eyes and head together: with another head the worgen's own face and glow are gone
  const int head = g_view.show ? worgen::headOf(unit) : 0; setHead(body, head, head ? worgen::furOf(unit) : nullptr); const bool other = head && findOurs(body, "Head_");
  if (!other) setFace(body, close ? worgen::sharpOf(unit) : ""); setGlow(body, glow && !other ? worgen::eyesOf(unit) : nullptr);
}
#include "wild.h"

void photoChecks(uint64_t me);
void update() {
  if (!pActivePlayer()) return;
  uint64_t me = pActivePlayer(); uintptr_t self = pObjectPtr(kPlayer, nullptr, me, 0);
  struct Other { uintptr_t unit, body; const Look* look; bool dead, out; double far2; const Acting* acting; };
  if (g_idle.size() > 400) g_idle.clear();
  if (g_acting.size() > 400) g_acting.clear();
  std::vector<Other> others; std::vector<uint64_t> guids; wild::tidy();
  pEnumVisible(&collect, &guids);
  for (uint64_t g : guids) {
    uintptr_t u = pObjectPtr(kPlayer, nullptr, g, 0);
    if (!valid(u)) continue;
    const bool wolf = worgen::shift(u); herd::tick(u); wild::tick(u);
    uintptr_t body = rd<uintptr_t>(u + UnitModel);
    if (!valid(body) || !rd<uint32_t>(body + MLoaded)) continue;
    const Look* want = lookOf(g, u, me); worgen::Seen& changed = worgen::seen[g]; if (changed.puff && g_view.show && (g == me || !valid(self) || nearby(u, self))) worgen::puff(g, u, changed.puff == 1, want); changed.puff = 0; if (wolf) want = worgen::dress(g, u, want);
    uintptr_t fields = rd<uintptr_t>(u + UnitFields);   // health: the dead don't curl up
    bool dead = valid(fields) && rd<int>(fields + 0x58) <= 0;
    bool out = !want || !want->when || g_combat > 0 || (g_combat < 0 && valid(fields) && rd<uint32_t>(fields + 0xB8) & 0x80000);   // unit flag: in combat
    setWornEars(body, g_view.show ? worgen::earsOf(u) : nullptr); dressHead(body, u, g == me || !valid(self) || nearby(u, self), !dead && g_view.show && (g == me || !valid(self) || nearby(u, self)));
    if (want && want->wag < 2 && g_view.wag) idle(g, u, *want, dead, valid(fields) && rd<uint32_t>(fields + 0xB8) & 0x80000);
    if (g == me || !want) { setTail(body, g_view.show ? want : nullptr, 0, dead, out, want && want->when, actingOf(g), seatOf(u)); setEars(body, g_view.show ? want : nullptr, actingOf(g)); setCollar(body, g_view.show ? want : nullptr, pPlayerName(u, 0), g == me ? 1 : 2); continue; }
    double d2 = 0;
    if (valid(self)) for (int k = 0; k < 3; ++k) { double d = rd<float>(u + UnitPos + k * 4) - rd<float>(self + UnitPos + k * 4); d2 += d * d; }
    if (findTail(body)) d2 *= .8;   // who has one keeps it a little longer, so tails at the limit don't flicker
    if (!out && !findTail(body)) { setTail(body, nullptr, 0); setEars(body, g_view.show && g_view.others && d2 <= g_view.range * g_view.range ? want : nullptr, actingOf(g)); setCollar(body, g_view.show && g_view.others && d2 <= g_view.range * g_view.range ? want : nullptr, pPlayerName(u, 0), 2); continue; }   // hidden ones don't use up a place
    others.push_back({u, body, want, dead, out, d2, actingOf(g)});
  }
  // The nearest ones within the limits; the rest is taken off, which costs nothing.
  std::sort(others.begin(), others.end(), [](const Other& a, const Other& b) { return a.far2 < b.far2; });
  int shown = 0;
  for (const Other& o : others) {
    bool on = g_view.show && g_view.others && shown < g_view.most && o.far2 <= g_view.range * g_view.range;
    shown += on; setTail(o.body, on ? o.look : nullptr, 0, o.dead, o.out, o.look->when, o.acting, seatOf(o.unit)); setEars(o.body, on ? o.look : nullptr, o.acting); setCollar(o.body, on ? o.look : nullptr, pPlayerName(o.unit, 0), 2);
  }
  g_wanted = (int)others.size(); g_shown = shown;
  static DWORD looked = 0; if (GetTickCount() - looked > 400) { looked = GetTickCount(); photoChecks(me); }
}
// What a portrait of this body needs so that its ears stay in it, see body::portraitFit. false: nothing.
bool portraitFit(uintptr_t body, body::Fit& out) {
  const uintptr_t ears = findTail(body, true); if (!ears) return false;
  EnterCriticalSection(&g_cs); auto it = g_ears.find(ears); const bool known = it != g_ears.end() && it->second.head.bone >= 0; EarSet e; if (known) e = it->second; LeaveCriticalSection(&g_cs); if (!known) return false;
  double top, side; look::earReach(e.look, e.head.r, std::max(e.out[0], e.out[1]), top, side);
  return body::portraitFit(rd<uintptr_t>(rd<uintptr_t>(body + MShared) + SHeader), 0, e.head, top, side, out);
}
// The flat round portraits (SetPortraitTexture: unit frames, windows, any addon). The client copies the unit's body into a scene of its own, takes
// everything in the hands and on point 35, so ours too, off the copy, waits until all models and textures are there, draws it once and keeps
// the picture until something about the player changes. So the copy gets its ears and collar back right after that, and a new look asks for a new picture.
constexpr uintptr_t kPortrait = 0x524F60, kStrip = 0x47A230;
const auto pPortraitOld = reinterpret_cast<void(__fastcall*)(const uint64_t* guid)>(0x524E10);      // what the client does itself when somebody changes clothes
typedef void(__fastcall* PortraitFn)(uintptr_t texture, uintptr_t unit); PortraitFn oPortrait = nullptr;
typedef void(__fastcall* StripFn)(uintptr_t body); StripFn oStrip = nullptr;
std::map<uint64_t, std::string> g_photos;        // whose picture was taken, and what they wore on it
bool g_portraits = true; int g_photoCount = 0;
struct Sitting { uintptr_t unit = 0, body = 0; } g_sitting;
std::string lookKey(const Look* l, const char* name) {
  if (!l || (!l->ear && !l->collar)) return "-";
  char b[256]; snprintf(b, sizeof b, "%d %d %d %d.%d.%d.%d %d|%d %d %d %d.%d.%d.%d.%d %06X %06X %06X %d %d|", l->ear, l->earSize, l->earSpread, l->earMove[0], l->earMove[1], l->earMove[2], l->earMove[3], l->bare,
    l->collar, l->bell, l->tag, l->neck[0], l->neck[1], l->neck[2], l->neck[3], l->neck[4], l->neckColour[0], l->neckColour[1], l->neckColour[2], l->font, l->ink);
  return b + (l->ear ? look::earKey(*l) : "") + (l->tag ? l->words.empty() ? name ? name : "" : l->words : "");
}
std::string photoKey(uintptr_t u, const Look* l, const char* name) { const skins::Eyes* e = g_portraits && g_view.show ? worgen::eyesOf(u) : nullptr; char b[24] = ""; if (e) snprintf(b, sizeof b, "|%d%06X", e->glow, e->light); const wearears::Set* w = g_view.show ? worgen::earsOf(u) : nullptr; return lookKey(l, name) + b + (w ? "|" + wearears::name(*w) : "") + (g_view.show && worgen::headOf(u) ? "|h" + std::to_string(worgen::headOf(u)) : "") + (g_portraits && shamed(name) ? "|cone" : ""); }
const Look* photoLook(uint64_t g, uintptr_t u, uint64_t me) {
  const Look* l = g_portraits && g_view.show && (g == me || g_view.others) ? lookOf(g, u, me) : nullptr;
  return l && worgen::isRow(rd<uintptr_t>(u + worgen::UnitRow)) ? worgen::dress(g, u, l) : l;
}
void dressPhoto(uintptr_t body) {
  const uintptr_t u = g_sitting.unit; const uint64_t g = rd<uint64_t>(rd<uintptr_t>(u + 8)); const char* name = pPlayerName(u, 0);
  if (g_photos.size() > 500) g_photos.clear();
  const Look* l = photoLook(g, u, pActivePlayer()); g_photos[g] = photoKey(u, l, name); setWornEars(body, g_view.show ? worgen::earsOf(u) : nullptr); dressHead(body, u, true, g_portraits && g_view.show); if (g_portraits && g_view.show && (worgen::eyesOf(u) || worgen::headOf(u))) g_sitting.body = body;
  if (!l && !(g_portraits && shamed(name))) return;
  setEars(body, l, nullptr); setCollar(body, l, name, 0); g_sitting.body = body; ++g_photoCount;
  Fit fit; if (portraitFit(body, fit)) g_photoFit = {body, fit}, g_photoPass = 0;
}
void dressPhotoSafe(uintptr_t body) { __try { dressPhoto(body); } __except (EXCEPTION_EXECUTE_HANDLER) { unlockAfterFault(); ++g_faults; } }
void __fastcall hkStrip(uintptr_t body) { oStrip(body); if (g_sitting.unit && !g_sitting.body) dressPhotoSafe(body); }
void __fastcall hkPortrait(uintptr_t texture, uintptr_t unit) {
  const uintptr_t ids = valid(unit) ? rd<uintptr_t>(unit + 8) : 0; const Sitting was = g_sitting;
  g_sitting = {valid(ids) && pObjectPtr(kPlayer, nullptr, rd<uint64_t>(ids), 0) == unit ? unit : 0, 0};
  oPortrait(texture, unit); g_sitting = was; g_photoFit.first = 0;      // the copy is gone now; what we know of its ears goes when those are cleaned up, as with every body that leaves
}
// The client keeps the pixels of every portrait it drew: blue, green, red and the round edge, top line first. nullptr: none, or it is being drawn anew.
const uint8_t* photoOf(uint64_t guid, int& side) {
  __try {
    const uint32_t mask = rd<uint32_t>(0xC0CE84), lo = (uint32_t)guid; if (mask == ~0u) return nullptr;
    const uintptr_t slot = rd<uintptr_t>(0xC0CE7C) + (lo & mask) * 12, link = rd<uintptr_t>(slot);
    int most = 5000; for (uintptr_t n = rd<uintptr_t>(slot + 8); n && !(n & 1) && most--; n = rd<uintptr_t>(n + link + 4)) if (rd<uint32_t>(n) == lo && rd<uint64_t>(n + 0x18) == guid) {
      const uint32_t count = rd<uint32_t>(n + 0x2C); const uintptr_t px = rd<uintptr_t>(n + 0x30); if (rd<uint8_t>(n + 0x20) || !valid(px)) return nullptr;
      for (side = 32; side <= 256; side *= 2) if (count == (uint32_t)(side * side)) return reinterpret_cast<const uint8_t*>(px);
      return nullptr;
    }
  } __except (EXCEPTION_EXECUTE_HANDLER) {} return nullptr;
}
// Somebody whose picture exists wears something else now?
void photoCheck(uint64_t g, uintptr_t u, uint64_t me) {
  auto p = g_photos.find(g); if (p == g_photos.end()) return;
  std::string now = photoKey(u, photoLook(g, u, me), pPlayerName(u, 0)); if (now != p->second) p->second = now, pPortraitOld(&g);
}
void photoChecks(uint64_t me) {
  std::vector<uint64_t> who; for (auto& p : g_photos) who.push_back(p.first);
  for (uint64_t g : who) if (uintptr_t u = pObjectPtr(kPlayer, nullptr, g, 0); valid(u)) photoCheck(g, u, me);
}
// Takes everything of ours off the body in a frame.
void strip(uintptr_t b) {
  if (valid(b) && rd<uint32_t>(b + MLoaded)) setTail(b, nullptr, 0), setEars(b, nullptr, nullptr), setCollar(b, nullptr, nullptr, 0), setGlow(b, nullptr), isPlayerBody(b) ? hideOwnTail(b, false, true) : void();
}
// The client's one way to put a unit's body into a frame (SetUnit, RefreshUnit, Dress, and when a frame is shown again). The frame keeps the unit's guid at +0x3E0.
constexpr uintptr_t kPreviewBuild = 0x5059A0, FrameGuid = 0x3E0;
typedef void(__fastcall* PreviewFn)(uintptr_t frame, void*, uintptr_t unit); PreviewFn oPreview = nullptr;
void __fastcall hkPreview(uintptr_t frame, void*, uintptr_t unit) {
  oPreview(frame, nullptr, unit);
  uint64_t g = rd<uint64_t>(frame + FrameGuid); uintptr_t body = rd<uintptr_t>(frame + FrameModel);
  if (!valid(body) || !g || !valid(pObjectPtr(kPlayer, nullptr, g, 0))) { g_previews.erase(frame); return; }
  Preview& p = g_previews[frame]; if (p.guid != g) p = Preview(); p.guid = g; p.body = body; p.drawn = 0; g_fits.erase(body);
}
// Its size on the screen, 0 while it is hidden. The client's GetRight reads the same rectangle: bottom, left, top, right at +0x64, known if +0x60 has bit 0.
double frameArea(uintptr_t f) {
  if (!rd<uint32_t>(f + 0xD4) || !(rd<uint8_t>(f + 0x60) & 1)) return 0;
  return ((double)rd<float>(f + 0x6C) - rd<float>(f + 0x64)) * ((double)rd<float>(f + 0x70) - rd<float>(f + 0x68));
}
void updatePreviews(bool units) {
  const uint64_t me = pActivePlayer();
  if (units) {
    std::vector<std::pair<double, Preview*>> size; for (auto& [f, p] : g_previews) if (p.tail = false; p.on && p.look.when != 2 && !g_frames.count(f)) size.push_back({-frameArea(f), &p});      // only who has a tail takes a place
    std::stable_sort(size.begin(), size.end(), [](auto& a, auto& b) { return a.first < b.first; });
    for (size_t i = 0; i < size.size() && i < kPreviewTails; ++i) size[i].second->tail = true;
    g_fits.clear();
  }
  for (auto i = g_previews.begin(); i != g_previews.end();) {
    const uintptr_t f = i->first, body = rd<uintptr_t>(f + FrameModel); Preview& p = i->second;
    if (g_frames.count(f) || !me) { ++i; continue; }                                     // a look of its own: our menu
    if (body != p.body || rd<uint64_t>(f + FrameGuid) != p.guid) { i = g_previews.erase(i); continue; }      // hidden, emptied, or it shows something else now
    ++i; if (!rd<uint32_t>(body + MLoaded)) continue;
    if (units) if (uintptr_t u = pObjectPtr(kPlayer, nullptr, p.guid, 0); valid(u)) {        // somebody who left keeps what they wore
      const Look* l = g_view.show && (p.guid == me || g_view.others) && (g_previewsOn || g_windows.count(f)) ? lookOf(p.guid, u, me) : nullptr;
      if (g_view.show && l && worgen::isRow(rd<uintptr_t>(u + worgen::UnitRow))) l = worgen::dress(p.guid, u, l);
      if (l) { p.look = *l; const char* n = pPlayerName(u, 0); p.name = n ? n : ""; } else if (p.on) strip(body);
      p.on = l != nullptr; setWornEars(body, g_view.show && (p.guid == me || g_view.others) ? worgen::earsOf(u) : nullptr); dressHead(body, u, true, g_view.show && (p.guid == me || g_view.others) && (g_previewsOn || g_windows.count(f)));
    }
    if (!p.on) continue;
    const Acting* a = actingOf(p.guid); setTail(body, p.tail ? &p.look : nullptr, 0, false, true, false, a, seatShown(body)); setEars(body, &p.look, a); setCollar(body, &p.look, p.name.c_str(), 0);
    if (Fit fit; units && g_rounds.count(f) && ++p.drawn > 2 && portraitFit(body, fit)) g_fits[body] = fit;      // ClassicAPI aims its camera once, when the body has loaded
  }
}
void updateFrames() {
  for (auto& f : g_frames) {
    uintptr_t body = rd<uintptr_t>(f.first + FrameModel);
    if (valid(body) && rd<uint32_t>(body + MLoaded)) { setTail(body, &f.second.look, f.second.wind, false, true, false, &f.second.acting, seatShown(body)); setEars(body, &f.second.look, &f.second.acting); setCollar(body, &f.second.look, f.second.name.c_str(), 0); uint64_t g = rd<uint64_t>(f.first + FrameGuid); uintptr_t u = g ? pObjectPtr(kPlayer, nullptr, g, 0) : 0; if (valid(u)) dressHead(body, u, true, !(f.second.look.when == 2 && !f.second.look.collar && !f.second.look.ear && f.second.name.empty())); else setHead(body, 0, nullptr), setFace(body, ""), setGlow(body, nullptr); }
  }
}
int updateSafe(bool units) { __try { if (units) update(); updateFrames();
#ifdef OWO_DEV
  LARGE_INTEGER a, b, hz; QueryPerformanceCounter(&a); updatePreviews(units); QueryPerformanceCounter(&b); QueryPerformanceFrequency(&hz); g_previewMs += ((b.QuadPart - a.QuadPart) * 1000. / hz.QuadPart - g_previewMs) * .02;
#else
  updatePreviews(units);
#endif
  return 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return 1; } }

// ---- the paw cursor over players who have the mod. The client keeps the pixels of its cursors in a table, 32 x 32 each, with one place at the
// end for a picture of somebody's own. The paw goes there, and only ever stands in for the plain pointer (mode 1): attacking, casting and
// looting keep theirs. The client sets its mode again every frame, hence the hook.
constexpr uintptr_t kCursorMode = 0xBE2C2C, kCursorBase = 0xBE2C4C, kCursorName = 0xBE2C70, kCursorOwn = 0xC0BD80, kMouseover = 0xB4E2C8;
const auto pPaintCursor = reinterpret_cast<void(__cdecl*)()>(0x523790); void(__fastcall* oCursorMode)(uint32_t) = nullptr;
struct { int icon = 0; uint64_t over = 0; uint32_t shown[1024] = {}; } g_paw;
bool pawWanted() { return g_paw.icon && g_paw.over && rd<uint64_t>(kMouseover) == g_paw.over; }
bool pawShown() { return rd<uint32_t>(kCursorMode) == 0x29 && !strncmp(reinterpret_cast<const char*>(kCursorName), "OwOTails\\Paw", 12); }
void showPaw() {
  char* name = reinterpret_cast<char*>(kCursorName); if (pawShown() && name[12] == '0' + g_paw.icon) return;
  memcpy(reinterpret_cast<void*>(kCursorOwn), g_paw.shown, sizeof g_paw.shown); sprintf_s(name, 32, "OwOTails\\Paw%d", g_paw.icon); *reinterpret_cast<uint32_t*>(kCursorMode) = 0x29; pPaintCursor();
}
void __fastcall hkCursorMode(uint32_t mode) { if (mode == 1 && pawWanted()) showPaw(); else oCursorMode(mode); }
void pawTick() { if (!oCursorMode) return; if (pawWanted()) { if (rd<uint32_t>(kCursorMode) == 1 || pawShown()) showPaw(); } else if (pawShown()) oCursorMode(rd<uint32_t>(kCursorBase)); }

// The menu: Lua embedded as resources, run once per Lua state, when the game world is up.
void runUi() {
  g_uiRun = true;
  HMODULE self = nullptr;
  GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(&runUi), &self);
  for (const char* name : {"PRESETS_LUA", "MENU_LUA", "LOOKS_LUA", "COLORS_LUA", "OPTIONS_LUA", "SYNC_LUA", "NEWS_LUA", "PORTRAITS_LUA", "TESTER_LUA"})
    if (HRSRC res = FindResourceA(self, name, MAKEINTRESOURCEA(10))) {
      std::string code(static_cast<const char*>(LockResource(LoadResource(self, res))), SizeofResource(self, res));
      logf("%s: %u bytes, %s", name, (unsigned)code.size(), pExecute(code.c_str(), name) ? "run" : "FAILED");
    }
}

// CCamera::OnFrame: once per frame on the main thread, before the world is animated.
typedef uint32_t(__fastcall* OnFrameFn)(uint32_t, uint32_t);
OnFrameFn oOnFrame = nullptr;
KeepHook g_keepAnimate;
void keepHooks() { if (g_keepAnimate.check(reinterpret_cast<void**>(&oAnimate))) logf("animation hook put back"); }
uint32_t __fastcall hkOnFrame(uint32_t unused, uint32_t cam) {
  keepHooks();
  uint32_t r = oOnFrame(unused, cam);
  static DWORD last = 0; DWORD now = GetTickCount();
  bool units = now - last >= 50; if (units) last = now;
  if (!g_uiRun && pActivePlayer()) runUi();
  playCues(); pawTick();
  if (updateSafe(units)) { unlockAfterFault(); if (g_faults++ < 10) logf("fault in update"); }
  return r;
}

// ------------------------------------------------------------------------------------------------- Lua
std::string str(void* L, int i) { return pIsString(L, i) ? pToString(L, i) : ""; }
uintptr_t frameArg(void* L) {   // the C++ frame behind a Lua frame
  if (pType(L, 1) != 5) return 0;
  pRawGetI(L, 1, 0); uintptr_t f = pToUserdata(L, -1); pSetTop(L, -2);
  return valid(f) ? f : 0;
}
// OwOTail(unit | "all", code | 1 | 0 | "default"): 1 is a snow leopard's, 0 none whatever the default, "default" unset
int __fastcall luaTail(void* L) {
  std::string u = str(L, 1), c = str(L, 2); Look l; bool on = c != "0";
  if (c == "default") { g_show.erase(pGuidFromName(u.c_str())); return 0; }
  if (u.empty() || (on && !c.empty() && c != "1" && !look::parse(c.c_str(), l))) return 0;
  if (u == "all") { g_all = on; g_allLook = l; pPushNumber(L, 1); return 1; }
  uint64_t g = pGuidFromName(u.c_str());
  if (!g) return 0;
  g_show[g] = {on, l};
  pPushNumber(L, 1); return 1;
}
// OwOTailAuto(unit [, code]): the code of the tail that suits this player's race, hair and skin; with a code, that tail in
// their colours. Nil if the race shown is unknown.
int __fastcall luaAuto(void* L) {
  Look l; std::string c = str(L, 2); bool keep = !c.empty();
  if ((keep && !look::parse(c.c_str(), l)) || !autoLook(pGuidFromName(str(L, 1).c_str()), l, keep)) { pPushNil(L); return 1; }
  pPushString(L, look::encode(l).c_str()); return 1;
}
// OwOTailDefault(name, code | "none" | "auto" | "0" [, 1: without the words on the collar]): what this player told us. auto: the automatic tail whatever their guild; 0 forgets it, which leaves that to the guild
int __fastcall luaDefault(void* L) {
  Look l; std::string who = str(L, 1), c = str(L, 2); bool code = look::parse(c.c_str(), l); if (!code && c != "0" && c != "none" && c != "auto") return 0;
  g_defaults.erase(who); g_none.erase(who); g_autos.erase(who); if (pIsNumber(L, 3) && pToNumber(L, 3)) l.words.clear();
  if (code) g_defaults[who] = l; else if (c == "none") g_none.insert(who); else if (c == "auto") g_autos.insert(who);
  return 0;
}
// OwOTailPack(code): the same look in as few characters as possible, for a message; OwOTailUnpack(those): the code. Nil if it isn't one.
int __fastcall luaPack(void* L) { Look l; if (look::parse(str(L, 1).c_str(), l)) pPushString(L, pack::pack(l).c_str()); else pPushNil(L); return 1; }
int __fastcall luaUnpack(void* L) { Look l; if (pack::unpack(str(L, 1), l)) pPushString(L, look::encode(l).c_str()); else pPushNil(L); return 1; }
// OwOTailNear(): the names of the players in view, without your own, with commas between
int __fastcall luaNear(void* L) {
  std::vector<uint64_t> guids; std::string s; pEnumVisible(&collect, &guids); const uint64_t me = pActivePlayer();
  for (uint64_t g : guids) if (g != me) { uintptr_t u = pObjectPtr(kPlayer, nullptr, g, 0); const char* n = valid(u) ? pPlayerName(u, 0) : nullptr; if (n && *n) s += (s.empty() ? "" : ",") + std::string(n); }
  pPushString(L, s.c_str()); return 1;
}
// OwOTailIgnore("Name,Name"): the whole ignore list; empty for nobody
int __fastcall luaIgnore(void* L) {
  std::string s = str(L, 1); EnterCriticalSection(&g_cs); g_ignored.clear(); for (size_t i = 0; i < s.size();) { size_t j = std::min(s.find(',', i), s.size()); if (j > i) g_ignored.insert(s.substr(i, j - i)); i = j + 1; } LeaveCriticalSection(&g_cs); return 0;
}
int __fastcall luaGuild(void* L) { if (pIsString(L, 1)) g_guild = pToString(L, 1), g_guilds.clear(); pPushString(L, g_guild.c_str()); return 1; }   // OwOTailGuild([name]): "*" is everybody
// OwOTailFrame(modelFrame, "round"): a round portrait, see g_rounds. OwOTailFrame(modelFrame, "auto"): one of the game's own windows, see g_windows. OwOTailFrame(modelFrame, code | 1 | 0 [, headwind [, name on the plate]]): the frame must be a Model (PlayerModel, DressUpModel...)
int __fastcall luaFrame(void* L) {
  uintptr_t f = frameArg(L); std::string c = str(L, 2); Look l;
  if (f && (c == "auto" || c == "round")) { g_windows.insert(f); if (c == "round") g_rounds.insert(f); g_frames.erase(f); pPushNumber(L, 1); return 1; }
  if (!f || (c != "0" && c != "1" && !look::parse(c.c_str(), l))) return 0;
  if (c == "0") g_frames[f].look.when = 2, g_frames[f].look.ear = g_frames[f].look.collar = 0, strip(rd<uintptr_t>(f + FrameModel));      // bare, whoever it shows
  else { FrameTail& t = g_frames[f]; t.look = l; t.wind = pIsNumber(L, 3) ? pToNumber(L, 3) : 0; t.name = str(L, 4); if (t.name.empty()) if (uintptr_t u = pObjectPtr(kPlayer, nullptr, pActivePlayer(), 0); valid(u)) if (const char* n = pPlayerName(u, 0)) t.name = n; }
  pPushNumber(L, 1); return 1;
}
#ifdef OWO_DEV
// OwOTailWears(modelFrame): for tests: tail, ears, collar on the character in it (1 or 0), how many previews there are, and the milliseconds per frame they take
int __fastcall luaWears(void* L) {
  uintptr_t f = frameArg(L), b = f ? rd<uintptr_t>(f + FrameModel) : 0; const bool up = valid(b) && rd<uint32_t>(b + MLoaded);
  for (const char* k : {"Tail_", "Ears_", "Neck_"}) pPushNumber(L, up && findOurs(b, k) ? 1 : 0); pPushNumber(L, (double)g_previews.size()); pPushNumber(L, g_previewMs); pPushNumber(L, g_photoCount); pPushNumber(L, up && findOurs(b, "Eyes_") ? 1 : 0); return 7;
}
#endif
// OwOTailFeet(modelFrame [, "neck" or "head"]): where the character's feet are as its camera sees them: to the right, up, and how far away. For standing it on a backdrop.
// With "neck" or "head": the middle of that, and half its width, to look at it closely.
int __fastcall luaFeet(void* L) {
  uintptr_t f = frameArg(L), b = f ? rd<uintptr_t>(f + FrameModel) : 0; if (!valid(b) || !rd<uint32_t>(b + MLoaded)) return 0;
  if (pIsString(L, 2)) {
    using namespace tail; const float* mats = rd<const float*>(b + MBones); if (!valid(reinterpret_cast<uintptr_t>(mats))) return 0; V3 at; double r = 0;
    if (*pToString(L, 2) == 'n') { const neck::Ring* n = neckOf(b, 128); if (!n) return 0; float m[16]; neckMatrix(*n, 0, mats, m); at = apply(n->mid, m); r = len(turn(n->up * n->r, m)); }
    else { static EarSet e; placeEars(e, b); if (e.head.bone < 0) return 0; const float* m = mats + e.head.bone * 16; at = apply({e.head.middle.x, e.head.middle.y, e.head.middle.z}, m); r = len(turn({0, 0, e.head.r}, m)); }
    if (!(r > 0)) return 0;
    for (double x : {at.x, at.y, at.z, r}) pPushNumber(L, x); return 4;
  }
  const float* v = reinterpret_cast<const float*>(b + MView); for (int i = 12; i < 15; ++i) pPushNumber(L, v[i]);
  return 3;
}
// OwOTailHeard(): the sound with a place that played last, how many play now, and how loud the newest is left and right
// OwOTailSounds("on", 1 | 0): remember what is played. OwOTailSounds(): the next one, as id, name, who, yards, volume from 0 to 1, in the menu, type.
// OwOTailSounds(id): x, y, z and yards of one that still plays, and 1.
int __fastcall luaSounds(void* L) {
  if (pIsNumber(L, 1)) {
    const int id = (int)pToNumber(L, 1); for (Playing& p : g_playing) if (p.id == id) { tail::V3 me = p.cue.at; whereIs(pActivePlayer(), me); for (double v : {p.cue.at.x, p.cue.at.y, p.cue.at.z, tail::len(p.cue.at - me), 1.}) pPushNumber(L, v); return 5; }
    return 0;
  }
  if (!str(L, 1).empty()) { g_showSounds = pToNumber(L, 2) != 0; g_soundLog.clear(); return 0; }
  if (g_soundLog.empty()) return 0;
  const Shown s = g_soundLog.front(); g_soundLog.erase(g_soundLog.begin()); uintptr_t u = s.guid ? pObjectPtr(kPlayer, nullptr, s.guid, 0) : 0; const char* who = valid(u) ? pPlayerName(u, 0) : nullptr;
  pPushNumber(L, s.id); pPushString(L, s.name.c_str()); pPushString(L, who ? who : ""); pPushNumber(L, s.yards); pPushNumber(L, s.volume); pPushNumber(L, s.flat); pPushString(L, s.type); return 7;
}
int __fastcall luaHeard(void* L) {
  float l = 0, r = 0; if (!g_playing.empty()) g_fmod.levels(g_playing.back().channel, &l, &r);
  pPushString(L, g_heard.c_str()); pPushNumber(L, (double)g_playing.size()); pPushNumber(L, l); pPushNumber(L, r); return 4;
}
// OwOTailSound(kind [, pick [, 0: a bell as loud as your own, 1: as other players']]): the names to choose from for "purr", "meow", "bark", "pant" or "howl", with | between; or plays one, for you only.
int __fastcall luaSound(void* L) {
  std::string k = str(L, 1); int i = 0; while (i < look::kKinds && k != look::kKindNames[i]) ++i; if (i == look::kKinds) return 0;
  if (!pIsNumber(L, 2)) { std::string all; for (int n = 0; n < look::kVoiceCount; ++n) if (const look::Voice& v = look::kVoices[i][n]; v.name) all += std::string(all.empty() ? "" : "|") + (look::kStandard[i] >> n & 1 ? "+" : "-") + v.name + "^" + v.by; pPushString(L, all.c_str()); return 1; }
  int n = (int)pToNumber(L, 2); if (n < 0 || n >= look::kVoiceCount || !look::kVoices[i][n].name) return 0;
  std::string f = look::kVoices[i][n].file; if (g_fmod.ok && !sample(f)) return 0;
  EnterCriticalSection(&g_cs); g_cues.push_back({f, {}, 0, 100, 200, true, i > 4 && pIsNumber(L, 3) ? .5 : 1., 0, 0, i < 5 ? kVoice : pIsNumber(L, 3) && pToNumber(L, 3) ? kOtherBell : kMyBell}); LeaveCriticalSection(&g_cs); pPushNumber(L, 1); return 1;
}
// OwOTailLook(unit): the code of what a player in sight wears, "0" for nothing
int __fastcall luaLook(void* L) {
  std::string who = str(L, 1); uint64_t me = pActivePlayer(), g = who == "player" ? me : pGuidFromName(who.c_str());
  uintptr_t u = g ? pObjectPtr(kPlayer, nullptr, g, 0) : 0; const Look* l = valid(u) && g_view.show && (g == me || g_view.others) ? lookOf(g, u, me) : nullptr;
  if (valid(u) && worgen::isRow(rd<uintptr_t>(u + worgen::UnitRow))) l = worgen::dress(g, u, l);
  pPushString(L, l ? look::encode(*l).c_str() : "0"); return 1;
}
// OwOTailForm(name [, fur, tail, 1: always a worgen, 1: in combat [, 1: without the cloud [, "fur.face.mane.ears.beard" of the newer body, each 0 (automatic) or from 1]]]): how this player looks as a worgen, and when; returns fur, tail, whether they are shown as one, and how many clouds there were
int __fastcall luaForm(void* L) {
  std::string who = str(L, 1); if (who.empty()) return 0;
  if (pIsNumber(L, 2)) {
    int fur = (int)pToNumber(L, 2), tail = pIsNumber(L, 3) ? (int)pToNumber(L, 3) : 0;
    bool on = pIsNumber(L, 4) && pToNumber(L, 4) != 0, fight = pIsNumber(L, 5) && pToNumber(L, 5) != 0;
    if (fur > 0 && fur < worgen::kCount && tail >= 0 && tail < 3 && (on || fight)) {
      cata::Pick p; if (pIsString(L, 7)) sscanf_s(pToString(L, 7), "%d.%d.%d.%d.%d", &p.fur, &p.face, &p.mane, &p.ears, &p.beard); for (int* v : {&p.fur, &p.face, &p.mane, &p.ears, &p.beard}) *v = std::clamp(*v, 0, 99);
      worgen::forms[who] = {fur, tail, on, fight, p};
    } else worgen::forms.erase(who);
  }
  uint64_t g = playerNamed(who.c_str()); uintptr_t u = g ? pObjectPtr(kPlayer, nullptr, g, 0) : 0; worgen::quiet = pIsNumber(L, 6) && pToNumber(L, 6) != 0; if (valid(u)) worgen::shift(u); worgen::quiet = false; auto it = worgen::forms.find(who);
  pPushNumber(L, it == worgen::forms.end() ? 0 : it->second.fur); pPushNumber(L, it == worgen::forms.end() ? 0 : it->second.tail);
  pPushNumber(L, valid(u) && worgen::isRow(rd<uintptr_t>(u + worgen::UnitRow))); pPushNumber(L, worgen::puffs); return 4;
}
// OwOTailWorgenEars(name [, "twelve hex digits" | ""]): how this player wears the newer worgen's own ears: size, height, position, spread, turn, tilt; returns it, or nil
int __fastcall luaWorgenEars(void* L) {
  std::string who = str(L, 1); if (who.empty()) return 0;
  if (pIsString(L, 2)) { wearears::Set s; if (wearears::parse(pToString(L, 2), s) && s != wearears::kUsual) { if (worgen::ears.size() > 5000) worgen::ears.clear(); worgen::ears[who] = s; } else worgen::ears.erase(who); }
  auto it = worgen::ears.find(who); if (it == worgen::ears.end()) return 0; pPushString(L, wearears::name(it->second).c_str()); return 1;
}
// OwOTailHead(name [, 0 | which]): the head this player's Chimera wears; returns it, how many there are, and whether this client has the files for it
int __fastcall luaHead(void* L) {
  std::string who = str(L, 1); if (who.empty()) return 0;
  if (pIsNumber(L, 2)) { const int w = (int)pToNumber(L, 2); if (w > 0 && w <= (int)g_headDefs.size()) { if (worgen::heads.size() > 5000) worgen::heads.clear(); worgen::heads[who] = w; } else worgen::heads.erase(who); }
  auto it = worgen::heads.find(who); const int w = it == worgen::heads.end() ? 0 : it->second; pPushNumber(L, w); pPushNumber(L, (double)g_headDefs.size()); if (w && headReady(w)) pPushNumber(L, 1); else pPushNil(L); return 3;
}
// OwOTailShot("new"): the client takes your portrait anew. (name): writes it to looks\\<name>.blp once it is there, then 1. (name, 1): is there such a file? (name, 0): away with it. For looks.lua
int __fastcall luaShot(void* L) {
  const std::string name = str(L, 1); const uint64_t me = pActivePlayer(); if (name.empty() || name.size() > 40 || name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") != std::string::npos) return 0;
  if (name == "new") { if (me) pPortraitOld(&me); return 0; }
  const std::string dir = gamePath(std::string(kDir) + "looks"), file = dir + "\\" + name + ".blp"; bool ok = false;
  if (pIsNumber(L, 2)) { if (pToNumber(L, 2) != 0) ok = GetFileAttributesA(file.c_str()) != INVALID_FILE_ATTRIBUTES; else ok = DeleteFileA(file.c_str()) != 0; }
  else if (int n = 0; const uint8_t* p = me ? photoOf(me, n) : nullptr) {
    std::vector<uint8_t> rgb(n * n * 3), a(n * n); for (int i = 0; i < n * n; ++i) { for (int k = 0; k < 3; ++k) rgb[i * 3 + k] = p[i * 4 + 2 - k]; a[i] = p[i * 4 + 3]; }
    CreateDirectoryA(dir.c_str(), nullptr); ok = skins::write(file, skins::packPalette(rgb, n, n, a));
  }
  if (!ok) return 0; pPushNumber(L, 1); return 1;
}
// OwOTailOver(name [, 1 | 0]): does this player stay a worgen in the forms of druids and shamans; and are they in one now
int __fastcall luaOver(void* L) {
  std::string who = str(L, 1); if (who.empty()) return 0;
  if (pIsNumber(L, 2)) { if (pToNumber(L, 2)) worgen::over.insert(who); else worgen::over.erase(who); }
  uint64_t g = playerNamed(who.c_str()); uintptr_t u = g ? pObjectPtr(kPlayer, nullptr, g, 0) : 0, f = valid(u) ? rd<uintptr_t>(u + UnitFields) : 0;
  pPushNumber(L, worgen::over.count(who)); pPushNumber(L, valid(f) && worgen::inForm(f)); return 2;
}
#ifdef OWO_DEV
// OwOTailPretend(form, display, scale): puts your own character in a form, for this client only; without arguments back to the way it was
int __fastcall luaPretend(void* L) {
  static uint32_t was[3] = {}; uintptr_t u = pObjectPtr(kPlayer, nullptr, pActivePlayer(), 0), f = valid(u) ? rd<uintptr_t>(u + UnitFields) : 0; if (!valid(f)) return 0;
  auto at = [&](int o) -> uint32_t& { return *reinterpret_cast<uint32_t*>(f + o); };
  if (!was[1]) was[0] = at(0x228), was[1] = at(0x20C), was[2] = at(0x10);
  if (pIsNumber(L, 1)) { float s = pIsNumber(L, 3) ? (float)pToNumber(L, 3) : 1; at(0x228) = (at(0x228) & 0xFF00FFFF) | (uint32_t)pToNumber(L, 1) << 16; at(0x20C) = (uint32_t)pToNumber(L, 2); memcpy(&at(0x10), &s, 4); }
  else { at(0x228) = was[0]; at(0x20C) = was[1]; at(0x10) = was[2]; was[1] = 0; }
  reinterpret_cast<void(__fastcall*)(uintptr_t, void*)>(worgen::kUpdate)(u, nullptr); return 0;
}
#endif
// OwOTailWild(name [, 0 | 1 | 2 | 3]): does this player run on all fours instead of mounting (1), always (2), or also when faster than 110% (3); is there a worgen for them who can (0: their files are too old); do they now
int __fastcall luaWild(void* L) {
  std::string name = str(L, 1); if (name.empty()) return 0;
  if (pIsNumber(L, 2)) { double v = pToNumber(L, 2); if (v) wild::who.insert(name); else wild::who.erase(name); if (v == 2) wild::always.insert(name); else wild::always.erase(name); if (v == 3) wild::hasty.insert(name); else wild::hasty.erase(name); }
  uint64_t g = playerNamed(name.c_str()); uintptr_t u = g ? pObjectPtr(kPlayer, nullptr, g, 0) : 0, f = valid(u) ? rd<uintptr_t>(u + UnitFields) : 0;
  pPushNumber(L, wild::who.count(name) + wild::always.count(name) + 2 * wild::hasty.count(name)); pPushNumber(L, !valid(f) || !cata::have || wild::able[wild::sexOf(f)]); pPushNumber(L, valid(f) && wild::wanted(u) && !rd<uintptr_t>(u + wild::UnitMount)); return 3;
}
// OwOTailWorgen(fur): can the newer worgen body be shown (nil: its files aren't there), how many furs, faces on that fur, faces without glowing eyes among them, manes, ears and beards it has for the player's sex. fur: 0 automatic, or from 1
int __fastcall luaWorgen(void* L) {
  uintptr_t u = pObjectPtr(kPlayer, nullptr, pActivePlayer(), 0), f = valid(u) ? rd<uintptr_t>(u + UnitFields) : 0; if (!cata::have || !valid(f)) return 0;
  int sex = rd<uint32_t>(f + FBytes0) >> 16 & 255 ? 1 : 0; cata::Pick p; p.fur = pIsNumber(L, 1) ? (int)pToNumber(L, 1) : 0; p = cata::resolve(p, sex, rd<uint32_t>(f + FBytes), rd<uint32_t>(f + FBytes + 4));
  int calm = 0; for (int v : cata::faces[sex][p.fur]) calm += v < cata::kCalm[sex] && p.fur < cata::kPlain[sex];
  for (int n : {1, cata::kFurs[sex], (int)cata::faces[sex][p.fur].size(), calm, cata::kManes[sex], cata::kEars, cata::kBeards[sex]}) pPushNumber(L, n); return 7;
}
// OwOTailSkin(name [, code | "" [, 1: being tried in the menu]]): this player's own colours and pattern as the newer worgen (skins.h). Returns 1 if they have some, whether it is seen on them now (nil: it is being made), and whether it counts as lore-friendly
// OwOTailHide(name [, code | ""]): this player's own fur as a tauren (hides.h). Returns 1 if they have one, whether it is seen on them now (nil: it is being made; 0: can't be), and whether it counts as lore-friendly
int __fastcall luaHide(void* L) {
  std::string who = str(L, 1); if (who.empty()) return 0;
  if (pIsString(L, 2)) { skins::Skin s; std::string c = str(L, 2); if (c.size() == 19 && skins::parse(c, s) && s.pattern >= 0 && s.pattern < hides::kPatterns) { if (herd::furs.size() > 5000) herd::furs.clear(); herd::furs[who] = s; } else herd::furs.erase(who); }
  uint64_t g = playerNamed(who.c_str()); uintptr_t u = g ? pObjectPtr(kPlayer, nullptr, g, 0) : 0; const bool done = valid(u) && herd::tick(u);
  auto it = herd::furs.find(who); if (it == herd::furs.end()) return 0;
  pPushNumber(L, 1); if (done) pPushNumber(L, herd::worn.count(g) ? 1 : 0); else pPushNil(L); if (skins::lore(it->second)) pPushNumber(L, 1); else pPushNil(L); return 3;
}
int __fastcall luaSkin(void* L) {
  std::string who = str(L, 1); if (who.empty()) return 0;
  if (pIsString(L, 2)) { skins::Skin s; if (skins::parse(str(L, 2), s)) { if (worgen::furs.size() > 5000) worgen::furs.clear(); worgen::furs[who] = s; } else worgen::furs.erase(who); }
  if (pIsNumber(L, 3)) worgen::trying = pToNumber(L, 3) != 0;
  auto it = worgen::furs.find(who); if (it == worgen::furs.end()) return 0;
  uint64_t g = playerNamed(who.c_str()); uintptr_t u = g ? pObjectPtr(kPlayer, nullptr, g, 0) : 0; const worgen::Form* f = valid(u) ? worgen::formOf(u) : nullptr; int seen = 0;
  if (f && f->fur == worgen::kCata && worgen::furOf(u)) { worgen::shift(u); uintptr_t p = rd<uintptr_t>(u + UnitFields); int sex = rd<uint32_t>(p + FBytes0) >> 16 & 255 ? 1 : 0; cata::Pick k = cata::resolve(f->pick, sex, rd<uint32_t>(p + FBytes), rd<uint32_t>(p + FBytes + 4)); int slot = cata::slotOf(it->second, sex, k); auto is = cata::looks.find(rd<uintptr_t>(u + worgen::UnitRow)); seen = slot > 0 && is != cata::looks.end() && is->second.slot == slot ? 1 : slot < 0 ? -1 : 0; }
  pPushNumber(L, 1); if (seen > 0) pPushNumber(L, 1); else if (seen) pPushNumber(L, 0); else pPushNil(L); if (skins::lore(it->second)) pPushNumber(L, 1); else pPushNil(L); return 3;
}
// OwOTailWag(modelFrame | unit | name, "wag" | "flick" | "puff" | "droop" | "none", seconds, strength 0-1), or (unit | name, "purr" | "meow" | "bark" | "pant" | "howl" [, "say" | "yell"])
int __fastcall luaWag(void* L) {
  std::string k = str(L, 2); Act a = k == "wag" ? kWagging : k == "flick" ? kFlick : k == "puff" ? kPuffed : k == "droop" ? kDrooping : kNothing;
  double s = pIsNumber(L, 3) ? std::clamp(pToNumber(L, 3), 0., 60.) : 4, z = pIsNumber(L, 4) ? std::clamp(pToNumber(L, 4), 0., 1.) : .85;
  if (uintptr_t f = frameArg(L)) { auto t = g_frames.find(f); if (t != g_frames.end()) t->second.acting = {a, GetTickCount(), (DWORD)(s * 1000), z}; return 0; }
  std::string who = str(L, 1); uint64_t g = who == "player" ? pActivePlayer() : playerNamed(who.c_str()); if (!g) g = pGuidFromName(who.c_str());
  if (!g) return 0;
  for (int i = 1; i < 6; ++i) if (static const char* names[] = {"", "purr", "meow", "bark", "pant", "howl"}; k == names[i]) { std::string h = str(L, 3); say(g, i, h == "say" ? 1 : h == "yell" ? 2 : 0); pPushNumber(L, 1); return 1; }
  if (a) act(g, a, s, z); else g_acting.erase(g);
  pPushNumber(L, 1); return 1;
}
#ifdef OWO_DEV
int __fastcall luaRecord(void* L) {     // OwOTailRecord(1 | 0): to OwOTails.rec in the game folder
  EnterCriticalSection(&g_cs); if (g_rec) fclose(g_rec), g_rec = nullptr; if (pIsNumber(L, 1) && pToNumber(L, 1)) fopen_s(&g_rec, gamePath("OwOTails.rec").c_str(), "wb"); LeaveCriticalSection(&g_cs); return 0;
}
#endif
#ifdef OWO_DEV
int __fastcall luaPreview(void* L) { worgen::preview = pIsString(L, 1) ? pToString(L, 1) : ""; return 0; }      // OwOTailPreview(model path | nil): while in your own shape
#endif
#ifdef OWO_DEV
int __fastcall luaVoice(void* L) {      // OwOTailVoice("emote" | "error", number [, take]): what the client does when such a message comes, without sending one
  uintptr_t me = pObjectPtr(kPlayer, nullptr, pActivePlayer(), 0); int id = (int)pToNumber(L, 2), take = pIsNumber(L, 3) ? (int)pToNumber(L, 3) : 0; if (!valid(me)) return 0;
  if (str(L, 1) == "emote") reinterpret_cast<worgen::EmoteSoundFn>(0x623C80)(me, nullptr, id, take); else reinterpret_cast<worgen::ErrorSoundFn>(0x458250)(rd<uint32_t>(rd<uintptr_t>(me + UnitFields) + 0x90) >> 16 & 255, id);
  return 0;
}
#endif
// OwOTailStat(frame | unit | nil, reset): what the tail did since the last reset. nil, 1|0 switches measuring.
int __fastcall luaStat(void* L) {
  uintptr_t body = 0;
  if (uintptr_t f = frameArg(L)) body = rd<uintptr_t>(f + FrameModel);
  else if (pIsString(L, 1)) { uintptr_t u = pObjectPtr(kPlayer, nullptr, pGuidFromName(pToString(L, 1)), 0); if (valid(u)) body = rd<uintptr_t>(u + UnitModel); }
  else { g_measure = pIsNumber(L, 2) && pToNumber(L, 2) != 0; return 0; }
  uintptr_t t = valid(body) && rd<uint32_t>(body + MLoaded) ? findTail(body) : 0;
  if (!t) { pPushString(L, "no tail"); return 1; }
  EnterCriticalSection(&g_cs);
  Stat s = g_live[t].stat; if (pIsNumber(L, 2)) g_live[t].stat = Stat();
  LeaveCriticalSection(&g_cs);
  char b[400]; snprintf(b, sizeof b, "%s frames=%d checks=%d clipped=%d clip=%.3f lean=%.3f jerk=%.3f gap=%.3f ground=%.3f left=%.3f right=%.3f low=%.3f high=%.3f", pathOf(body), s.frames, s.meshChecks, s.clipped, s.clip, s.lean, s.jerk, s.gap, s.ground, s.side[1], s.side[0], s.rise[0], s.rise[1]);
  pPushString(L, b); return 1;
}
// OwOTailPlay(modelFrame, animation id, ms [, 1 = play once and hold the end]): shows an animation at a moment; call it
// from OnUpdateModel. Returns its length in ms, or nil if the model doesn't have it. SetSequenceTime can't do this: it
// picks a random variation on every call, and past the end the client moves on to another animation.
int __fastcall luaPlay(void* L) {
  uintptr_t f = frameArg(L), m = f ? rd<uintptr_t>(f + FrameModel) : 0;
  if (valid(m) && rd<uint32_t>(m + MLoaded) && pIsNumber(L, 2) && pIsNumber(L, 3)) {
    uintptr_t h = rd<uintptr_t>(rd<uintptr_t>(m + MShared) + SHeader), s = rd<uintptr_t>(h + 0x20); int id = (int)pToNumber(L, 2);
    for (uint32_t i = 0; i < rd<uint32_t>(h + 0x1C); ++i) {
      if (rd<uint16_t>(s + i * 0x44) != id) continue;
      int n = std::max(1, (int)(rd<uint32_t>(s + i * 0x44 + 8) - rd<uint32_t>(s + i * 0x44 + 4))), t = std::max(0, (int)pToNumber(L, 3));
      t = pIsNumber(L, 4) && pToNumber(L, 4) != 0 ? std::min(t, n - 1) : t % n;
      pPlay(m, -1, id, 0, t, 1.f, 0, 1);   // variation 0
      g_played = {m, id, GetTickCount()};
      pPushNumber(L, n); return 1;
    }
  }
  pPushNil(L); return 1;
}
// OwOTailView(show, others, most, range, move, hd, wag, autos, my bell, other bells, voices, worgen, previews of other addons, ears on flat portraits, furs of their own 0 none | 1 lore-friendly | 2 all): viewing limits, and the smooth models instead of the low-poly ones; range is from you, move (physics) from the camera
int __fastcall luaView(void* L) {
  for (int i = 1; i <= 5; ++i) if (!pIsNumber(L, i)) return 0;
  g_view = {pToNumber(L, 1) != 0, pToNumber(L, 2) != 0, (int)pToNumber(L, 3), pToNumber(L, 4), pToNumber(L, 5), pIsNumber(L, 6) && pToNumber(L, 6) != 0, !pIsNumber(L, 7) || pToNumber(L, 7) != 0, !pIsNumber(L, 8) || pToNumber(L, 8) != 0};
  g_rings = {!pIsNumber(L, 9) || pToNumber(L, 9) != 0, pIsNumber(L, 10) && pToNumber(L, 10) != 0, !pIsNumber(L, 11) || pToNumber(L, 11) != 0};
  worgen::shown = !pIsNumber(L, 12) || pToNumber(L, 12) != 0; g_previewsOn = !pIsNumber(L, 13) || pToNumber(L, 13) != 0; g_portraits = !pIsNumber(L, 14) || pToNumber(L, 14) != 0; worgen::furMode = pIsNumber(L, 15) ? std::clamp((int)pToNumber(L, 15), 0, 2) : 2; cata::g_sharp = pIsNumber(L, 16) && pToNumber(L, 16) != 0; g_coneOn = !pIsNumber(L, 17) || pToNumber(L, 17) != 0;
  return 0;
}
// OwOTailLoudness(my bell, other bells, voices, bell distance, voice distance, falloff [, 0 voice | 1 my bell | 2 other bell, yards]): volumes and the voices' distance in percent, the bells' in yards,
// falloff 0 none to 3 steep. With the last two: how loud (0 to 1) a meow or a bell is from there
int __fastcall luaLoudness(void* L) {
  for (int i = 1; i <= 6; ++i) if (!pIsNumber(L, i)) return 0;
  static const double steep[] = {0, .5, 1, 2}; auto percent = [&](int i, double least) { return std::clamp(pToNumber(L, i), least, 300.) / 100; };
  g_loud = {percent(1, 0), percent(2, 0), percent(3, 0), std::clamp(pToNumber(L, 4), 5., 100.), percent(5, 10), steep[std::clamp((int)pToNumber(L, 6), 0, 3)]};
  if (!pIsNumber(L, 7) || !pIsNumber(L, 8)) return 0;
  int kind = (int)pToNumber(L, 7); pPushNumber(L, loudness(kind ? Cue{"", {}, 0, 4, 20, false, .5, 0, 0, kind} : Cue{"", {}, 0, 8, 45, false}, pToNumber(L, 8))); return 1;
}
// OwOTailLarge([1 | 2 | 4]): how large furs of a worgen's own are drawn, in times 256. Returns the largest there can be: 1 none, 2 without the higher limit of VanillaHelpers, 4 with it
int __fastcall luaLarge(void* L) { if (pIsNumber(L, 1)) { const int v = (int)pToNumber(L, 1); cata::g_size = std::min(v >= 4 ? 4 : v >= 2 ? 2 : 1, sheet::most()); } pPushNumber(L, sheet::most()); return 1; }
// OwOTailPaw(1-3 | 0): that paw as the cursor for as long as the mouse stays over the player it is over now
int __fastcall luaPaw(void* L) {
  int n = pIsNumber(L, 1) ? (int)pToNumber(L, 1) : 0; g_paw.over = n ? rd<uint64_t>(kMouseover) : 0; if (n == g_paw.icon || n < 1 || n > 3) return 0;
  HMODULE self = nullptr; GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(&luaPaw), &self);
  char name[8]; sprintf_s(name, "Paw%d", n); std::string d = resource(self, name, "OWO_ICON"); if (d.size() < 1172 + 2048) return 0;      // a palette, 32 x 32 places in it, and as many bytes of alpha
  const uint8_t* p = reinterpret_cast<const uint8_t*>(d.data()); for (int i = 0; i < 1024; ++i) { const uint8_t* c = p + 148 + p[1172 + i] * 4; g_paw.shown[i] = p[1172 + 1024 + i] > 127 ? 0xFF000000u | c[2] << 16 | c[1] << 8 | c[0] : 0; }
  g_paw.icon = n; return 0;
}
int __fastcall luaCombat(void* L) { g_combat = pIsNumber(L, 1) ? pToNumber(L, 1) != 0 : -1; return 0; }   // OwOTailCombat(1 | 0 | nil), for tests
int __fastcall luaVersion(void* L) { pPushString(L, VERSION); pPushString(L, BETA); return 2; }
int __fastcall luaBuild(void* L) { pPushString(L, BUILD_ID); return 1; }
// OwOTailSave(key, value) and OwOTailLoad(key): OwOTails.ini next to the DLL
int __fastcall luaSave(void* L) { std::string k = str(L, 1), v = str(L, 2); if (!k.empty()) WritePrivateProfileStringA("tails", k.c_str(), v.empty() ? nullptr : v.c_str(), gamePath("OwOTails.ini").c_str()); return 0; }
int __fastcall luaLoad(void* L) {
  char b[2048] = ""; std::string k = str(L, 1); if (!k.empty()) GetPrivateProfileStringA("tails", k.c_str(), "", b, sizeof b, gamePath("OwOTails.ini").c_str());
  if (*b) pPushString(L, b); else pPushNil(L);
  return 1;
}
// OwOTailTune(forward, up, side, pitchDegrees, scale): added to every body's own place
int __fastcall luaTune(void* L) {
  auto n = [L](int i, double d) { return (float)(pIsNumber(L, i) ? pToNumber(L, i) : d); };
  EnterCriticalSection(&g_cs);
  g_tune = {n(1, 0), n(2, 0), n(3, 0), n(4, 0) * 0.0174533f, n(5, 1)};
  LeaveCriticalSection(&g_cs);
  return 0;
}
// OwOTailPhysics(1 | 0, freqRoot, freqTip, damping, drag)
int __fastcall luaPhysics(void* L) {
  auto n = [L](int i, double d) { return pIsNumber(L, i) ? pToNumber(L, i) : d; };
  EnterCriticalSection(&g_cs);
  g_physOn = n(1, 1) != 0;
  g_phys.freqRoot = n(2, g_phys.freqRoot); g_phys.freqTip = n(3, g_phys.freqTip); g_phys.damping = n(4, g_phys.damping); g_phys.drag = n(5, g_phys.drag);
  LeaveCriticalSection(&g_cs);
  return 0;
}
int __fastcall luaInfo(void* L) {
  if (str(L, 1) == "cursor") { char c[64]; snprintf(c, sizeof c, "mode %u, %s, %s", rd<uint32_t>(kCursorMode), pawShown() ? reinterpret_cast<const char*>(kCursorName) + 9 : "no paw", pawShown() && memcmp(reinterpret_cast<void*>(kCursorOwn), g_paw.shown, sizeof g_paw.shown) ? "wrong picture" : "ok"); pPushString(L, c); return 1; }
  char b[512];
  LARGE_INTEGER qf; QueryPerformanceFrequency(&qf);
  uintptr_t u = pObjectPtr(kPlayer, nullptr, pActivePlayer(), 0), body = valid(u) ? rd<uintptr_t>(u + UnitModel) : 0, t = valid(body) ? findTail(body) : 0;
  snprintf(b, sizeof b, "physics %d runs %d avg %.1f us lean %.3f | attached %d detached %d placed %d faults %d body %s tail %d loaded %d index %d | others %d of %d shake %.2f", g_physOn, g_simRuns, g_simRuns ? 1e6 * g_simTicks / qf.QuadPart / g_simRuns : 0., g_lean, g_attached, g_detached, g_placed, g_faults,
           pathOf(body), t != 0, t ? rd<int>(t + MLoaded) : 0, t ? rd<int>(t + MAttachIndex) : -1, g_shown, g_wanted, g_shake); g_shake = 0;
  pPushString(L, b);
  return 1;
}

// The client ends itself with "Invalid function pointer" when Lua calls a function outside WoW.exe. SuperWoW, nampower and others switch
// that off for everybody, but not everybody has them: ours are let through here, the rest goes on to the client or to them.
typedef void(__fastcall* CheckFn)(uintptr_t function);
CheckFn oCheck = nullptr; uintptr_t g_self = 0, g_selfEnd = 0;
void __fastcall hkCheck(uintptr_t function) { if (function < g_self || function >= g_selfEnd) oCheck(function); }

typedef void(__fastcall* LoadScriptsFn)();
LoadScriptsFn oLoadScripts = nullptr;
void __fastcall hkLoadScripts() {
  keepHooks();      // after a logout, before the world is there
  wild::bodies.clear(); wild::without.clear(); wild::dashed.clear(); wild::look();
  worgen::looked = false;
  g_frames.clear(); g_previews.clear(); g_windows.clear(); g_rounds.clear(); g_fits.clear(); g_uiRun = false;   // a new Lua state: the old frames are gone
  oLoadScripts();
  pRegister("OwOTail", reinterpret_cast<uintptr_t>(&luaTail));
  pRegister("OwOTailTune", reinterpret_cast<uintptr_t>(&luaTune));
  pRegister("OwOTailPhysics", reinterpret_cast<uintptr_t>(&luaPhysics));
  pRegister("OwOTailAuto", reinterpret_cast<uintptr_t>(&luaAuto));
  pRegister("OwOTailDefault", reinterpret_cast<uintptr_t>(&luaDefault));
  pRegister("OwOTailFrame", reinterpret_cast<uintptr_t>(&luaFrame));
  pRegister("OwOTailFeet", reinterpret_cast<uintptr_t>(&luaFeet));
#ifdef OWO_DEV
  pRegister("OwOTailWears", reinterpret_cast<uintptr_t>(&luaWears));
#endif
  pRegister("OwOTailSounds", reinterpret_cast<uintptr_t>(&luaSounds)); pRegister("OwOTailHeard", reinterpret_cast<uintptr_t>(&luaHeard));
  pRegister("OwOTailSound", reinterpret_cast<uintptr_t>(&luaSound));
  pRegister("OwOTailLook", reinterpret_cast<uintptr_t>(&luaLook));
  pRegister("OwOTailPlay", reinterpret_cast<uintptr_t>(&luaPlay));
  pRegister("OwOTailView", reinterpret_cast<uintptr_t>(&luaView));
  pRegister("OwOTailLoudness", reinterpret_cast<uintptr_t>(&luaLoudness));
  pRegister("OwOTailLarge", reinterpret_cast<uintptr_t>(&luaLarge));
  pRegister("OwOTailPaw", reinterpret_cast<uintptr_t>(&luaPaw));
  pRegister("OwOTailCombat", reinterpret_cast<uintptr_t>(&luaCombat));
  pRegister("OwOTailBuild", reinterpret_cast<uintptr_t>(&luaBuild)); pRegister("OwOTailShot", reinterpret_cast<uintptr_t>(&luaShot));
  pRegister("OwOTailVersion", reinterpret_cast<uintptr_t>(&luaVersion));
  pRegister("OwOTailGuild", reinterpret_cast<uintptr_t>(&luaGuild)); pRegister("OwOTailPack", reinterpret_cast<uintptr_t>(&luaPack)); pRegister("OwOTailUnpack", reinterpret_cast<uintptr_t>(&luaUnpack));
  pRegister("OwOTailNear", reinterpret_cast<uintptr_t>(&luaNear)); pRegister("OwOTailIgnore", reinterpret_cast<uintptr_t>(&luaIgnore));
  pRegister("OwOTailHide", reinterpret_cast<uintptr_t>(&luaHide)); pRegister("OwOTailForm", reinterpret_cast<uintptr_t>(&luaForm)); pRegister("OwOTailWorgenEars", reinterpret_cast<uintptr_t>(&luaWorgenEars)); pRegister("OwOTailHead", reinterpret_cast<uintptr_t>(&luaHead)); pRegister("OwOTailOver", reinterpret_cast<uintptr_t>(&luaOver)); pRegister("OwOTailWorgen", reinterpret_cast<uintptr_t>(&luaWorgen)); pRegister("OwOTailWild", reinterpret_cast<uintptr_t>(&luaWild)); pRegister("OwOTailSkin", reinterpret_cast<uintptr_t>(&luaSkin));
  pRegister("OwOTailWag", reinterpret_cast<uintptr_t>(&luaWag));
#ifdef OWO_DEV
  pRegister("OwOTailPreview", reinterpret_cast<uintptr_t>(&luaPreview));
  pRegister("OwOTailVoice", reinterpret_cast<uintptr_t>(&luaVoice));
  pRegister("OwOTailRecord", reinterpret_cast<uintptr_t>(&luaRecord)); pRegister("OwOTailPretend", reinterpret_cast<uintptr_t>(&luaPretend));
#endif
  pRegister("OwOTailStat", reinterpret_cast<uintptr_t>(&luaStat));
  pRegister("OwOTailSave", reinterpret_cast<uintptr_t>(&luaSave));
  pRegister("OwOTailLoad", reinterpret_cast<uintptr_t>(&luaLoad));
  pRegister("OwOTailInfo", reinterpret_cast<uintptr_t>(&luaInfo));
}

template <typename T> bool hook(uintptr_t at, T detour, T& original) {
  void* p = reinterpret_cast<void*>(at);
  return MH_CreateHook(p, reinterpret_cast<void*>(detour), reinterpret_cast<void**>(&original)) == MH_OK && MH_EnableHook(p) == MH_OK;
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
  if (reason != DLL_PROCESS_ATTACH) return TRUE;
  DisableThreadLibraryCalls(module);
  if (rd<uint32_t>(0x712F70) != 0x56EC8B55 || rd<uint8_t>(0x712F75) != 0x6A) return TRUE;  // not the 1.12.1 client
  InitializeCriticalSection(&g_cs);
  char p[MAX_PATH]; GetModuleFileNameA(module, p, MAX_PATH);
  if (char* s = strrchr(p, '\\')) strcpy_s(s + 1, MAX_PATH - (s + 1 - p), "OwOTails.log");
#ifndef OWO_DEV   // quiet, unless OwOTails.ini has log=1 under [debug]
  if (GetPrivateProfileIntA("debug", "log", 0, gamePath("OwOTails.ini").c_str()))
#endif
  g_log = _fsopen(p, "w", _SH_DENYNO);
  unpack(module);
  g_self = reinterpret_cast<uintptr_t>(module); g_selfEnd = g_self + rd<uint32_t>(g_self + rd<uint32_t>(g_self + 0x3C) + 0x50);      // SizeOfImage
  const uint8_t animate[] = {0x55, 0x8B, 0xEC, 0x81, 0xEC, 0x9C, 0x01, 0x00, 0x00};
  bool ok = MH_Initialize() == MH_OK && hook(0x42A320, &hkCheck, oCheck) && hook(0x714260, &hkAnimate, oAnimate) && hook(0x511BC0, &hkOnFrame, oOnFrame) && hook(0x490250, &hkLoadScripts, oLoadScripts) &&
            hook(0x647E60, &hkLocate, oLocate);
  if (ok) g_keepAnimate.start(0x714260, animate, sizeof animate);
  if (ok && (rd<uint32_t>(kPreviewBuild) == 0x56EC8B55 || rd<uint8_t>(kPreviewBuild) == 0xE9) && !hook(kPreviewBuild, &hkPreview, oPreview)) logf("no previews");      // E9: another DLL was here first, ours goes in front of it
  auto free = [](uintptr_t at, uint32_t first) { return rd<uint32_t>(at) == first || rd<uint8_t>(at) == 0xE9; };
  if (ok && free(kPortrait, 0x83DC8B53) && free(kStrip, 0x83EC8B55) && !(hook(kStrip, &hkStrip, oStrip) && hook(kPortrait, &hkPortrait, oPortrait))) logf("no ears on portraits");
  findFmod();
  if (ok && rd<uint32_t>(0x71D6C0) == 0x83EC8B55 && !hook(0x71D6C0, &hkSkin, oSkin)) logf("own ears stay");
  if (ok && rd<uint32_t>(0x49DBE0) == 0x83EC8B55 && !hook(0x49DBE0, &hkEmote, oEmote)) logf("no emotes");
  if (ok && rd<uint32_t>(0x523C20) == 0x2C2C0D39 && !hook(0x523C20, &hkCursorMode, oCursorMode)) logf("no paw cursor");
  auto mine = [](uintptr_t at, uint32_t is) { return rd<uint32_t>(at) == is || rd<uint8_t>(at) == 0xE9; };      // or another DLL, like TrueOrb, was here first
  if (!ok || !mine(worgen::kUpdate, 0xF18B5756) || !mine(worgen::kPath, 0x0110818B) || !(hook(worgen::kPath, &worgen::hkPath, worgen::oPath) && hook(worgen::kUpdate, &worgen::hkUpdate, worgen::oUpdate))) logf("no worgen");
  if (ok && !(mine(0x5ED700, 0x83DC8B53) && mine(worgen::kToggles[0], 0x83EC8B55) && mine(worgen::kToggles[1], 0x83EC8B55) && mine(worgen::kToggles[2], 0x83EC8B55) && mine(worgen::kToggles[3], 0x83EC8B55) && hook(0x5ED700, &worgen::hkEquip, worgen::oEquip)
    && hook(worgen::kToggles[0], &worgen::hkToggle<0>, worgen::oToggle[0]) && hook(worgen::kToggles[1], &worgen::hkToggle<1>, worgen::oToggle[1]) && hook(worgen::kToggles[2], &worgen::hkToggle<2>, worgen::oToggle[2]) && hook(worgen::kToggles[3], &worgen::hkToggle<3>, worgen::oToggle[3]))) logf("gear changes in a form show when it ends");
  if (ok && !(worgen::oUpdate && mine(wild::kMount, 0x83EC8B55) && mine(wild::kPlay, 0x83EC8B55) && mine(wild::kMeasure, 0x83EC8B55) && hook(wild::kPlay, &wild::hkPlay, wild::oPlay) && hook(wild::kMeasure, &wild::hkMeasure, wild::oMeasure) && hook(wild::kMount, &wild::hkMount, wild::oMount))) logf("no running wild");
  if (ok && !(mine(0x623C80, 0x83DC8B53) && mine(0x459270, 0x3BEC8B55) && mine(0x458250, 0xF18B5653) && hook(0x459270, &worgen::hkSoundOf, worgen::oSoundOf) && hook(0x623C80, &worgen::hkEmoteSound, worgen::oEmoteSound) && hook(0x458250, &worgen::hkErrorSound, worgen::oErrorSound))) logf("no worgen voices");
  cata::moreRaces = herd::addRace; cata::dressing = herd::dressing; cata::asOurs = herd::data;
  if (!ok || !mine(cata::kTables, 0x83EC8B55) || !mine(cata::kBuild, 0x83DC8B53) || !mine(cata::kInit, 0x53EC8B55) || !mine(cata::kHelmet, 0x81EC8B55) || !(hook(cata::kTables, &cata::hkTables, cata::oTables) && hook(cata::kBuild, &cata::hkBuild, cata::oBuild) && hook(cata::kInit, &cata::hkInit, cata::oInit) && hook(cata::kHelmet, &cata::hkHelmet, cata::oHelmet))) logf("no newer worgen");
  if (!ok || !mine(sheet::kPaste, 0x56EC8B55) || !mine(sheet::kBlit, 0x83EC8B55) || !mine(sheet::kFill, 0x83EC8B55) || !sheet::usable() || !(hook(sheet::kPaste, &sheet::hkPaste, sheet::oPaste) && hook(sheet::kBlit, &sheet::hkBlit, sheet::oBlit) && hook(sheet::kFill, &sheet::hkFill, sheet::oFill))) logf("no larger furs"); else sheet::ready = true;
  srand(GetTickCount());
  logf("OwOTails " VERSION BETA " build " BUILD_ID ": hooks %s", ok ? "ok" : "FAILED");
  return TRUE;
}
