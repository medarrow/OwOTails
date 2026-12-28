// The newer worgen body, dressed in the player's own gear. Included by OwOTails.cpp before worgen.h.
// The client dresses races it finds in its tables, so the worgen is added to them, in memory, as one more race: its furs, faces and pieces.
// Then the body of a player whose display row is one of ours is put together like any other, only with that race and those choices.
// The files aren't ours, so they aren't in this DLL: OwOTails\worgen\male and \female, and models\Worgen_M.m2 and _F.m2. Without them: no such body.
namespace cata {
constexpr uint32_t kRace = 22;                          // the worgen's number in later versions of the game
constexpr int kFurs[2] = {8, 12}, kPlain[2] = {5, 9}, kCalm[2] = {5, 14};   // male, female: furs, those before the death knights', and the first face with glowing eyes
constexpr int kManes[2] = {12, 15}, kEars = 12, kBeards[2] = {12, 1};      // beards: the first is none
constexpr int kBeard[12] = {0, 2, 3, 4, 5, 7, 8, 10, 11, 13, 14, 15};      // their pieces in the model
struct Pick { int fur = 0, face = 0, mane = 0, ears = 0, beard = 0, slot = 0; };      // chosen: 0 automatic, else from 1. After resolve(): from 0
// Colours and patterns of the player's own (skins.h) are furs after the last one: rows without pictures at first, which get theirs when somebody needs them.
constexpr int kSlots = 48;
struct Slot { std::string key; uint32_t *skin = nullptr, *face = nullptr, *cloth = nullptr; DWORD used = 0; std::string sharp; int size = 1; }; Slot slots[2][kSlots];
bool have = false; std::vector<int> faces[2][13];      // the faces there are for each fur
int g_size = 1;                                         // how large furs of the player's own are drawn: 1, 2 or 4 times 256 (sheet.h)
bool g_sharp = false;                                    // faces of their own on the second, sharp head (bighead.h): an option, off at first
uint32_t model[2] = {}, helmets[3] = {}; uint32_t* raceRow = nullptr;                                 // numbers in CreatureModelData

int wrap(int v, int n) { return n > 0 ? ((v % n) + n) % n : 0; }
// Every choice ends up as something that exists: numbers past the end start again from the first. Automatic goes by the player's own skin,
// face, hair and beard, and never takes a death knight's fur or eyes.
Pick resolve(const Pick& p, int sex, uint32_t bytes, uint32_t bytes2) {
  sex = sex ? 1 : 0; int skin = bytes & 255, face = bytes >> 8 & 255, hair = bytes >> 16 & 255, colour = bytes >> 24, beard = bytes2 & 255; Pick r;
  r.fur = p.fur ? wrap(p.fur - 1, kFurs[sex]) : wrap(skin, kPlain[sex]);
  const std::vector<int>& f = faces[sex][r.fur]; int calm = 0; for (int v : f) calm += v < kCalm[sex]; r.face = f.empty() ? 0 : f[wrap(p.face ? p.face - 1 : face, p.face || !calm || r.fur >= kPlain[sex] ? (int)f.size() : calm)];
  r.mane = wrap(p.mane ? p.mane - 1 : hair, kManes[sex]); r.beard = wrap(p.beard ? p.beard - 1 : beard, kBeards[sex]); r.ears = wrap(p.ears ? p.ears - 1 : sex ? beard : colour, kEars);
  return r;
}

const auto pAlloc = reinterpret_cast<void*(__stdcall*)(uint32_t size, const char* file, int line, uint32_t flags)>(0x6462E0);      // the client frees these itself at the end
struct Store { uint32_t rows, count, index, most; };    // as the client keeps a table: rows, how many, rows by number, highest number
Store& store(uintptr_t at) { return *reinterpret_cast<Store*>(at); }
constexpr uintptr_t kRaces = 0xC0DED8, kSections = 0xC0DF64, kHairs = 0xC0DF78, kBeardRows = 0xC0DF28, kModels = 0xC0DE60, kHelmets = 0xC0DC44, kTables = 0x476020, kBuild = 0x5FB200, kInit = 0x476B90, kHelmet = 0x4799A0;
uint32_t text(const std::string& s) { char* p = static_cast<char*>(pAlloc((uint32_t)s.size() + 1, "OwOTails", 0, 0)); memcpy(p, s.c_str(), s.size() + 1); return (uint32_t)reinterpret_cast<uintptr_t>(p); }
void longer(Store& s, uint32_t most) {                  // room for higher numbers
  if (most <= s.most) return;
  uint32_t* p = static_cast<uint32_t*>(pAlloc((most + 1) * 4, "OwOTails", 0, 0)); memset(p, 0, (most + 1) * 4); memcpy(p, reinterpret_cast<const void*>(uintptr_t(s.index)), (s.most + 1) * 4);
  s.index = (uint32_t)reinterpret_cast<uintptr_t>(p); s.most = most;
}
template <size_t N> void more(Store& s, const std::vector<std::array<uint32_t, N>>& add) {      // rows at the end; the old ones stay where they were too, as others hold on to them
  uint32_t old = s.count * N * 4; char* p = static_cast<char*>(pAlloc(old + (uint32_t)add.size() * N * 4, "OwOTails", 0, 0));
  memcpy(p, reinterpret_cast<const void*>(uintptr_t(s.rows)), old); memcpy(p + old, add.data(), add.size() * N * 4); s.rows = (uint32_t)reinterpret_cast<uintptr_t>(p); s.count += (uint32_t)add.size();
}
bool there(const std::string& p) { return GetFileAttributesA(gamePath(p).c_str()) != INVALID_FILE_ATTRIBUTES; }
void addRace() {
  Store &races = store(kRaces), &sec = store(kSections), &models = store(kModels);
  auto row = [](const Store& s, uint32_t id) { return id <= s.most && valid(s.index) ? rd<uint32_t>(uintptr_t(s.index) + id * 4) : 0u; };
  if (have || !valid(races.rows) || !valid(sec.rows) || !valid(models.rows) || !valid(store(kHairs).rows) || !valid(store(kBeardRows).rows)) return;
  const std::string dir = std::string(kDir) + "worgen\\"; if (!there(std::string(kDir) + "models\\Worgen_M.m2") || !there(std::string(kDir) + "models\\Worgen_F.m2")) return;
  if (row(races, kRace)) { logf("race %u is taken: no new worgen", kRace); return; }
  uint32_t human = row(races, 1), wolf = row(models, 0x9EC), bodies[2] = {row(models, 49), row(models, 50)}; if (!valid(human) || !valid(wolf) || !valid(bodies[0]) || !valid(bodies[1])) return;

  std::vector<std::array<uint32_t, 10>> S, B; std::vector<std::array<uint32_t, 6>> H; const uint32_t none = text(""); uint32_t id = sec.most;
  size_t under[2] = {}; std::vector<std::array<size_t, 3>> spare;                // sex, and which rows of S
  for (uint32_t x = 0; x < 2; ++x) {
    const std::string d = dir + (x ? "female\\" : "male\\"); char f[40]; int nf = 0;
    auto path = [&](const char* how, int a, int b) { snprintf(f, sizeof f, how, a, b); return there(d + f) ? text(d + f) : none; };
    auto add = [&](uint32_t type, uint32_t variation, uint32_t colour, uint32_t a, uint32_t b) { S.push_back({++id, kRace, x, type, variation, colour, a, b, none, 0}); };
    for (int c = 0; c < kFurs[x]; ++c) { uint32_t skin = path("skin%02d.blp", c, 0); if (skin == none) { logf("worgen: %s is missing", f); return; } add(0, 0, c, skin, path("extra%02d.blp", c, 0)); }
    const uint32_t plain[4] = {path("skin%02d.blp", 0, 0), path("extra%02d.blp", 0, 0), path("low%02d_%02d.blp", 0, 0), path("up%02d_%02d.blp", 0, 0)}; const size_t own = S.size(); for (int c = 0; c < kSlots; ++c) add(0, 0, kFurs[x] + c, plain[0], plain[1]);
    for (int v = 0; v < 40; ++v) for (int c = 0; c < kFurs[x]; ++c) if (snprintf(f, sizeof f, "low%02d_%02d.blp", v, c), there(d + f)) faces[x][c].push_back(v), nf = v + 1;
    for (int v = 0; v < nf; ++v) { for (int c = 0; c < kFurs[x]; ++c) add(1, v, c, path("low%02d_%02d.blp", v, c), path("up%02d_%02d.blp", v, c)); if (!v) for (int c = 0; c < kSlots; ++c) { spare.push_back({x, own + c, S.size()}); add(1, 0, kFurs[x] + c, plain[2], plain[3]); } }
    for (int v = 0; v < kManes[x]; ++v) add(3, v, 0, none, none);
    uint32_t pelvis = path("pelvis.blp", 0, 0), torso = path("torso.blp", 0, 0); for (int c = 0; c < kFurs[x] + kSlots; ++c) {      // the leather on this fur; as it comes if that can't be made
      const int fur = c < kFurs[x] ? c : 0; uint32_t b = pelvis, t = torso; const skins::Skin plainOne;
      if (c < kFurs[x] && skins::makeCloth(skins::maker.from, skins::maker.to, plainOne, x, fur)) { b = text(std::string(kDir) + "skins\\" + skins::clothName(plainOne, x, fur, 0)); if (x) t = text(std::string(kDir) + "skins\\" + skins::clothName(plainOne, x, fur, 1)); }
      if (c == kFurs[x]) under[x] = S.size(); add(4, 0, c, b, t);
    }
    for (uint32_t v = 0; v < (uint32_t)kManes[x]; ++v) H.push_back({0, kRace, x, v, v + 2, 0});
    for (uint32_t b = 0; b < (uint32_t)kBeards[x]; ++b) for (uint32_t e = 0; e < (uint32_t)kEars; ++e) B.push_back({kRace, x, b * kEars + e, 0, 0, 0, (uint32_t)kBeard[b], 0, e + 2, 0});
  }
  uint32_t first = sec.most + 1; more(sec, S); longer(sec, id); for (uint32_t i = 0; i < S.size(); ++i) reinterpret_cast<uint32_t*>(uintptr_t(sec.index))[first + i] = sec.rows + (sec.count - (uint32_t)S.size() + i) * 40;
  { size_t base = sec.count - S.size(), i = 0; for (const auto& r : spare) { Slot& s = slots[r[0]][i % kSlots]; s.cloth = reinterpret_cast<uint32_t*>(uintptr_t(sec.rows) + (base + under[r[0]] + i++ % kSlots) * 40); s.skin = reinterpret_cast<uint32_t*>(uintptr_t(sec.rows) + (base + r[1]) * 40); s.face = reinterpret_cast<uint32_t*>(uintptr_t(sec.rows) + (base + r[2]) * 40); } }
  more(store(kHairs), H); more(store(kBeardRows), B);
  uint32_t* r = static_cast<uint32_t*>(pAlloc(29 * 4, "OwOTails", 0, 0)); memcpy(r, reinterpret_cast<const void*>(uintptr_t(human)), 29 * 4); r[0] = kRace; raceRow = r; helmets[0] = text("Or"); helmets[1] = text("Dw"); helmets[2] = text("Wo"); r[1] |= 2;      // 2: boots end at the ankle, as with tauren and trolls: the paws stay bare
  longer(races, kRace); reinterpret_cast<uint32_t*>(uintptr_t(races.index))[kRace] = (uint32_t)reinterpret_cast<uintptr_t>(r);
  longer(models, models.most + 2);
  for (uint32_t x = 0; x < 2; ++x) {
    uint32_t* m = static_cast<uint32_t*>(pAlloc(16 * 4, "OwOTails", 0, 0)); memcpy(m, reinterpret_cast<const void*>(uintptr_t(bodies[x])), 16 * 4); model[x] = models.most - 1 + x;
    m[0] = model[x]; m[2] = text(x ? "OwOTails\\Worgen_F.m2" : "OwOTails\\Worgen_M.m2"); m[13] = rd<uint32_t>(wolf + 13 * 4);      // 13: how it sounds in a fight
    reinterpret_cast<uint32_t*>(uintptr_t(models.index))[model[x]] = (uint32_t)reinterpret_cast<uintptr_t>(m);
  }
  // A helmet that hides a human's hair and beard hides the mane, beard and ears
  const Store& h = store(kHelmets); for (uint32_t i = 0; i < h.count && valid(h.rows); ++i) { uint32_t* q = reinterpret_cast<uint32_t*>(uintptr_t(h.rows) + i * 24); if (q[1] & 2) q[1] |= 1u << kRace, q[3] |= 1u << kRace; if (q[2] & 2) q[2] |= 1u << kRace; }
  have = true; logf("worgen race: %u pictures, bodies %u and %u, race table to %u", (unsigned)S.size(), model[0], model[1], races.most);
}
// The slot for a fur of the player's own on this body and face, from 1; 0: still being made; -1: can't be. Called often for everybody in sight, which
// keeps a slot from being given to somebody else: the client may read its pictures again whenever they change clothes.
constexpr int kLarge = 12;
int slotOf(const skins::Skin& as, int sex, const Pick& p, bool large = true) {
  skins::Skin skin = as; if (large && skin.pattern >= 0) skin.size = g_size;
  if (!have || !slots[sex][0].skin) return -1;
  const bool usual = skin.pattern < 0; const std::vector<int>& f = faces[sex][usual ? p.fur : 0]; if (f.empty()) return -1;
  int face = std::find(f.begin(), f.end(), p.face) != f.end() ? p.face : f[wrap(p.face, (int)f.size())]; DWORD now = GetTickCount(); std::string key = skins::name(skin, sex) + "_" + std::to_string(face) + (usual ? "_" + std::to_string(p.fur) : ""); for (int t = 0; t < 1 + sex; ++t) if (skin.cloth[t].kind) key += skins::clothName(skin, sex, p.fur, t);
  key += skins::eyeName(skin.eyes) + skins::paintName(skin);
  const bool big = g_sharp && (!usual || skin.face()); if (big) key += "+";
  if (skin.size > 1) {      // so many at most, or a crowd takes the memory of the game: the first ones seen, so also the player
    int many = 0; bool has = false; for (int x = 0; x < 2; ++x) for (const Slot& s : slots[x]) has = has || (x == sex && s.key == key), many += s.size > 1 && !s.key.empty() && now - s.used < 5000;
    if (many >= kLarge && !has) return slotOf(as, sex, p, false);
  }
  int old = 0;
  for (int i = 0; i < kSlots; ++i) { Slot& s = slots[sex][i]; if (s.key == key) { s.used = now; return i + 1; } if (s.key.empty() ? !slots[sex][old].key.empty() : !slots[sex][old].key.empty() && (int)(s.used - slots[sex][old].used) < 0) old = i; }
  int is = skins::maker.ask(key, {key, skin, sex, face, p.fur, big}); if (is != 1) return is ? -1 : 0;
  Slot& s = slots[sex][old]; if (!s.key.empty() && now - s.used < 5000) return -1;      // everybody in sight has one: too many
  static std::map<std::string, uint32_t> texts; auto str = [&](const std::string& n, bool made = true) { uint32_t& t = texts[made ? n : (sex ? "f" : "m") + n]; if (!t) t = text(std::string(kDir) + (made ? "skins\\" : sex ? "worgen\\female\\" : "worgen\\male\\") + n); return t; };
  skins::Files n = skins::files(skin, sex, face, p.fur); s.key = key; s.used = now; s.size = skin.size; s.sharp = big ? std::string(kDir) + "skins\\" + n.big : "";
  if (usual) { char b[4][24]; snprintf(b[0], 24, "skin%02d.blp", p.fur); snprintf(b[1], 24, "extra%02d.blp", p.fur); snprintf(b[2], 24, "low%02d_%02d.blp", face, p.fur); snprintf(b[3], 24, "up%02d_%02d.blp", face, p.fur); s.skin[6] = str(b[0], false); s.skin[7] = str(b[1], false); s.face[6] = str(b[2], false); s.face[7] = str(b[3], false); if (skin.face()) s.face[6] = str(n.low), s.face[7] = str(n.up); }
  else { s.skin[6] = str(n.skin); s.skin[7] = str(n.extra); s.face[6] = str(n.low); s.face[7] = str(n.up); }
  for (int t = 0; t < 2; ++t) if (t <= sex) s.cloth[6 + t] = str(skins::clothName(skin, sex, p.fur, t));
  return old + 1;
}
void(__fastcall* oTables)() = nullptr;
void (*moreRaces)() = nullptr; int (*dressing)(uintptr_t unit) = nullptr; void (*asOurs)(uint32_t* data, int slot) = nullptr; int hide = 0;      // herd.h: the tauren
void __fastcall hkTables() { addRace(); if (moreRaces) moreRaces(); oTables(); }      // the client is about to build its tables of looks

// Many places in the client only dress a player whose display is the native one. A worgen is one, also over a druid's form: so for as long
// as this lives, the two are the same.
struct Native {
  uint32_t* at = nullptr; uint32_t was = 0;
  Native(uintptr_t unit, bool on) {
    uintptr_t f = on ? rd<uintptr_t>(unit + UnitFields) : 0; if (!valid(f) || rd<uint32_t>(f + 0x20C) == rd<uint32_t>(f + 0x210)) return;
    at = reinterpret_cast<uint32_t*>(f + 0x210); was = *at; *at = rd<uint32_t>(f + 0x20C);
  }
  ~Native() { if (at) *at = was; }
  Native(const Native&) = delete;
};
const Pick* building = nullptr;                          // while a worgen is put together
typedef void(__fastcall* BuildFn)(uintptr_t unit, void*); typedef bool(__fastcall* InitFn)(uintptr_t component, void*, const uint32_t* data);
BuildFn oBuild = nullptr; InitFn oInit = nullptr;
std::map<uintptr_t, Pick> looks;                         // by display row
void __fastcall hkBuild(uintptr_t unit, void*) { auto it = looks.find(rd<uintptr_t>(unit + 0xB34)); building = it == looks.end() ? nullptr : &it->second; hide = !building && dressing ? dressing(unit) : 0; Native n(unit, building != nullptr); oBuild(unit, nullptr); building = nullptr; hide = 0; }
bool __fastcall hkInit(uintptr_t component, void*, const uint32_t* data) {      // data: race, sex, hair colour, skin, -, face, facial hair, hair style, ...
  if (!building && hide && data && data[0] == 6) { uint32_t c[0x5B]; memcpy(c, data, sizeof c); asOurs(c, hide); return oInit(component, nullptr, c); }
  if (!building || !data) return oInit(component, nullptr, data);
  uint32_t c[0x5B]; memcpy(c, data, sizeof c); c[0] = kRace; c[1] = c[1] ? 1 : 0; c[2] = 0; c[3] = building->slot ? kFurs[c[1]] + building->slot - 1 : building->fur; c[5] = building->slot ? 0 : building->face; c[6] = building->beard * kEars + building->ears; c[7] = building->mane;
  return oInit(component, nullptr, c);
}
// Helmets have a model for every race. The worgen's are in OwOTails\worgen\helmets if there is one, else an orc's fits him and a dwarf's her.
const char kHelmets2[] = "worgen\\helmets\\";
BuildFn oHelmet = nullptr;
void __fastcall hkHelmet(uintptr_t component, void*) {
  if (uintptr_t item = rd<uintptr_t>(component + 0x4A8); raceRow && rd<uint32_t>(component + 0x18) == kRace && valid(item) && valid(rd<uintptr_t>(item + 4))) {
    static std::map<std::string, bool> known; int sex = rd<uint32_t>(component + 0x1C) ? 1 : 0;
    std::string n = reinterpret_cast<const char*>(rd<uintptr_t>(item + 4)); n = n.substr(0, n.find_last_of('.')) + (sex ? "_WoF.m2" : "_WoM.m2");
    auto it = known.find(n); if (it == known.end()) it = known.emplace(n, there(std::string(kDir) + kHelmets2 + n)).first;
    raceRow[6] = it->second ? helmets[2] : helmets[sex];
  }
  oHelmet(component, nullptr);
}
}  // namespace cata
