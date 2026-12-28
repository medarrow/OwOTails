#pragma once
// Furs in the player's own colours for the game's races, the tauren first (cata.h does it for the newer worgen). Included after skins.h.
// The game paints the patches of its tauren into their skins: the same fur comes plain, with a pale front and with patches, in several colours. The difference
// between those is the pattern, and what is the same in all colours (hooves, horns, eyes, cloth) stays as it is. All of it is worked out on the player's own
// computer from their own game files: nothing of the game's is in this DLL.
namespace hides {
using skins::Pic; using skins::N;
constexpr int kPatterns = 4;                            // one colour, pale front, patches, three colours: T.hideall in menu.lua. Only ever add at the end
struct Plan { std::vector<std::vector<int>> families; int base; };      // the skins that differ in the pattern only: plain, (pale front,) patches; and whose plain one is painted
inline const Plan& plan(int sex) { static const Plan p[2] = {{{{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {9, 10, 11}}, 2}, {{{0, 1}, {2, 3}, {4, 5}, {6, 7}}, 2}}; return p[sex ? 1 : 0]; }
// Where the game has its pictures, from its own table (CharSections)
struct Paths { std::map<int, std::string> skin, extra, pelvis, torso; std::map<std::pair<int, int>, std::string> low, up; std::string hair, scalpLow, scalpUp; };      // by colour, or by face and colour
typedef std::string (*Reader)(const std::string& path);
struct Files { std::string skin, extra, low, up, pelvis, torso, hair, scalpLow, scalpUp; };
inline Files files(const skins::Skin& s, int sex, int face) {      // short: see skins::files. "s3" for skins::tidy
  uint64_t h = 14695981039346656037ull; auto add = [&](uint32_t v) { for (int i = 0; i < 4; ++i) h = (h ^ (v >> 8 * i & 255)) * 1099511628211ull; }; add(s.pattern); for (uint32_t c : s.colour) add(c & 0xFFFFFF);
  char b[48]; snprintf(b, sizeof b, "s3t%c%016llX_%02d", sex ? 'f' : 'm', (unsigned long long)h, face); std::string n = b; char m[24]; snprintf(m, sizeof m, "s3t_%06X", s.colour[skins::kMane] & 0xFFFFFF); std::string c = m;
  return {n + "s.blp", n + "x.blp", n + "l.blp", n + "u.blp", n + "p.blp", n + "t.blp", c + "h.blp", c + "l.blp", c + "u.blp"};
}
struct Source { int sex = -1, face = -1; Pic body, extra; std::vector<float> hair, tuft, keep, front, patches; };
// Body, face and underwear of one of the game's skins in one picture, in the places the client puts them
inline bool dressed(Reader read, const Paths& p, int colour, int face, Pic& out) {
  auto put = [&](const std::string& path, int x0, int y0, int w, int h) { Pic q; if (!skins::readPic(read(path), q) || q.w != w || q.h != h) return false; for (int y = 0; y < h; ++y) memcpy(&out.px[((y0 + y) * N + x0) * 3], &q.px[y * w * 3], w * 3); return true; };
  auto of = [](const std::map<int, std::string>& m, int k) { auto i = m.find(k); return i == m.end() ? std::string() : i->second; }; auto low = p.low.find({face, colour}), up = p.up.find({face, colour});
  if (!skins::readPic(read(of(p.skin, colour)), out) || out.w != N || out.h != N || low == p.low.end() || up == p.up.end() || !put(low->second, 0, 192, 128, 64) || !put(up->second, 0, 160, 128, 32)) return false;
  if (std::string t = of(p.pelvis, colour); !t.empty()) put(t, 128, 96, 128, 64);
  if (std::string t = of(p.torso, colour); !t.empty()) put(t, 128, 0, 128, 64);
  return true;
}
inline float soft(float v, float a, float b) { float t = std::clamp((v - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
inline bool open(Reader read, const Paths& p, int sex, int face, Source& s) {
  s.sex = -1; const Plan& how = plan(sex); const int n = N * N, kinds = (int)how.families[0].size(); std::vector<std::vector<Pic>> f; std::vector<std::vector<std::vector<float>>> lum;
  for (const auto& fam : how.families) { f.emplace_back(); lum.emplace_back(); for (int c : fam) { Pic q; if (!dressed(read, p, c, face, q)) return false; std::vector<float> l(n); for (int i = 0; i < n; ++i) l[i] = std::log(q.px[i * 3] * .3f + q.px[i * 3 + 1] * .59f + q.px[i * 3 + 2] * .11f + 10); f.back().push_back(std::move(q)); lum.back().push_back(std::move(l)); } }
  std::vector<std::vector<float>> mask;
  for (int v = 1; v < kinds; ++v) {
    std::vector<std::vector<float>> d; for (auto& l : lum) {
      std::vector<float> x(n); for (int i = 0; i < n; ++i) x[i] = l[v][i] - l[0][i]; std::vector<float> t = x; auto at = [&](double q) { auto k = t.begin() + (size_t)(q * (n - 1)); std::nth_element(t.begin(), k, t.end()); return *k; };
      const float a = at(.03), w = std::max(.25f, at(.97) - a); for (float& q : x) q = std::clamp((q - a) / w, 0.f, 1.f); d.push_back(std::move(x));
    }
    std::vector<float> m(n); for (int i = 0; i < n; ++i) { float q[4]; for (int k = 0; k < 4; ++k) q[k] = d[k][i]; std::sort(q, q + 4); m[i] = (q[1] + q[2]) / 2; }      // the middle of the four
    m = skins::blur(m, N, N, .6); for (float& q : m) q = soft(q, .28f, .62f); mask.push_back(std::move(m));
  }
  const Pic &one = f[0][0], &two = f[how.base][0]; s.keep.resize(n);      // the same hue in two colours: not fur
  for (int i = 0; i < n; ++i) { float a = 24, b = 24, d = 0; for (int k = 0; k < 3; ++k) a += one.px[i * 3 + k], b += two.px[i * 3 + k]; for (int k = 0; k < 3; ++k) d += std::fabs((one.px[i * 3 + k] + 8) / a - (two.px[i * 3 + k] + 8) / b); s.keep[i] = std::clamp(d * 4, 0.f, 1.f); }
  s.keep = skins::blur(s.keep, N, N, .8); for (float& k : s.keep) k = 1 - soft(k, .10f, .35f);
  std::vector<float> off(n); for (int i = 0; i < n * 3; ++i) for (const auto& q : f) off[i / 3] = std::max(off[i / 3], (float)std::abs(q[0].px[i] - two.px[i]));      // near black the hue is noise, but the horns are the same in every colour
  off = skins::blur(off, N, N, 1.2); for (int i = 0; i < n; ++i) s.keep[i] = std::max(s.keep[i], 1 - soft(off[i], 4, 11));
  s.patches = mask.back(); s.front = mask.front(); s.body = two; s.hair = skins::split(two).hair;
  auto x = p.extra.find(how.families[how.base][0]); if (x == p.extra.end() || !skins::readPic(read(x->second), s.extra)) return false;
  s.tuft = skins::split(s.extra).hair; s.sex = sex; s.face = face; return true;
}
inline Pic body(const Source& s, const skins::Skin& skin) {
  Pic out = s.body; const bool two = s.front != s.patches; for (int i = 0; i < N * N; ++i) {
    const double front = s.front[i] * 15, patch = s.patches[i] * 15, map[4] = {skin.pattern == 1 || skin.pattern == 3 ? front : skin.pattern == 2 ? patch : 0, skin.pattern == 3 && two ? patch * (1 - s.front[i]) : 0, 0, 0};
    skins::tint(map, s.hair[i], s.keep[i], skin, &out.px[i * 3]);
  }
  return out;
}
inline Pic mane(const Pic& p, const std::vector<float>& hair, uint32_t colour) { Pic q = p; double c[3]; skins::rgb(colour, c); for (int i = 0; i < p.w * p.h; ++i) skins::shade(c, hair[i], &q.px[i * 3], 0); return q; }
inline bool make(Reader read, const Paths& p, const std::string& to, const skins::Skin& skin, int sex, int face) {
  const Files f = hides::files(skin, sex, face); auto there = [&](const std::string& n) { return skins::exists(to + n); };
  auto hair = [&](const std::string& from, const std::string& name) { Pic q; if (from.empty() || there(name)) return true; if (!skins::readPic(read(from), q)) return false; q = mane(q, skins::split(q).hair, skin.colour[skins::kMane]); return skins::write(to + name, skins::packPalette(q.px, q.w, q.h, q.alpha)); };
  hair(p.hair, f.hair); hair(p.scalpLow, f.scalpLow); hair(p.scalpUp, f.scalpUp);      // some name pictures the game doesn't have: then there is none
  if (there(f.skin) && there(f.extra) && there(f.low) && there(f.up) && there(f.pelvis) && there(f.torso)) return true;
  static thread_local Source src; if ((src.sex != sex || src.face != face) && !open(read, p, sex, face, src)) return false;
  const Pic a = body(src, skin), x = mane(src.extra, src.tuft, skin.colour[skins::kMane]);
  auto cut = [&](int x0, int y0, int w, int h) { std::vector<uint8_t> q((size_t)w * h * 3); for (int y = 0; y < h; ++y) memcpy(&q[y * w * 3], &a.px[((y0 + y) * N + x0) * 3], w * 3); return skins::packPalette(q, w, h); };
  return skins::write(to + f.skin, cut(0, 0, N, N)) && skins::write(to + f.low, cut(0, 192, 128, 64)) && skins::write(to + f.up, cut(0, 160, 128, 32)) && skins::write(to + f.pelvis, cut(128, 96, 128, 64)) && skins::write(to + f.torso, cut(128, 0, 128, 64)) && skins::write(to + f.extra, skins::packPalette(x.px, x.w, x.h, x.alpha));
}
}  // namespace hides
