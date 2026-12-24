// Worgen form: draws a player as a worgen from the game's own files. Included by OwOTails.cpp, inside its namespace.
// Only how this client draws them changes: no field of the player is written, so race, class and everything addons ask for stay the same.
// While the client works out a player's body, the row of their display in CreatureDisplayInfo is one of ours, which names the worgen's model
// and fur. Whoever has another shape already (druid forms, polymorph, the Orb) keeps that.
namespace worgen {
struct Fur { const char* name; uint32_t display; float tall; const char* tail; };
// tall: size for a human man. tail: the worgen tail in this fur's colours
constexpr Fur kFurs[] = {{"none", 0, 0, ""},
  {"black", 19122, .92f, "T1:B24B4756221F2A15131A74748080808010"}, {"brown", 19123, .92f, "T1:B2976D3F3E2716201409747480808080" "10"}, {"grey", 19124, .92f, "T1:B28A8E8839413F1E242474748080808010"},
  {"red", 19125, .92f, "T1:B2B4622E4C14102A0B0974748080808010"}, {"white", 19126, .92f, "T1:B2C9C2B46457493A302874748080808010"},
  {"old brown", 202, .92f, "T1:B25C432D2C1D12180F0974748080808010"}, {"old black", 203, .92f, "T1:B23030341414180A0A0C74748080808010"}, {"old white", 729, .92f, "T1:B2B9B4AA6B655C3A363074748080808010"}, {"old grey", 18174, .92f, "T1:B2686A6C3032341A1C1E74748080808010"}};
constexpr int kCount = sizeof kFurs / sizeof *kFurs;
struct Form { int fur = 0, tail = 0; bool on = false, fight = false; };      // tail: 0 the worgen's, 1 their usual one, 2 none; fight: turns into one in combat, and back to `on` after it
std::map<std::string, Form> forms;                      // by player name
bool shown = true;                                      // others too
int faults = 0;

constexpr uintptr_t kRows = 0xC0DE90, kMostRows = 0xC0DE94, kUpdate = 0x60ABE0, kPath = 0x600320;
enum : uint32_t { UnitRow = 0xB34, FDisplay = 0x20C, FNative = 0x210 };
typedef void(__fastcall* UnitFn)(uintptr_t unit, void*);
typedef const char*(__fastcall* PathFn)(uintptr_t unit, void*);
UnitFn oUpdate = nullptr; PathFn oPath = nullptr;
bool plain = false;                                     // for the way back, and between two furs

// Our row for this fur and race. Kept for good: the client holds on to it.
const uint32_t* row(int fur, uint32_t race, uint32_t sex) {
  static const float build[] = {1, 1, 1.02f, .74f, 1.08f, .95f, 1.14f, .56f, 1.05f, .6f, 1};      // human, orc, dwarf, night elf, undead, tauren, gnome, troll, goblin, high elf
  static std::map<uint32_t, std::array<uint32_t, 12>> made; if (race > 10) race = 0;
  auto it = made.find(fur << 8 | race << 1 | (sex & 1)); if (it != made.end()) return it->second.data();
  uint32_t id = kFurs[fur].display; uintptr_t rows = rd<uintptr_t>(kRows); if (!valid(rows) || id > rd<uint32_t>(kMostRows)) return nullptr;
  uintptr_t from = rd<uintptr_t>(rows + id * 4); if (!valid(from)) return nullptr;
  std::array<uint32_t, 12> r; memcpy(r.data(), reinterpret_cast<const void*>(from), sizeof r);
  float size = kFurs[fur].tall * build[race] * (sex & 1 ? .95f : 1); memcpy(&r[4], &size, 4);
  return (made[fur << 8 | race << 1 | (sex & 1)] = r).data();
}
bool isRow(uintptr_t p) { if (!valid(p)) return false; uint32_t id = rd<uint32_t>(p), rows = rd<uint32_t>(kRows); for (int i = 1; i < kCount; ++i) if (kFurs[i].display == id) return p != rd<uintptr_t>(rows + id * 4); return false; }
const Form* formOf(uintptr_t unit) {
  if (forms.empty()) return nullptr;
  uintptr_t f = rd<uintptr_t>(unit + UnitFields); if (!valid(f) || !(rd<uint32_t>(f + 8) & 0x10) || rd<uint32_t>(f + FDisplay) != rd<uint32_t>(f + FNative)) return nullptr;      // players in their own shape
  if (!g_view.show || (rd<uint64_t>(f) != pActivePlayer() && (!g_view.others || !shown))) return nullptr;
  const char* name = pPlayerName(unit, 0); auto it = name ? forms.find(name) : forms.end();
  if (it == forms.end() || !it->second.fur) return nullptr;
  if (!it->second.on && !(it->second.fight && (g_combat < 0 ? (rd<uint32_t>(f + 0xB8) & 0x80000) != 0 : g_combat > 0))) return nullptr;      // unit flag: in combat
  return &it->second;
}
const uint32_t* wanted(uintptr_t unit) {
  const Form* w = formOf(unit); if (!w) return nullptr;
  uint32_t b = rd<uint32_t>(rd<uintptr_t>(unit + UnitFields) + 0x90); return row(w->fur, b & 255, b >> 16 & 255);
}
struct Swap {                                           // the display's row is ours for as long as this lives
  const uint32_t** slot = nullptr; const uint32_t* was = nullptr;
  Swap(uintptr_t unit, const uint32_t* ours) {
    uint32_t id = rd<uint32_t>(rd<uintptr_t>(unit + UnitFields) + FDisplay); if (!ours || id > rd<uint32_t>(kMostRows)) return;
    slot = reinterpret_cast<const uint32_t**>(rd<uintptr_t>(kRows) + id * 4); was = *slot; *slot = ours;
  }
  ~Swap() { if (slot) *slot = was; }
};
void __fastcall hkUpdate(uintptr_t unit, void*) { Swap s(unit, plain ? nullptr : wanted(unit)); oUpdate(unit, nullptr); }
const char* __fastcall hkPath(uintptr_t unit, void*) { Swap s(unit, isRow(rd<uintptr_t>(unit + UnitRow)) ? wanted(unit) : nullptr); return oPath(unit, nullptr); }

// The cloud of a druid's shapeshift, played by the client itself, but without its bear; and on the way to a worgen a growl, the same one
// for everybody. Whoever does it by choice howls after it; in combat that would be a howl for every fight and every worgen.
struct Seen { bool wolf = false, own = false; DWORD at = 0; int puff = 0; };      // puff: 1 to a worgen, 2 back; own: not in some other shape
std::map<uint64_t, Seen> seen; bool quiet = false; int puffs = 0;
const auto pPlayKit = reinterpret_cast<void(__thiscall*)(uintptr_t unit, const void* spell, const uint32_t* kit, int how, const void*)>(0x60EDF0);
constexpr uintptr_t kKits = 0xC0D74C, kMostKits = 0xC0D750;
void puff(uint64_t g, uintptr_t unit, bool wolf, const Look* usual) {
  static uint32_t kit[35] = {}; uintptr_t rows = rd<uintptr_t>(kKits), from = valid(rows) && rd<uint32_t>(kMostKits) >= 3609 ? rd<uintptr_t>(rows + 3609 * 4) : 0;
  if (!kit[0] && valid(from)) { memcpy(kit, reinterpret_cast<const void*>(from), sizeof kit); kit[13] = 0; }      // 13: its sound
  if (kit[0]) pPlayKit(unit, nullptr, kit, 2, nullptr);
  ++puffs; tail::V3 at, my; if (!wolf || !g_rings.voices || (usual && usual->voice == 3) || !whereIs(g, at) || !whereIs(pActivePlayer(), my) || tail::len(at - my) > 60) return;
  static const char* growls[] = {"Creature\\Worgen\\mWorgenAttackA.wav", "Creature\\Worgen\\mWorgenAttackB.wav", "Creature\\Worgen\\mWorgenAttackC.wav"};
  EnterCriticalSection(&g_cs); g_cues.push_back({growls[((uint32_t)(g ^ halfMinute()) * 0x9E3779B1u >> 16) % 3], at, g, 10, 60, false});
  if (const Form* f = formOf(unit)) if (f->on) g_cues.push_back({"Creature\\Worgen\\mWorgenFidget3a.wav", at, g, 15, 100, false, .8, 0, GetTickCount() + 700});
  LeaveCriticalSection(&g_cs);
}

// Many times a second for every player in sight: changes the body when it isn't the one wanted. True: they are a worgen now.
bool shift(uintptr_t unit) {
  if (!oUpdate) return false;
  uintptr_t is = rd<uintptr_t>(unit + UnitRow); const uint32_t* want = wanted(unit); bool ours = isRow(is);
  if (want ? is != reinterpret_cast<uintptr_t>(want) : ours) {
    if (ours) { plain = true; hkUpdate(unit, nullptr); plain = false; }      // the client compares models, and would miss another fur
    if (want) hkUpdate(unit, nullptr);
    logf("%s: %s", pPlayerName(unit, 0), want ? kFurs[formOf(unit)->fur].name : "own shape");
  }
  uintptr_t f = rd<uintptr_t>(unit + UnitFields); bool own = rd<uint32_t>(f + FDisplay) == rd<uint32_t>(f + FNative); DWORD now = GetTickCount();
  if (seen.size() > 400) seen.clear();
  Seen& s = seen[rd<uint64_t>(f)]; if (s.wolf != (want != nullptr)) s.puff = !quiet && own && s.own && s.at && now - s.at < 1000 ? want ? 1 : 2 : 0;      // not for whoever comes into sight
  s.wolf = want != nullptr; s.own = own; s.at = now; return s.wolf;
}
// What they wear as a worgen: no ears of ours, and the tail they chose.
const Look* dress(uint64_t g, uintptr_t unit, const Look* usual) {
  static std::map<uint64_t, Look> made; if (made.size() > 400) made.clear();
  const Form* f = formOf(unit); if (!f || (f->tail == 1 && !usual)) return nullptr;
  Look l = usual ? *usual : Look(), t; l.when = 0;      // a worgen has its tail always or never
  if (!f->tail && look::parse(kFurs[f->fur].tail, t)) { l.shape = t.shape; l.pattern = t.pattern; l.rest = t.rest; l.bushy = t.bushy; for (int i = 0; i < 3; ++i) l.colour[i] = t.colour[i]; for (int i = 0; i < 6; ++i) l.v[i] = t.v[i]; }
  if (f->tail == 2) l.when = 2;
  l.ear = 0; l.bare = false; return &(made[g] = l);
}
}  // namespace worgen
