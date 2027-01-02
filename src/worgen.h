// Worgen form: draws a player as a worgen from the game's own files. Included by OwOTails.cpp, inside its namespace.
// Only how this client draws them changes: no field of the player is written, so race, class and everything addons ask for stay the same.
// While the client works out a player's body, the row of their display in CreatureDisplayInfo is one of ours, which names the worgen's model
// and fur. Whoever has another shape already (polymorph, the Orb, and druid forms unless they chose otherwise) keeps that.
namespace worgen {
struct Fur { const char* name; uint32_t display; float tall; const char* tail; };
// The last one is the newer body in the player's own gear (cata.h), which has furs of its own.
// tall: size for a human man. tail: the worgen tail in this fur's colours
constexpr Fur kFurs[] = {{"none", 0, 0, ""},
  {"black", 19122, .92f, "T1:B24B4756221F2A15131A74748080808010"}, {"brown", 19123, .92f, "T1:B2976D3F3E2716201409747480808080" "10"}, {"grey", 19124, .92f, "T1:B28A8E8839413F1E242474748080808010"},
  {"red", 19125, .92f, "T1:B2B4622E4C14102A0B0974748080808010"}, {"white", 19126, .92f, "T1:B2C9C2B46457493A302874748080808010"},
  {"old brown", 202, .92f, "T1:B25C432D2C1D12180F0974748080808010"}, {"old black", 203, .92f, "T1:B23030341414180A0A0C74748080808010"}, {"old white", 729, .92f, "T1:B2B9B4AA6B655C3A363074748080808010"}, {"old grey", 18174, .92f, "T1:B2686A6C3032341A1C1E74748080808010"}, {"cataclysm", 0, 1, ""}};
constexpr const char* kTails[2][13] = {{"T1:B25054573D3E4035353674748080808010", "T1:B262554C40413C36353374748080808010", "T1:B2383A3729292925252574748080808010", "T1:B27F8E8A595B5D46494974748080808010", "T1:B25B554C3938352B2C2974748080808010", "T1:B2595F624C47483F373874748080808010", "T1:B245495A34314329273774748080808010", "T1:B2393B40302C2E29262474748080808010"},
  {"T1:B254595C3D3E3F33333574748080808010", "T1:B26C6A693F404332323474748080808010", "T1:B27A6E5C4C454035343474748080808010", "T1:B24D44372F271B221C1274748080808010", "T1:B23831252821161B180E74748080808010", "T1:B25C4C453A322D29292674748080808010", "T1:B2593C29331F1728171274748080808010", "T1:B231333122201C1A181574748080808010", "T1:B22524211B191814131374748080808010", "T1:B2727161514C463C353474748080808010", "T1:B2514F3F3A352C30292374748080808010", "T1:B22B2A261F1B1A1B161574748080808010"}};
constexpr int kInstead[2][13] = {{3, 2, 1, 5, 2, 3, 1, 1}, {3, 3, 5, 2, 2, 4, 4, 1, 1, 5, 2, 1}};      // the Northrend fur for those furs, without the files
constexpr int kCount = sizeof kFurs / sizeof *kFurs, kCata = kCount - 1;
std::map<std::string, skins::Skin> furs; int furMode = 2; bool trying = false;      // colours of their own, by player name; whose are shown: 2 all, 1 the lore-friendly ones, 0 none; trying: in the menu your own always
struct Form { int fur = 0, tail = 0; bool on = false, fight = false; cata::Pick pick; };      // tail: 0 the worgen's, 1 their usual one, 2 none; fight: turns into one in combat, and back to `on` after it
std::map<std::string, Form> forms;                      // by player name
bool shown = true;                                      // others too
std::set<std::string> over;                             // who stays a worgen in the forms of druids and shamans
int faults = 0;

constexpr uintptr_t kRows = 0xC0DE90, kMostRows = 0xC0DE94, kUpdate = 0x60ABE0, kPath = 0x600320;
enum : uint32_t { UnitRow = 0xB34, FDisplay = 0x20C, FNative = 0x210 };
typedef void(__fastcall* UnitFn)(uintptr_t unit, void*);
typedef const char*(__fastcall* PathFn)(uintptr_t unit, void*);
UnitFn oUpdate = nullptr; PathFn oPath = nullptr;
#ifdef OWO_DEV
std::string preview;                                    // OwOTailPreview: another model in place of the worgen's, for looking at one we don't have yet
#endif
bool plain = false;                                     // for the way back, and between two furs

// Our row for this fur and race. Kept for good: the client holds on to it.
std::set<uintptr_t> ourRows;
const uint32_t* row(int fur, uint32_t race, uint32_t sex, const cata::Pick& p, int percent) {
  static const float build[] = {1, 1, 1.02f, .74f, 1.08f, .95f, 1.14f, .56f, 1.05f, .6f, 1};      // human, orc, dwarf, night elf, undead, tauren, gnome, troll, goblin, high elf
  static std::map<uint64_t, std::array<uint32_t, 12>> made; if (race > 10) race = 0; sex = sex ? 1 : 0; const bool newer = fur == kCata && cata::have; if (fur == kCata && !newer) fur = kInstead[sex][p.fur];
  uint64_t key = (uint64_t)percent << 50 | fur << 8 | race << 1 | sex; if (newer) key |= (uint64_t)(p.fur << 18 | p.face << 12 | p.mane << 8 | p.ears << 4 | p.beard) << 20 | (uint64_t)p.slot << 58;
#ifdef OWO_DEV
  if (!preview.empty()) key |= 0x10000;
#endif
  auto it = made.find(key); if (it != made.end()) return it->second.data();
  uint32_t id = newer ? 49 + sex : kFurs[fur].display; uintptr_t rows = rd<uintptr_t>(kRows); if (!valid(rows) || id > rd<uint32_t>(kMostRows)) return nullptr;
  uintptr_t from = rd<uintptr_t>(rows + id * 4); if (!valid(from)) return nullptr;
  std::array<uint32_t, 12> r; memcpy(r.data(), reinterpret_cast<const void*>(from), sizeof r);
  float size = kFurs[fur].tall * build[race] * (sex & 1 ? .95f : 1);
#ifdef OWO_DEV
  if (!preview.empty()) size = build[race];
#endif
  if (newer) size = build[race], r[1] = cata::model[sex];
  size *= percent / 100.f; memcpy(&r[4], &size, 4);
  const uint32_t* made1 = (made[key] = r).data(); ourRows.insert(reinterpret_cast<uintptr_t>(made1)); if (newer) cata::looks[reinterpret_cast<uintptr_t>(made1)] = p;
  return made1;
}
bool isRow(uintptr_t p) { return ourRows.count(p) != 0; }
const skins::Skin* furOf(uintptr_t unit) {              // their own colours, if they have some and they are to be seen
  if (furs.empty()) return nullptr;
  const char* name = pPlayerName(unit, 0); auto it = name ? furs.find(name) : furs.end(); if (it == furs.end()) return nullptr;
  const bool me = rd<uint64_t>(rd<uintptr_t>(unit + UnitFields)) == pActivePlayer(); return me ? furMode || trying ? &it->second : nullptr : furMode > 1 || (furMode && skins::lore(it->second)) ? &it->second : nullptr;
}
const Form* formOf(uintptr_t unit);
std::map<std::string, wearears::Set> ears;              // by player name: how they wear the newer worgen's own ears
std::map<std::string, int> heads;                       // by player name: which head of chimera.h they wear on the newer worgen, from 1
int headOf(uintptr_t unit) {
  if (heads.empty() || !isRow(rd<uintptr_t>(unit + UnitRow))) return 0;
  const char* name = pPlayerName(unit, 0); auto it = name ? heads.find(name) : heads.end(); const Form* f = it == heads.end() ? nullptr : formOf(unit); return f && f->fur == kCata ? it->second : 0;
}
const wearears::Set* earsOf(uintptr_t unit) {
  if (ears.empty() || !isRow(rd<uintptr_t>(unit + UnitRow))) return nullptr;
  const char* name = pPlayerName(unit, 0); auto it = name ? ears.find(name) : ears.end(); const Form* f = it == ears.end() ? nullptr : formOf(unit); return f && f->fur == kCata ? &it->second : nullptr;
}
const skins::Eyes* eyesOf(uintptr_t unit) {             // the light in their eyes, while they are the newer worgen
  if (furs.empty() || !isRow(rd<uintptr_t>(unit + UnitRow))) return nullptr;
  const Form* f = formOf(unit); const skins::Skin* s = f && f->fur == kCata ? furOf(unit) : nullptr; return s && s->eyes.glow ? &s->eyes : nullptr;
}
std::string sharpOf(uintptr_t unit) {                   // the large picture of the face they wear, for the second head; "" for the usual one
  uintptr_t row = rd<uintptr_t>(unit + UnitRow); if (!cata::g_sharp || furs.empty() || !isRow(row)) return "";
  auto l = cata::looks.find(row); return l != cata::looks.end() && l->second.slot ? cata::slots[rd<uint32_t>(rd<uintptr_t>(unit + UnitFields) + 0x90) >> 16 & 255 ? 1 : 0][l->second.slot - 1].sharp : "";
}
cata::Pick pickOf(uintptr_t unit, const Form& w) {
  uintptr_t f = rd<uintptr_t>(unit + UnitFields); int sex = rd<uint32_t>(f + 0x90) >> 16 & 255 ? 1 : 0; cata::Pick p = cata::resolve(w.pick, sex, rd<uint32_t>(f + FBytes), rd<uint32_t>(f + FBytes + 4));
  if (const skins::Skin* s = furOf(unit)) {
    p.slot = cata::slotOf(*s, sex, p); if (p.slot > 0) return p;
    if (!p.slot) { auto is = cata::looks.find(rd<uintptr_t>(unit + UnitRow)); if (is != cata::looks.end() && is->second.slot) { p.slot = is->second.slot; cata::slots[sex][p.slot - 1].used = GetTickCount(); return p; } }      // the last one until the new one is ready
    p.slot = 0;
  }
  return p;
}
// The form a player is in, which the server tells everybody (third byte of field 0x228). Only those with a body of their own, by SpellShapeshiftForm.dbc:
// cat, tree, travel, aquatic, bear, dire bear, tree of life, swift travel, the creatures' bear and cat, ghost wolf, moonkin. Not stances, stealth or shadowform.
bool inForm(uintptr_t f) { uint32_t n = rd<uint32_t>(f + 0x228) >> 16 & 255; return n < 32 && (1u << n & (0x3Eu | 1u << 8 | 1u << 9 | 1u << 11 | 1u << 14 | 1u << 15 | 1u << 16 | 1u << 31)); }
bool ownShape(uintptr_t unit, uintptr_t f) {
  if (rd<uint32_t>(f + FDisplay) == rd<uint32_t>(f + FNative)) return true;
  if (over.empty() || !inForm(f)) return false;
  const char* name = pPlayerName(unit, 0); return name && over.count(name);
}
// The server sizes a form for its own model: a tauren is 1.35 times as big as his cat. In per cent, what brings a worgen in a form back to their usual size.
int sizeOf(uintptr_t f) {
  struct Size { float usual = 0; int now = 100; bool in = false; }; static std::map<uint64_t, Size> all; if (all.size() > 400) all.clear();
  Size& s = all[rd<uint64_t>(f)]; float scale = rd<float>(f + 0x10); uint32_t b = rd<uint32_t>(f + 0x90);
  if (rd<uint32_t>(f + FDisplay) == rd<uint32_t>(f + FNative)) { s.usual = scale; s.in = false; return s.now = 100; }
  if (!s.in) { s.in = true; if (s.usual <= 0) s.usual = (b & 255) != 6 ? 1 : b >> 16 & 255 ? 1.25f : 1.35f; s.now = scale > 0 ? std::clamp((int)(s.usual / scale * 100 + .5f), 50, 200) : 100; }
  return s.now;
}
const Form* formOf(uintptr_t unit) {
  if (forms.empty()) return nullptr;
  uintptr_t f = rd<uintptr_t>(unit + UnitFields); if (!valid(f) || !(rd<uint32_t>(f + 8) & 0x10) || !ownShape(unit, f)) return nullptr;      // players in their own shape
  if (!g_view.show || (rd<uint64_t>(f) != pActivePlayer() && (!g_view.others || !shown))) return nullptr;
  const char* name = pPlayerName(unit, 0); auto it = name ? forms.find(name) : forms.end();
  if (it == forms.end() || !it->second.fur) return nullptr;
  if (!it->second.on && !(it->second.fight && (g_combat < 0 ? (rd<uint32_t>(f + 0xB8) & 0x80000) != 0 : g_combat > 0))) return nullptr;      // unit flag: in combat
  return &it->second;
}
const uint32_t* wanted(uintptr_t unit) {
  const Form* w = formOf(unit); if (!w) return nullptr;
  uintptr_t f = rd<uintptr_t>(unit + UnitFields); uint32_t b = rd<uint32_t>(f + 0x90); return row(w->fur, b & 255, b >> 16 & 255, w->fur == kCata ? pickOf(unit, *w) : cata::Pick(), sizeOf(f));
}
struct Swap {                                           // the display's row is ours for as long as this lives
  const uint32_t** slot = nullptr; const uint32_t* was = nullptr; cata::Native native;
  Swap(uintptr_t unit, const uint32_t* ours) : native(unit, ours != nullptr) {
    uint32_t id = rd<uint32_t>(rd<uintptr_t>(unit + UnitFields) + FDisplay); if (!ours || id > rd<uint32_t>(kMostRows)) return;
    slot = reinterpret_cast<const uint32_t**>(rd<uintptr_t>(kRows) + id * 4); was = *slot; *slot = ours;
  }
  ~Swap() { if (slot) *slot = was; }
};
void __fastcall hkUpdate(uintptr_t unit, void*) { Swap s(unit, plain ? nullptr : wanted(unit)); oUpdate(unit, nullptr); }
const char* __fastcall hkPath(uintptr_t unit, void*) { Swap s(unit, isRow(rd<uintptr_t>(unit + UnitRow)) ? wanted(unit) : nullptr);
#ifdef OWO_DEV
  if (!plain && !preview.empty() && wanted(unit)) return preview.c_str();
#endif
  return oPath(unit, nullptr); }

// Gear that changes, and helmet and cloak switched on and off, while a worgen is in a form.
typedef void(__fastcall* EquipFn)(uintptr_t unit, void*, uintptr_t item, int slot); EquipFn oEquip = nullptr;
void __fastcall hkEquip(uintptr_t unit, void*, uintptr_t item, int slot) { cata::Native n(unit, isRow(rd<uintptr_t>(unit + UnitRow))); oEquip(unit, nullptr, item, slot); }
constexpr uintptr_t kToggles[] = {0x5EE660, 0x5EE740, 0x5EE7F0, 0x5EE8D0};
UnitFn oToggle[4] = {};
template <int I> void __fastcall hkToggle(uintptr_t unit, void*) { cata::Native n(unit, isRow(rd<uintptr_t>(unit + UnitRow))); oToggle[I](unit, nullptr); }

// ---- voices: spoken emotes and "I can't do that yet" lines in a worgen's voice. The recordings aren't ours, so they aren't in this DLL: they
// are used when they lie in OwOTails\worgen\male and \female, named after their line (cheer01.ogg). Without them everything sounds as before.
struct Line { int id; const char* name; };
constexpr Line kEmoteLines[] = {{1, "yes"}, {19, "goodbye"}, {20, "laugh"}, {21, "cheer"}, {22, "chicken"}, {23, "laugh"}, {26, "congratulations"}, {31, "cry"}, {45, "laugh"}, {47, "laugh"}, {48, "hello"},
  {52, "laugh"}, {53, "hello"}, {55, "hello"}, {58, "kiss"}, {60, "laugh"}, {65, "cry"}, {66, "no"}, {67, "nod"}, {75, "roar"}, {76, "laugh"}, {85, "sigh"}, {97, "thankyou"}, {100, "cheer"}, {102, "hello"}, {114, "hello"}, {136, "chicken"},
  {143, "cry"}, {183, "raspberry"}, {264, "train"}, {303, "help"}, {304, "incomingdanger"}, {305, "charge"}, {306, "flee"}, {307, "attackmytarget"}, {323, "outofmana"}, {324, "followme"}, {325, "waithere"}, {326, "healme"},
  {327, "openfire"}, {328, "flirt"}, {329, "silly"}, {453, "yourewelcome"}};      // EmotesText.dbc
constexpr Line kErrorLines[] = {{0, "errinventoryfull"}, {1, "errnoammo"}, {2, "errcantequiplevel"}, {3, "errcantequipever"}, {4, "errcantdropsoulbounditem"}, {5, "erritemcooldown"}, {8, "errpartyfull"}, {10, "erroutofrange"},
  {11, "errinvalidattacktarget"}, {12, "errspellcooldown"}, {13, "errcantlearnspell"}, {14, "erritemlocked"}, {15, "errnomana"}, {17, "errlootdidntkill"}, {18, "errcantcreatehere"}, {20, "erralreadyingroup"}, {22, "errnotenoughmoney"},
  {25, "errnotabag"}, {28, "errammoonly"}, {29, "errbagfull"}, {30, "erritemmaxcount"}, {31, "errlootdidntkill"}, {33, "erritemlocked"}, {35, "errloottoofar"}, {38, "errgenericnotarget"}, {39, "errnotenoughmoney"},
  {40, "errnotenoughmoney"}, {41, "errcantequipskill"}, {42, "err2hequipped"}, {43, "err2hskillnotfound"}, {44, "errnotequippable"}, {45, "errgenericnotarget"}, {46, "erroutofrange"}, {47, "errpotioncooldown"}, {48, "errcantuseitem"},
  {49, "errmustequipitem"}, {50, "errabilitycooldown"}, {51, "errcantuseitem"}, {52, "errchestinuse"}, {54, "errnotenoughmoney"}, {55, "erritemlocked"}, {57, "erroutofrange"}, {59, "errcanttradesoulbounditem"}, {61, "erritemlocked"},
  {62, "errguildpermissions"}, {63, "errnorage"}, {64, "errnoenergy"}};      // VocalUISounds.dbc
constexpr int kSpeaks = 99;                             // Cue.what of a spoken line
constexpr const char* kGrowls[] = {"Creature\\Worgen\\mWorgenAttackA.wav", "Creature\\Worgen\\mWorgenAttackB.wav", "Creature\\Worgen\\mWorgenAttackC.wav"};
bool looked = false;                                    // for the recordings; again after /reload
// A recording of this line for this unit, or "" when they are no worgen or there is none. take: which one, the same everywhere.
std::string recording(uintptr_t unit, const char* line, uint32_t take) {
  static std::map<std::string, std::vector<std::string>> have;
  if (!looked) {
    looked = true; have.clear(); int n = 0;
    for (const char* sex : {"male\\", "female\\"}) {
      WIN32_FIND_DATAA f; std::string dir = std::string("worgen\\") + sex; HANDLE h = FindFirstFileA(gamePath(std::string(kDir) + dir + "*.ogg").c_str(), &f); if (h == INVALID_HANDLE_VALUE) continue;
      do { std::string file = f.cFileName; for (char& c : file) c = (char)tolower((unsigned char)c); size_t end = file.find('.'); if (end > 2) have[dir + file.substr(0, end - 2)].push_back(dir + file), ++n; } while (FindNextFileA(h, &f)); FindClose(h);
    }
    for (auto& v : have) std::sort(v.second.begin(), v.second.end()); logf("worgen voices: %d recordings", n);
  }
  if (!formOf(unit)) return {};
  auto it = have.find((rd<uint32_t>(rd<uintptr_t>(unit + UnitFields) + 0x90) >> 16 & 255 ? "worgen\\female\\" : "worgen\\male\\") + std::string(line)); if (it != have.end()) return it->second[take % it->second.size()];
  return strcmp(line, "roar") ? "" : kGrowls[take % 3];      // the game has a growl for that at least
}
bool speak(uintptr_t unit, const std::string& file, bool flat) {
  uint64_t g = rd<uint64_t>(rd<uintptr_t>(unit + UnitFields)); tail::V3 at; if (file.empty() || !whereIs(g, at)) return false;
  for (size_t i = 0; i < g_playing.size(); ++i) if (g_playing[i].cue.guid == g && g_playing[i].cue.what == kSpeaks) { if (flat) return true; g_fmod.stop(g_playing[i].channel); g_playing.erase(g_playing.begin() + i--); }      // one mouth: a new emote cuts the old one off, an error line waits its turn
  Cue c{file, at, g, 10, 60, false, 1.1, kSpeaks}; EnterCriticalSection(&g_cs); g_cues.push_back(c); LeaveCriticalSection(&g_cs); return true;
}
template <int N> const char* lineOf(const Line (&all)[N], int id) { for (const Line& l : all) if (l.id == id) return l.name; return nullptr; }
// Text emotes: the client asks which sound belongs to race and sex. For a worgen the answer is none, and we play the line instead, but only
// when the client got that far: not for ignored players, or with emote sounds off. The server tells everybody the same take,
// but of the ones their own race has, which may be only one: so it moves on with every use and every half minute, alike for all who hear it.
typedef void(__fastcall* EmoteSoundFn)(uintptr_t unit, void*, int emote, int take); typedef int(__fastcall* SoundOfFn)(int emote, int race, int sex); typedef void(__fastcall* ErrorSoundFn)(int sex, int line);
EmoteSoundFn oEmoteSound = nullptr; SoundOfFn oSoundOf = nullptr; ErrorSoundFn oErrorSound = nullptr; int asked = 0;      // asked: 1 waiting for the question, 2 it came
uint32_t turn(uintptr_t unit, int emote) {
  static std::map<std::pair<uint64_t, int>, std::pair<uint32_t, uint32_t>> made; if (made.size() > 1000) made.clear();
  uint64_t g = rd<uint64_t>(rd<uintptr_t>(unit + UnitFields)); uint32_t half = halfMinute(); auto& c = made[{g, emote}]; if (c.first != half) c = {half, 0};
  return (((uint32_t)(g ^ half) * 0x9E3779B1u) >> 20) + c.second++;
}
int __fastcall hkSoundOf(int emote, int race, int sex) { if (asked) { asked = 2; return 0; } return oSoundOf(emote, race, sex); }
void __fastcall hkEmoteSound(uintptr_t unit, void*, int emote, int take) {
  const char* line = lineOf(kEmoteLines, emote); std::string f = line && g_fmod.ok ? recording(unit, line, (uint32_t)std::max(0, take) + turn(unit, emote)) : "";
  if (!f.empty()) asked = 1;
  oEmoteSound(unit, nullptr, emote, take); if (asked == 2) speak(unit, f, false); asked = 0;
}
void __fastcall hkErrorSound(int sex, int id) {         // your own character only
  const char* line = lineOf(kErrorLines, id); uintptr_t me = line && g_fmod.ok ? pObjectPtr(kPlayer, nullptr, pActivePlayer(), 0) : 0;
  std::string f = valid(me) && setting("EnableErrorSpeech", 1) != 0 ? recording(me, line, GetTickCount() / 1000) : "";
  if (f.empty() || !speak(me, f, true)) oErrorSound(sex, id);
}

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
  ++puffs; tail::V3 at, my; if (!wolf || !g_rings.voices || (usual && usual->voice == 3) || ignored(unit) || !whereIs(g, at) || !whereIs(pActivePlayer(), my) || tail::len(at - my) > 60 * g_loud.voiceReach) return;
  EnterCriticalSection(&g_cs); g_cues.push_back({kGrowls[((uint32_t)(g ^ halfMinute()) * 0x9E3779B1u >> 16) % 3], at, g, 10, 60, false});
  if (const Form* f = formOf(unit)) if (std::string own = recording(unit, "howl", halfMinute()); f->on) g_cues.push_back({own.empty() ? "Creature\\Worgen\\mWorgenFidget3a.wav" : own, at, g, 15, 100, false, .8, 0, GetTickCount() + 700});
  LeaveCriticalSection(&g_cs);
}

// Many times a second for every player in sight: changes the body when it isn't the one wanted. True: they are a worgen now.
bool shift(uintptr_t unit) {
  if (!oUpdate) return false;
  uintptr_t is = rd<uintptr_t>(unit + UnitRow); const uint32_t* want = wanted(unit); bool ours = isRow(is);
  if (want ? is != reinterpret_cast<uintptr_t>(want) : ours) {
    if (ours && want && is && rd<uint32_t>(is + 4) == want[1] && rd<uint32_t>(is + 16) == want[4] && cata::looks.count(is) && valid(rd<uintptr_t>(unit + 0xD30))) {      // the same body with another fur or face: only its looks are made again
      *reinterpret_cast<uintptr_t*>(unit + UnitRow) = reinterpret_cast<uintptr_t>(want); cata::hkBuild(unit, nullptr); return true;
    }
    if (ours) { plain = true; hkUpdate(unit, nullptr); plain = false; }      // the client compares models, and would miss another fur
    if (want) hkUpdate(unit, nullptr);
    uintptr_t snd = rd<uintptr_t>(unit + 0xB40); logf("%s: %s, combat sounds %u", pPlayerName(unit, 0), want ? kFurs[formOf(unit)->fur].name : "own shape", valid(snd) ? rd<uint32_t>(snd) : 0);
  }
  uintptr_t f = rd<uintptr_t>(unit + UnitFields); bool own = ownShape(unit, f); DWORD now = GetTickCount();
  if (seen.size() > 400) seen.clear();
  Seen& s = seen[rd<uint64_t>(f)]; if (s.wolf != (want != nullptr)) s.puff = !quiet && own && s.own && s.at && now - s.at < 1000 ? want ? 1 : 2 : 0;      // not for whoever comes into sight
  s.wolf = want != nullptr; s.own = own; s.at = now; return s.wolf;
}
// What they wear as a worgen: no ears of ours, and the tail they chose.
const Look* dress(uint64_t g, uintptr_t unit, const Look* usual) {
  static std::map<uint64_t, Look> made; if (made.size() > 400) made.clear();
  const Form* f = formOf(unit); if (!f || (f->tail == 1 && !usual)) return nullptr;
  Look l = usual ? *usual : Look(), t; l.when = f->tail == 1 && usual->when == 2 ? 2 : 0;      // a worgen has its tail always or never
  if (!f->tail && look::parse(f->fur == kCata ? kTails[rd<uint32_t>(rd<uintptr_t>(unit + UnitFields) + 0x90) >> 16 & 255 ? 1 : 0][pickOf(unit, *f).fur] : kFurs[f->fur].tail, t)) { l.shape = t.shape; l.pattern = t.pattern; l.rest = t.rest; l.bushy = t.bushy; for (int i = 0; i < 3; ++i) l.colour[i] = t.colour[i]; for (int i = 0; i < 6; ++i) l.v[i] = t.v[i]; }
  if (!f->tail && f->fur == kCata) if (const skins::Skin* s = furOf(unit); s && s->pattern >= 0) {      // the worgen tail in the same colours
    static const struct { int pattern, a, b, c; } as[skins::kPatterns] = {{0, 0, 0, 0}, {1, 0, 1, 0}, {6, 0, 2, 2}, {0, 0, 0, 0}, {2, 3, 0, 3}, {2, 0, 1, 3}, {3, 0, 2, 2}, {4, 0, 1, 2}, {2, 2, 1, 2}, {7, 0, 2, 3}, {3, 0, 2, 2}, {1, 0, 1, 0}, {1, 0, 1, 0}, {1, 0, 1, 0}, {6, 0, 2, 2}};      // Hellhound: dark, with a white tip
    const auto& t2 = as[s->pattern]; l.pattern = t2.pattern; l.colour[0] = s->colour[t2.a]; l.colour[1] = s->colour[t2.b]; l.colour[2] = s->colour[t2.c];
  }
  if (f->tail == 2) l.when = 2;
  l.ear = 0; l.bare = false; return &(made[g] = l);
}
}  // namespace worgen
