// Furs whose colours run into each other: the patterns "Gilnean". Included by skins.h, inside its namespace.
// Two layers that never mix, both made on the player's computer from their own files (nothing of the game's is in this DLL):
// the detail, hairs and folds and painted shadow, which is the same whatever the colours; and the pattern, a ramp from dark over the main colour to pale.
// What all the faces share is detail, what one has of its own is its marking; on the body, which comes in one drawing, broad is pattern and fine is detail.
struct Ramp { std::vector<float> at, light, tiny; bool ok() const { return !at.empty(); } };      // at: 0 darkest to 1 palest; light: 1 is as it is; tiny: freckles and fine stripes, -1 dark to 1 pale
constexpr int kLayouts = 3; constexpr int kFurs[2][kLayouts][4] = {{{0, 1, 3, 4}, {0, 1, 3, 4}, {0, 1, 3, 4}}, {{0, 2, 3, 6}, {4, 8, -1, -1}, {1, -1, -1, -1}}};      // furs of the game that are drawn alike; his all are
inline double smooth(double x) { x = std::clamp(x, 0., 1.); return x * x * (3 - 2 * x); }
inline float middle(std::vector<float> v, double part = .5) { if (v.empty()) return 0; auto k = v.begin() + (size_t)(part * (v.size() - 1)); std::nth_element(v.begin(), k, v.end()); return *k; }
inline std::vector<float> bright(const Pic& p) { const int n = p.w * p.h; std::vector<float> l(n); for (int i = 0; i < n; ++i) l[i] = std::log(p.px[i * 3] * .3f + p.px[i * 3 + 1] * .59f + p.px[i * 3 + 2] * .11f + 8); return l; }
inline std::vector<float> faceOnly(const std::vector<float>& l, int S) { const int W = 128 * S, H = 96 * S; std::vector<float> f(W * H); for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) f[y * W + x] = l[(160 * S + y) * 2 * W + x]; return f; }
// S: 2 for the folder "large", the same at 512 x 512: markings and freckles of the face are sharper
inline Ramp ramp(const std::string& d, int sex, int face, int layout, int S = 1) {
  const int M = N * S, W = 128 * S, H = 96 * S;
  Ramp r; Pic grey, p; if (!dressed(d, 0, face, grey, S)) return r;
  const int n = M * M, F = W * H; auto isFace = [=](int i) { return i % M < W && i / M >= 160 * S; }; auto inFace = [=](int i) { return (i / M - 160 * S) * W + i % M; };
  const auto keep = split(grey).keep; std::vector<char> fur(n); for (int i = 0; i < n; ++i) fur[i] = keep[i] < .1f;
  std::vector<float> l(n); int seen = 0; auto add = [&](int f) { if (f < 0 || !dressed(d, f, face, p, S)) return; auto b = bright(p); std::vector<float> v; for (int i = 0; i < n; ++i) if (fur[i]) v.push_back(b[i]); const float m = middle(v); for (int i = 0; i < n; ++i) l[i] += b[i] - m; ++seen; };
  for (int f : kFurs[sex][layout]) add(f); if (!seen) add(0); for (float& v : l) v /= seen;
  // the faces, all in the same fur
  static thread_local std::string ofs[2]; static thread_local std::vector<float> shareds[2]; std::string& of = ofs[S - 1]; std::vector<float>& shared = shareds[S - 1]; if (of != d) {
    std::vector<std::vector<float>> all; for (int f = 0; f < 40; ++f) { Pic low, up; char m[24]; auto get = [&](const char* how, Pic& q, int h) { snprintf(m, sizeof m, how, f); return readBlp(d + m, q) && q.w == W && q.h == h * S; }; if (!get("low%02d_00.blp", low, 64) || !get("up%02d_00.blp", up, 32)) continue;
      std::vector<float> b(F); for (int i = 0; i < F; ++i) { const uint8_t* q = i < W * 32 * S ? &up.px[i * 3] : &low.px[(i - W * 32 * S) * 3]; b[i] = std::log(q[0] * .3f + q[1] * .59f + q[2] * .11f + 8); } all.push_back(std::move(b)); }
    shared.assign(F, 0); std::vector<float> v; for (int i = 0; i < F; ++i) { v.clear(); for (auto& b : all) v.push_back(b[i]); std::sort(v.begin(), v.end()); if (!v.empty()) shared[i] = (v[(v.size() - 1) / 2] + v[v.size() / 2]) / 2; } of = d;
  }
  const auto mine = faceOnly(bright(grey), S); std::vector<float> own(F), mark(F), plain = l; for (int i = 0; i < F; ++i) own[i] = mine[i] - shared[i], mark[i] = own[i] > 0 ? std::max(0.f, own[i] - .04f) : std::min(0.f, own[i] + .04f);
  for (int i = 0; i < n; ++i) if (isFace(i)) plain[i] -= own[inFace(i)];
  const auto wide = blur(own, W, H, 2.6 * S), markSoft = blur(mark, W, H, .5 * S), faceBroad = blur(faceOnly(plain, S), W, H, 2.2 * S); auto broad = blur(l, M, M, 2.2 * S), with = broad;
  r.tiny.assign(n, 0); for (int i = 0; i < n; ++i) if (isFace(i)) { const int k = inFace(i); broad[i] = faceBroad[k]; with[i] = faceBroad[k] + markSoft[k]; const float f = own[k] - wide[k]; r.tiny[i] = std::clamp((std::fabs(f) - .07f) / .22f, 0.f, 1.f) * (f < 0 ? -.65f : .65f); }      // .65: at full strength freckles are bolder than the game's
  std::vector<float> v; for (int i = 0; i < n; ++i) if (fur[i]) v.push_back(with[i]); const float a = middle(v, .03), w = std::max(.05f, middle(v, .98) - a);
  std::vector<float> u(n); r.at.resize(n); r.light.resize(n); for (int i = 0; i < n; ++i) r.at[i] = std::clamp((with[i] - a) / w, 0.f, 1.f), u[i] = std::clamp((broad[i] - a) / w, 0.f, 1.f);
  // what is usual for a place on the ramp isn't detail; a third of it is given back, or the body looks flat
  for (int part = 0; part < 2; ++part) {
    constexpr int kSteps = 17; std::vector<float> at[kSteps], all; for (int i = 0; i < n; ++i) if (fur[i] && isFace(i) == (part == 1)) { all.push_back(plain[i]); for (int k = std::max(0, (int)std::ceil((u[i] - .06f) * 16)); k < kSteps && k <= (u[i] + .06f) * 16; ++k) at[k].push_back(plain[i]); }
    std::vector<std::pair<float, float>> line; for (int k = 0; k < kSteps; ++k) if (at[k].size() > size_t(20 * S * S)) line.push_back({k / 16.f, middle(at[k])}); const float mid = middle(all); if (line.empty()) line.push_back({0.f, mid});
    for (int i = 0; i < n; ++i) if (isFace(i) == (part == 1)) { size_t k = 0; while (k + 1 < line.size() && line[k + 1].first < u[i]) ++k; float f = line[k].second; if (k + 1 < line.size() && u[i] > line[k].first) f += (line[k + 1].second - f) * std::min(1.f, (u[i] - line[k].first) / (line[k + 1].first - line[k].first)); r.light[i] = std::exp(plain[i] - f + .35f * (f - mid)); }
  }
  return r;
}
// Colours are mixed in Oklab (Björn Ottosson's), where the middle between two colours stays clean
inline Lab toLab(const double* c) { double l[3]; for (int i = 0; i < 3; ++i) l[i] = std::pow(c[i] / 255, 2.2); return {{std::cbrt(.4122214708 * l[0] + .5363325363 * l[1] + .0514459929 * l[2]), std::cbrt(.2119034982 * l[0] + .6806995451 * l[1] + .1073969566 * l[2]), std::cbrt(.0883024619 * l[0] + .2817188376 * l[1] + .6299787005 * l[2])}}; }      // mixing is linear, so the last step to L, a, b can stay out
inline void fromLab(const double* q, double* c) {
  const double a = q[0] * q[0] * q[0], b = q[1] * q[1] * q[1], d = q[2] * q[2] * q[2], l[3] = {4.0767416621 * a - 3.3077115913 * b + .2309699292 * d, -1.2684380046 * a + 2.6097574011 * b - .3413193965 * d, -.0041960863 * a - .7034186147 * b + 1.7076147010 * d};
  for (int i = 0; i < 3; ++i) c[i] = 255 * std::pow(std::clamp(l[i], 0., 1.), 1 / 2.2);
}
struct Blend {      // the ramp in somebody's colours. edge: 0 sharp to 63 one long gradient; reach: how far the pale colour goes
  Lab c[3]; double width, pale, dark, edge;
  explicit Blend(const Skin& s) { static const int which[3] = {kFur, kBelly, kMark}; for (int i = 0; i < 3; ++i) { double q[3]; rgb(s.colour[which[i]], q); c[i] = toLab(q); } edge = (s.colour[kAccent] >> 18 & 63) / 63.; const double reach = (s.colour[kAccent] >> 10 & 63) / 63.; width = .06 + .80 * edge; pale = .95 - .70 * reach; dark = std::min(.16, pale - .15); }
  void at(double t, double light, double tiny, double hair, double keep, uint8_t* out) const {
    t += hair * (1 - edge) * .10; double p = smooth((t - pale) / width + .5), k = (1 - smooth((t - dark) / width + .5)) * (1 - p), f = 1 - p - k;
    if (tiny < 0) { f = f * (1 + tiny) - tiny * .55; k = k * (1 + tiny) - tiny * .45; p *= 1 + tiny; } else { f *= 1 - tiny; k *= 1 - tiny; p = p * (1 - tiny) + tiny; }
    double q[3], x[3]; for (int i = 0; i < 3; ++i) q[i] = c[0].v[i] * f + c[1].v[i] * p + c[2].v[i] * k; fromLab(q, x);
    const double v = std::max({x[0], x[1], x[2]}) / 255, less = 1 - .14 * v * v * v; for (int i = 0; i < 3; ++i) { double y = x[i] * less; y = light < 1 ? y * light : y + (255 - y) * std::tanh((light - 1) * (y + 14) / (256 - y)); out[i] = (uint8_t)std::clamp(y * (1 - keep) + out[i] * keep + .5, 0., 255.); }
  }
};
