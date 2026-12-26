// Running Wild: a worgen who mounts runs on all fours instead of sitting on the mount. Included by OwOTails.cpp after worgen.h, inside its namespace.
// Only how this client draws them changes. The one place where the client makes a mount (0x607A00) does nothing for them, and a unit without a mount's
// model is moved like one on foot. The worgen from 2004 and Northrend run on all fours anyway. The Cataclysm one has movements of its own for it, with
// numbers this client doesn't know (from 618). Every model has a table of which number is which movement: while the client starts or measures one on
// such a body, the numbers it asks for lead to those. So it thinks it is an ordinary run, and speed, turns and jumps come from the client itself.
namespace wild {
struct Pair { uint16_t asked, played; };
constexpr Pair kPairs[] = {{0, 618}, {4, 620}, {5, 622}, {143, 622}, {13, 634}, {11, 630}, {12, 632}, {37, 640}, {38, 638}, {39, 642}, {187, 644}};      // stand, walk, run, sprint, backwards, left, right, jump, in the air, land, land running
constexpr int kPairCount = sizeof kPairs / sizeof *kPairs, kGallop = 622, kLookAround = 636;
constexpr uintptr_t kMount = 0x607A00, kPlay = 0x7121A0, kMeasure = 0x711A20;
enum : uint32_t { UnitMount = 0xDC, FMount = 0x214 };
typedef void(__fastcall* PlayFn)(uintptr_t model, void*, int bone, int id, int variation, int at, float speed, int blend, int first); typedef void(__fastcall* MeasureFn)(uintptr_t model, void*, int id, int variation, float* out);
worgen::UnitFn oMount = nullptr; PlayFn oPlay = nullptr; MeasureFn oMeasure = nullptr;
const auto pRemount = reinterpret_cast<void(__thiscall*)(uintptr_t unit, int fresh)>(0x5FFA50); const auto pPlaying = reinterpret_cast<int(__thiscall*)(uintptr_t model, int bone)>(0x712090); const auto pSpeed = reinterpret_cast<float(__thiscall*)(uintptr_t movement, int)>(0x7C4C90);

std::set<std::string> who, always, hasty;               // by player name: who wants it; who does it without a mount too; and who when clearly faster than an ordinary run
std::map<uint64_t, DWORD> dashed;                       // when each of those was last that fast
bool able[2] = {};                                      // does the Cataclysm worgen have the movements: files made before 0.7.0 don't
struct Body { uintptr_t header; DWORD at; }; std::map<uintptr_t, Body> bodies;      // the models that gallop now
std::set<uint64_t> without;                             // whose mount wasn't made

// Can be read from the file, and from the header of a loaded model (base 0 there, as the client has turned its offsets into addresses).
bool gallops(uintptr_t h, uintptr_t base, uint32_t size = ~0u) {
  uint32_t n = rd<uint32_t>(h + 0x1C), at = rd<uint32_t>(h + 0x20), t = rd<uint32_t>(h + 0x24); if (n > 2000 || t <= kGallop || (size != ~0u && (at > size || n * 0x44 > size - at))) return false;
  for (uint32_t i = 0; i < n; ++i) if (rd<uint16_t>(base + at + i * 0x44) == kGallop) return true;
  return false;
}
void look() {
  for (int s = 0; s < 2; ++s) {
    able[s] = false; FILE* f = nullptr; if (fopen_s(&f, gamePath(std::string(kDir) + (s ? "models\\Worgen_F.m2" : "models\\Worgen_M.m2")).c_str(), "rb") || !f) continue;
    std::string d(1 << 16, 0); d.resize(fread(&d[0], 1, d.size(), f)); fclose(f); uintptr_t p = reinterpret_cast<uintptr_t>(d.data()); able[s] = d.size() > 0x144 && gallops(p, p, (uint32_t)d.size());
  }
  logf("running wild: he %d, she %d", able[0], able[1]);
}
bool newer(uintptr_t unit) { return cata::looks.count(rd<uintptr_t>(unit + worgen::UnitRow)) != 0; }
int sexOf(uintptr_t f) { return rd<uint32_t>(f + 0x90) >> 16 & 255 ? 1 : 0; }
bool flying(uintptr_t f) { return (rd<uint32_t>(f + 0xB8) & 0x100000) != 0; }      // on a flight path, which counts as a mount too: there they sit on it
// Faster than 110% right now, whatever it comes from (less is spurs, boots or a night elf, which are always there): the client knows how fast everybody in sight moves, also in instances. Not in the water, where they swim.
// A moment longer than that, so that a change of direction doesn't make them stand up.
constexpr float kFast = 7 * 1.1f + .01f;      // yards per second; 7 is an ordinary run
bool fast(uintptr_t unit, uint64_t g) {
  const uintptr_t m = unit + 0x9A8; const uint32_t how = rd<uint32_t>(m + 0x40); const DWORD t = GetTickCount();
  if ((how & 0xF) && !(how & 0x200000) && pSpeed(m, 0) > kFast) { if (dashed.size() > 400) dashed.clear(); dashed[g] = t; return true; }
  auto d = dashed.find(g); return d != dashed.end() && !(how & 0x200000) && t - d->second < 300;
}
bool wanted(uintptr_t unit) {
  if (who.empty() || !worgen::isRow(rd<uintptr_t>(unit + worgen::UnitRow))) return false;
  uintptr_t f = rd<uintptr_t>(unit + UnitFields); if (!valid(f) || !(rd<uint32_t>(f + 8) & 0x10) || flying(f)) return false;
  const char* name = pPlayerName(unit, 0); return name && who.count(name) && (rd<int>(f + FMount) > 0 || always.count(name) || (hasty.count(name) && fast(unit, rd<uint64_t>(f)))) && (!newer(unit) || able[sexOf(f)]);
}
void __fastcall hkMount(uintptr_t unit, void*) {
  if (!rd<uintptr_t>(unit + UnitMount) && wanted(unit)) { if (without.size() > 400) without.clear(); without.insert(rd<uint64_t>(rd<uintptr_t>(unit + UnitFields))); return; }
  oMount(unit, nullptr);
}

struct Swap {                                           // the model's table leads to the movements on all fours for as long as this lives
  uint16_t* table = nullptr; uint16_t was[kPairCount]; uint32_t n = 0;
  Swap(uintptr_t model) {
    if (bodies.empty()) return;
    auto b = bodies.find(model); if (b == bodies.end() || !rd<uint32_t>(model + MLoaded)) return;
    uintptr_t sh = rd<uintptr_t>(model + MShared), h = valid(sh) ? rd<uintptr_t>(sh + SHeader) : 0; if (h != b->second.header) { bodies.erase(b); return; }
    n = rd<uint32_t>(h + 0x24); table = reinterpret_cast<uint16_t*>(rd<uintptr_t>(h + 0x28));
    for (int i = 0; i < kPairCount; ++i) if (kPairs[i].asked < n) { was[i] = table[kPairs[i].asked]; if (kPairs[i].played < n && table[kPairs[i].played] != 0xFFFF) table[kPairs[i].asked] = table[kPairs[i].played]; }
  }
  ~Swap() { if (table) for (int i = kPairCount - 1; i >= 0; --i) if (kPairs[i].asked < n) table[kPairs[i].asked] = was[i]; }
  Swap(const Swap&) = delete; Swap& operator=(const Swap&) = delete;
};
void __fastcall hkPlay(uintptr_t model, void*, int bone, int id, int variation, int at, float speed, int blend, int first) { Swap s(model); oPlay(model, nullptr, bone, id, variation, at, speed, blend, first); }
void __fastcall hkMeasure(uintptr_t model, void*, int id, int variation, float* out) { Swap s(model); oMeasure(model, nullptr, id, variation, out); }

// Standing on all fours they look around now and then: a second kind of standing, as the client has for others.
void lookAround(uintptr_t h) {
  uint32_t n = rd<uint32_t>(h + 0x24); uintptr_t t = rd<uintptr_t>(h + 0x28), all = rd<uintptr_t>(h + 0x20); if (n <= kLookAround) return;
  uint16_t a = rd<uint16_t>(t + 618 * 2), b = rd<uint16_t>(t + kLookAround * 2); if (a == 0xFFFF || b == 0xFFFF || rd<uint16_t>(all + a * 0x44 + 0x40) != 0xFFFF) return;
  *reinterpret_cast<uint32_t*>(all + a * 0x44 + 0x14) = 0x7FFF * 5 / 6; *reinterpret_cast<uint32_t*>(all + b * 0x44 + 0x14) = 0x7FFF - 0x7FFF * 5 / 6; *reinterpret_cast<uint16_t*>(all + a * 0x44 + 0x40) = b;
}
// What they are doing right now, once more, on all fours or on two legs: the client only starts a movement when its number changes.
void again(uintptr_t unit, uintptr_t body) {
  int id = pPlaying(body, -1); bool ours = false; for (const Pair& p : kPairs) ours |= p.asked == id; if (!ours) return;
  float info[40] = {}, speed = 1; hkMeasure(body, nullptr, id, 0, info); if (info[2] != 0) { speed = pSpeed(unit + 0x9A8, 0) / info[2]; if (!(speed > .05f && speed < 20)) speed = 1; }
  hkPlay(body, nullptr, -1, id, -1, 0, speed, 1, 1);
}
// With every look at the players in sight, after worgen::shift: takes the mount away, or gives it back.
void tick(uintptr_t unit) {
  if (!oMount || (who.empty() && without.empty() && bodies.empty())) return;
  uintptr_t f = rd<uintptr_t>(unit + UnitFields); if (!valid(f)) return;
  const uint64_t g = rd<uint64_t>(f); const bool want = wanted(unit), mount = rd<uintptr_t>(unit + UnitMount) != 0;
  if (want ? mount : !mount && without.count(g) && rd<int>(f + FMount) > 0) { if (!want) without.erase(g); pRemount(unit, 1); }
  if (!want) without.erase(g);
  uintptr_t body = rd<uintptr_t>(unit + UnitModel); if (!valid(body) || !rd<uint32_t>(body + MLoaded)) return;
  const bool now = want && newer(unit) && !rd<uintptr_t>(unit + UnitMount); auto b = bodies.find(body); const DWORD t = GetTickCount();
  if (now && b == bodies.end()) {
    uintptr_t sh = rd<uintptr_t>(body + MShared), h = valid(sh) ? rd<uintptr_t>(sh + SHeader) : 0; if (!valid(h) || !gallops(h, 0)) return;
    lookAround(h); bodies[body] = {h, t}; again(unit, body); logf("%s runs wild", pPlayerName(unit, 0));
  } else if (now) b->second.at = t;
  else if (b != bodies.end()) { bodies.erase(b); if (!rd<uintptr_t>(unit + UnitMount)) again(unit, body); }
}
void tidy() { const DWORD t = GetTickCount(); for (auto i = bodies.begin(); i != bodies.end();) if (t - i->second.at > 2000) i = bodies.erase(i); else ++i; }      // out of sight, or their model is gone
}  // namespace wild
