// The game's tauren in furs of their own (hides.h), in the player's own armour. Included by OwOTails.cpp after cata.h and worgen.h.
// As with the newer worgen (cata.h) the client gets one more race in memory: a copy of its tauren, with skins after the last one whose pictures are ours.
// The tauren themselves stay as they are, and so does the window where characters are made. While a tauren with a fur is put together it is one of that race.
namespace herd {
constexpr uint32_t kTauren = 6, kRace = 23; constexpr int kSlots = 32;
struct Slot { std::string key; std::vector<uint32_t*> rows[5]; DWORD used = 0; }; Slot slots[2][kSlots];      // rows by what they are, as in the game's table: skin, face, beard, hair, underwear
bool have = false; uint32_t firstSkin[2], firstHair[2]; hides::Paths paths[2];
std::map<std::string, skins::Skin> furs;                // by player name
struct Worn { int slot = 0; std::string key; }; std::map<uint64_t, Worn> worn;      // slot: from 1

const auto pOpen = reinterpret_cast<int(__stdcall*)(const char*, void**)>(0x6477A0); const auto pRead = reinterpret_cast<int(__stdcall*)(void*, void*, uint32_t, uint32_t*, void*, void*)>(0x648460); const auto pClose = reinterpret_cast<int(__stdcall*)(void*)>(0x648730);
std::string readGame(const std::string& path) {         // a picture from the game's archives, as the client finds it (also on its own loading thread)
  void* f = nullptr; if (path.empty() || !pOpen(path.c_str(), &f) || !f) return "";
  std::string s(148, 0); bool ok = pRead(f, &s[0], 148, nullptr, nullptr, nullptr) && !memcmp(s.data(), "BLP2", 4);
  if (ok) { uint32_t h[37], end = 1172; memcpy(h, s.data(), sizeof h); for (int i = 0; i < 16; ++i) if (h[21 + i] && h[5 + i] < 1u << 22 && h[21 + i] < 1u << 22) end = std::max(end, h[5 + i] + h[21 + i]); s.resize(end); ok = pRead(f, &s[148], end - 148, nullptr, nullptr, nullptr) != 0; }
  pClose(f); return ok ? s : "";
}
void addRace() {
  using namespace cata; Store &races = store(kRaces), &sec = store(kSections), &hairs = store(kHairs), &beards = store(kBeardRows);
  if (have || !valid(races.rows) || !valid(races.index) || !valid(sec.rows) || !valid(sec.index) || !valid(hairs.rows) || !valid(beards.rows)) return;
  auto row = [&](uint32_t id) { return id <= races.most ? rd<uint32_t>(uintptr_t(races.index) + id * 4) : 0u; };
  if (row(herd::kRace)) { logf("race %u is taken: no furs for tauren", herd::kRace); return; }
  uint32_t from = row(kTauren); if (!valid(from)) return;
  typedef std::array<uint32_t, 10> R; std::vector<R> old, S; const R* all = reinterpret_cast<const R*>(uintptr_t(sec.rows)); uint32_t most[2][5] = {}, last[2] = {};
  for (uint32_t i = 0; i < sec.count; ++i) if (const R& r = all[i]; r[1] == kTauren && r[2] < 2 && r[3] < 5 && !(r[9] & 1)) old.push_back(r), most[r[2]][r[3]] = std::max(most[r[2]][r[3]], r[5]), last[r[2]]++;
  if (!last[0] || !last[1]) return;
  uint32_t id = sec.most; auto str = [](uint32_t p) { const char* s = valid(p) ? reinterpret_cast<const char*>(uintptr_t(p)) : ""; return std::string(s); };
  for (const R& r : old) {
    R q = r; q[0] = ++id; q[1] = herd::kRace; S.push_back(q); hides::Paths& p = paths[r[2]]; const int c = r[5]; const std::string a = str(r[6]), b = str(r[7]);
    if (r[3] == 0) p.skin[c] = a, p.extra[c] = b; if (r[3] == 1) p.low[{(int)r[4], c}] = a, p.up[{(int)r[4], c}] = b; if (r[3] == 4) p.pelvis[c] = a, p.torso[c] = b; if (r[3] == 3 && !r[4] && !c) p.hair = a, p.scalpLow = b, p.scalpUp = str(r[8]);
  }
  for (int x = 0; x < 2; ++x) firstSkin[x] = std::max({most[x][0], most[x][1], most[x][4]}) + 1, firstHair[x] = std::max(most[x][3], most[x][2]) + 1;
  std::vector<std::array<int, 4>> mine;                 // sex, slot, kind, which of S
  for (const R& r : old) if (!r[5] && (r[3] != 1 || !r[4])) for (int k = 0; k < kSlots; ++k) { R q = r; q[0] = ++id; q[1] = herd::kRace; q[5] = (r[3] == 2 || r[3] == 3 ? firstHair : firstSkin)[r[2]] + k; mine.push_back({(int)r[2], k, (int)r[3], (int)S.size()}); S.push_back(q); }
  // The client counts them in one go: all of a sex, a kind and a variation have to be side by side, or it makes that list anew, too short, and writes past its end.
  std::vector<int> order(S.size()), place(S.size()); for (size_t i = 0; i < S.size(); ++i) order[i] = (int)i;
  std::stable_sort(order.begin(), order.end(), [&](int a, int b) { const R &p = S[a], &q = S[b]; return std::tie(p[2], p[3], p[4]) < std::tie(q[2], q[3], q[4]); });
  { std::vector<R> sorted; for (size_t i = 0; i < order.size(); ++i) { place[order[i]] = (int)i; sorted.push_back(S[order[i]]); sorted.back()[0] = sec.most + 1 + (uint32_t)i; } S = sorted; } for (auto& m : mine) m[3] = place[m[3]];
  const uint32_t was = sec.rows, bytes = sec.count * 40, first = sec.most + 1; more(sec, S); longer(sec, id); const uint32_t base = sec.rows + (sec.count - (uint32_t)S.size()) * 40;
  for (uint32_t i = 0; i < S.size(); ++i) reinterpret_cast<uint32_t*>(uintptr_t(sec.index))[first + i] = base + i * 40;
  for (auto& s : cata::slots) for (auto& o : s) for (uint32_t** p : {&o.skin, &o.face, &o.cloth}) if (uint32_t at = (uint32_t)reinterpret_cast<uintptr_t>(*p); at >= was && at < was + bytes) *p = reinterpret_cast<uint32_t*>(uintptr_t(at - was + sec.rows));      // the worgen's rows moved along
  for (uint32_t i = 0; i < first; ++i) if (uint32_t& at = reinterpret_cast<uint32_t*>(uintptr_t(sec.index))[i]; at >= was && at < was + bytes && rd<uint32_t>(at + 4) == cata::kRace) at = at - was + sec.rows;      // and the client has to find them there: it looks them up by number
  for (const auto& m : mine) slots[m[0]][m[1]].rows[m[2]].push_back(reinterpret_cast<uint32_t*>(uintptr_t(base + m[3] * 40)));
  std::vector<std::array<uint32_t, 6>> H; std::vector<R> B; const auto* h = reinterpret_cast<const std::array<uint32_t, 6>*>(uintptr_t(hairs.rows)); const R* b = reinterpret_cast<const R*>(uintptr_t(beards.rows));
  for (uint32_t i = 0; i < hairs.count; ++i) if (h[i][1] == kTauren) H.push_back(h[i]), H.back()[1] = herd::kRace;
  for (uint32_t i = 0; i < beards.count; ++i) if (b[i][0] == kTauren) B.push_back(b[i]), B.back()[0] = herd::kRace;
  more(hairs, H); more(beards, B);
  uint32_t* r = static_cast<uint32_t*>(pAlloc(29 * 4, "OwOTails", 0, 0)); memcpy(r, reinterpret_cast<const void*>(uintptr_t(from)), 29 * 4); r[0] = herd::kRace;
  longer(races, herd::kRace); reinterpret_cast<uint32_t*>(uintptr_t(races.index))[herd::kRace] = (uint32_t)reinterpret_cast<uintptr_t>(r);
  const Store& hide = store(kHelmets); for (uint32_t i = 0; i < hide.count && valid(hide.rows); ++i) { uint32_t* q = reinterpret_cast<uint32_t*>(uintptr_t(hide.rows) + i * 24); for (int k = 1; k < 6; ++k) if (q[k] & 1u << kTauren) q[k] |= 1u << herd::kRace; }
  have = true; logf("tauren furs: %u rows, skins from %u and %u, hair from %u and %u", (unsigned)S.size(), firstSkin[0], firstSkin[1], firstHair[0], firstHair[1]);
}
// The slot with this fur and face, from 1; 0: still being made; -1: can't be. As cata::slotOf.
int slotOf(const skins::Skin& skin, int sex, int face) {
  if (!have || skin.pattern >= hides::kPatterns) return -1;
  if (!paths[sex].low.count({face, 0})) face = 0;
  const hides::Files n = hides::files(skin, sex, face); const DWORD now = GetTickCount(); int old = 0;
  for (int i = 0; i < kSlots; ++i) { Slot& s = slots[sex][i]; if (s.key == n.skin) { s.used = now; return i + 1; } if (s.key.empty() ? !slots[sex][old].key.empty() : !slots[sex][old].key.empty() && (int)(s.used - slots[sex][old].used) < 0) old = i; }
  skins::Job j; j.code = n.skin; j.work = [skin, sex, face] { return hides::make(readGame, paths[sex], skins::maker.to, skin, sex, face); };
  if (int is = skins::maker.ask(n.skin, j); is != 1) return is ? -1 : 0;
  Slot& s = slots[sex][old]; if (!s.key.empty() && now - s.used < 5000) return -1;
  static std::map<std::string, uint32_t> texts; auto put = [&](uint32_t* row, int at, const std::string& f, bool sure) { if (!sure && !skins::exists(skins::maker.to + f)) return; uint32_t& t = texts[f]; if (!t) t = cata::text(std::string(kDir) + "skins\\" + f); row[at] = t; };
  for (uint32_t* r : s.rows[0]) put(r, 6, n.skin, true), put(r, 7, n.extra, true);
  for (uint32_t* r : s.rows[1]) put(r, 6, n.low, true), put(r, 7, n.up, true);
  for (uint32_t* r : s.rows[3]) { if (sex) put(r, 6, n.hair, false); put(r, 7, n.scalpLow, false); put(r, 8, n.scalpUp, false); }
  for (uint32_t* r : s.rows[4]) { put(r, 6, n.pelvis, true); if (sex) put(r, 7, n.torso, true); }
  s.key = n.skin; s.used = now; return old + 1;
}
// Which slot this player should wear now; 0 for none. ready: false while it is being made, and then it is the one they have.
int want(uintptr_t unit, bool& ready) {
  ready = true; if (!have || furs.empty() || worgen::isRow(rd<uintptr_t>(unit + worgen::UnitRow))) return 0;
  const uintptr_t f = rd<uintptr_t>(unit + UnitFields); if (!valid(f) || (rd<uint32_t>(f + FBytes0) & 255) != kTauren || rd<uint32_t>(f + worgen::FDisplay) != rd<uint32_t>(f + worgen::FNative)) return 0;
  const char* name = pPlayerName(unit, 0); auto it = name ? furs.find(name) : furs.end(); if (it == furs.end()) return 0;
  const bool me = rd<uint64_t>(f) == pActivePlayer(); const int mode = worgen::furMode; if (!(me ? mode || worgen::trying : mode > 1 || (mode && skins::lore(it->second)))) return 0;
  const int sex = rd<uint32_t>(f + FBytes0) >> 16 & 255 ? 1 : 0, s = slotOf(it->second, sex, rd<uint32_t>(f + FBytes) >> 8 & 255); if (s > 0) return s; if (s < 0) return 0;
  ready = false; auto w = worn.find(rd<uint64_t>(f)); if (w == worn.end() || !w->second.slot) return 0; Slot& o = slots[sex][w->second.slot - 1]; if (o.key != w->second.key) return 0;
  o.used = GetTickCount(); return w->second.slot;
}
int dressing(uintptr_t unit) {                          // the client puts this player together now
  const uintptr_t f = rd<uintptr_t>(unit + UnitFields); if (!have || !valid(f)) return 0; bool ready; const int s = want(unit, ready);
  if (!s) { worn.erase(rd<uint64_t>(f)); return 0; }
  if (worn.size() > 500) worn.clear(); worn[rd<uint64_t>(f)] = {s, slots[rd<uint32_t>(f + FBytes0) >> 16 & 255 ? 1 : 0][s - 1].key}; return s;
}
void data(uint32_t* c, int slot) { const int x = c[1] ? 1 : 0; c[0] = kRace; c[1] = x; c[2] = firstHair[x] + slot - 1; c[3] = firstSkin[x] + slot - 1; c[5] = 0; }
bool tick(uintptr_t unit) {                             // for everybody in sight: true if they wear what they should
  if (!have || (furs.empty() && worn.empty())) return true;
  const uintptr_t f = rd<uintptr_t>(unit + UnitFields); if (!valid(f) || (rd<uint32_t>(f + FBytes0) & 255) != kTauren || worgen::isRow(rd<uintptr_t>(unit + worgen::UnitRow)) || rd<uint32_t>(f + worgen::FDisplay) != rd<uint32_t>(f + worgen::FNative)) return true;
  bool ready; const int s = want(unit, ready); if (!ready) return false; auto w = worn.find(rd<uint64_t>(f)); const int is = w == worn.end() ? 0 : w->second.slot;
  if (s == is && (!s || slots[rd<uint32_t>(f + FBytes0) >> 16 & 255 ? 1 : 0][s - 1].key == w->second.key)) return true;
  if (!valid(rd<uintptr_t>(unit + 0xD30))) return false;
  cata::hkBuild(unit, nullptr); return true;
}
}  // namespace herd
