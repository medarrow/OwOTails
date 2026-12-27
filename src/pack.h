// A tail's look in as few characters as possible, for messages to people outside the guild. No client code in here.
//
// A row of bits: most settings have one that says "as usual", and only the others follow with their value. The row is read as one big number
// and written in 88 characters: those that arrive unharmed. Not among them: | % backslash and spaces; s and S, which drunk characters slur; and >, because the
// server looks for the last one in a private addon message to find the name.
// Their order is mixed. The first character is a check on the others.
//
// Settings are only ever added at the end. Zeros at the end are left out, and what is missing reads as zeros, so 0 must always mean "as usual" there.
// A version that doesn't know the newer settings ignores what is left over.
#pragma once
#include "look.h"

namespace pack {

constexpr char kDigits[] = "R_N-B<yU(7,vt4HY&GC0Vg.;Xj/I91?n)k=x[^choQ6}#eAWEl8f]qF5@$mi!P+~d'OK:2Dp{\"rbT3Jzaw*Z`LMu";
constexpr int kBase = sizeof kDigits - 1; static_assert(kBase == 88, "88 characters");
constexpr size_t kMost = 160;      // characters; ours are at most 110 or so
constexpr uint8_t kUsual[6] = {0x74, 0x74, 0x80, 0x80, 0x80, 0x80};      // length, thickness, height, depth, tilt, floppiness of most tails

struct Writer {
  std::vector<bool> bits;
  void put(uint32_t v, int n) { while (n--) bits.push_back(v >> n & 1); }
  void opt(uint32_t v, int n, uint32_t usual) { put(v != usual, 1); if (v != usual) put(v, n); }
};
struct Reader {
  std::vector<bool> bits; size_t at = 0;
  uint32_t get(int n) { uint32_t v = 0; while (n--) v = v << 1 | (at < bits.size() && bits[at]), ++at; return v; }
  uint32_t opt(int n, uint32_t usual) { return get(1) ? get(n) : usual; }
};
inline int digit(char c) { const char* p = c ? strchr(kDigits, c) : nullptr; return p ? (int)(p - kDigits) : -1; }
inline char check(const std::string& s) { uint32_t h = 7; for (char c : s) h = (h * 31 + (uint8_t)c) % 65521; return kDigits[h % kBase]; }

inline std::string write(const std::vector<bool>& bits) {
  size_t n = bits.size(); while (n && !bits[n - 1]) --n;
  std::vector<int> d{1};      // the digits, lowest first; the 1 in front keeps the zeros at the start
  for (size_t i = 0; i < n; ++i) { int carry = bits[i]; for (int& x : d) x = x * 2 + carry, carry = x / kBase, x %= kBase; if (carry) d.push_back(carry); }
  std::string s; for (size_t i = d.size(); i--;) s += kDigits[d[i]];
  return check(s) + s;
}
inline bool read(const std::string& s, std::vector<bool>& bits) {
  if (s.size() < 2 || s.size() > kMost || s[0] != check(s.substr(1))) return false;
  std::vector<int> d; for (size_t i = 1; i < s.size(); ++i) { int v = digit(s[i]); if (v < 0) return false; d.push_back(v); }      // highest first
  bits.clear();
  for (size_t first = 0; first < d.size();) { int rest = 0; for (size_t i = first; i < d.size(); ++i) { int v = rest * kBase + d[i]; d[i] = v / 2; rest = v % 2; } bits.push_back(rest != 0); while (first < d.size() && !d[first]) ++first; }
  std::reverse(bits.begin(), bits.end()); if (bits.empty() || !bits[0]) return false;
  bits.erase(bits.begin()); return true;
}

inline std::string pack(const look::Look& l) {
  using namespace look; Writer w; const Look u;
  w.put(l.shape, 5); w.put(l.pattern, 5); for (uint32_t c : l.colour) w.put(c, 24);
  for (int i = 0; i < 6; ++i) w.opt((uint32_t)std::lround(std::clamp((l.v[i] - kRange[i][0]) / (kRange[i][1] - kRange[i][0]), 0.f, 1.f) * 255), 8, kUsual[i]);
  w.opt(l.rest, 3, 1); w.opt(l.when, 2, 0); w.opt(l.bushy, 8, 128); w.opt(l.wag, 2, 0); w.opt(l.voice, 2, 0);
  bool ears = l.ear || l.mark || l.bare || l.earSize != 128 || l.earSpread != 128; for (int m : l.earMove) ears |= m != 128;
  w.put(ears, 1);
  if (ears) { w.put(l.ear, 5); w.opt(l.mark, 3, 0); w.put(l.bare, 1); w.opt(l.earSize, 8, 128); w.opt(l.earSpread, 8, 128); for (int m : l.earMove) w.opt(m, 8, 128); }
  w.put(l.collar != 0, 1);
  if (l.collar) {
    w.put(l.collar == kCone ? 1 : l.collar, 4); w.opt(l.bell, 4, 0); w.opt(l.tag, 3, 0); for (int i = 0; i < 3; ++i) w.opt(l.neckColour[i], 24, u.neckColour[i]); for (int m : l.neck) w.opt(m, 8, 128);
    w.opt(l.font, 3, 0); w.opt(l.ink, 3, 0); w.put((uint32_t)l.words.size(), 5); for (char c : l.words) w.put(c == 10 ? 0 : c - 31, 7);
  }
  w.opt(l.weight, 8, 128); w.put(l.beast, 1);
  const bool heard = memcmp(l.sounds, kStandard, sizeof kStandard) != 0; w.put(heard, 1); if (heard) for (int k = 0; k < kKinds; ++k) w.opt(l.sounds[k], 24, kStandard[k]);
  uint32_t e[3]; fineEars(l, e); const bool own = e[0] | e[1] | e[2]; w.put(own, 1); if (own) for (uint32_t c : e) w.put(c, 16);
  w.put(l.collar == kCone, 1);      // versions before 0.9.0 see a plain collar
  return write(w.bits);
}
inline bool unpack(const std::string& s, look::Look& o) {
  using namespace look; Reader r; if (!read(s, r.bits)) return false;
  Look l; l.shape = r.get(5); l.pattern = r.get(5); if (l.shape >= kShapeCount || l.pattern >= kPatterns) return false;
  for (uint32_t& c : l.colour) c = r.get(24);
  for (int i = 0; i < 6; ++i) l.v[i] = kRange[i][0] + (kRange[i][1] - kRange[i][0]) * (int)r.opt(8, kUsual[i]) / 255;
  l.rest = r.opt(3, 1); l.when = r.opt(2, 0); l.bushy = r.opt(8, 128); l.wag = r.opt(2, 0); l.voice = r.opt(2, 0);
  if (r.get(1)) { l.ear = r.get(5); l.mark = r.opt(3, 0); l.bare = r.get(1) != 0; l.earSize = r.opt(8, 128); l.earSpread = r.opt(8, 128); for (int& m : l.earMove) m = r.opt(8, 128); }
  if (r.get(1)) {
    l.collar = r.get(4); l.bell = r.opt(4, 0); l.tag = r.opt(3, 0); for (uint32_t& c : l.neckColour) c = r.opt(24, c); for (int& m : l.neck) m = r.opt(8, 128);
    l.font = r.opt(3, 0); l.ink = r.opt(3, 0); for (int n = r.get(5); n--;) { int c = r.get(7); if (c > 95) return false; l.words += c ? (char)(c + 31) : (char)10; }
    if (!l.collar) return false;
  }
  l.weight = r.opt(8, 128); l.beast = r.get(1) != 0;
  if (r.get(1)) for (int k = 0; k < kKinds; ++k) l.sounds[k] = r.opt(24, kStandard[k]) & known(k);
  if (r.get(1)) { uint32_t e[3]; for (uint32_t& c : e) c = r.get(16); wideEars(e, l); }
  if (l.ear > 15 || l.mark >= kMarks || l.collar >= kCollars || l.words.size() > kWords) return false;
  if (r.get(1) && l.collar) l.collar = kCone;
  return parse(encode(l).c_str(), o);      // the same checks as for every other code
}

}  // namespace pack
