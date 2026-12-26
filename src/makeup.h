// Paint on the worgen's face: nose, eyeshadow, eyeliner, brows, lips, cheeks and markings. Included by skins.h, inside its namespace.
// The shapes are points on the game's flat picture of the face (x 0 to 128, y 160 to 256 of the body picture), one set for each body, so they can be drawn at any size:
// once on that small picture, and once for the sharp head of bighead.h.
struct Pt { double x, y; };
constexpr int kPaints = 7; enum { kNose, kShadow, kLiner, kBrow, kLips, kCheeks, kMarks };
constexpr int kPaintKinds[kPaints] = {1, 3, 1, 4, 1, 3, 2};      // nose; soft, winged, smoky; liner; thin, thick, stern, spots; lips; blush, freckles, hearts; whisker dots, cheetah lines: T.paints in menu.lua. Only ever add at the end
struct Paint { int kind = 0; uint32_t colour = 0; int strength = 63; };      // strength: how much of it covers, 0 to 63

struct Canvas { int w, h; double sx, sy, y0; };          // sx, sy: pixels for one of the game's; y0: where it begins
constexpr int kBig = 512; inline Canvas bigCanvas() { return {kBig, kBig, kBig / 128., kBig / 96., 160}; }

struct Face {
  std::vector<Pt> nose, top, low, wing, brow, shade, lips, lips2, dots, tear; double eye[4], blush[4], heart[2]; std::vector<Pt> snout;      // snout: where the old face's colours must go on other furs
};
inline const Face& faceOf(int sex) {
  static const Face him = {{{-2, 180}, {4, 181}, {13, 189}, {21, 195}, {20, 199}, {11, 198}, {6, 201}, {-2, 201}}, {{57, 193}, {61, 189.5}, {67, 188.5}, {74, 190}, {82, 191.5}}, {{59, 197}, {66, 199.5}, {74, 198}}, {{72, 193}, {80, 191.5}, {91, 185.5}},
    {{56, 184}, {62, 180}, {70, 177.5}, {79, 178.5}, {87, 182}}, {{54, 194}, {56, 188}, {62, 184}, {70, 183}, {80, 185}, {90, 189}, {76, 193}, {66, 191}, {59, 192}}, {{-2, 215}, {14, 217}, {26, 212}, {36, 207.5}, {45, 207.5}, {54, 214}, {62, 224}}, {{-2, 239}, {15, 243}, {30, 239}, {44, 234.5}, {60, 233}},
    {{8, 205}, {15, 203}, {22, 206}, {11, 210}, {18, 210}, {27, 204}}, {{58, 197}, {53, 199}, {46, 201.5}, {38, 203}, {30, 206}}, {66.4, 194.4, 6.6, 3.4}, {64, 207, 10, 4.6}, {70, 208}, {{-2, 176}, {40, 176}, {48, 186}, {48, 205}, {30, 208}, {12, 215}, {-2, 214}}};
  static const Face her = {{{-2, 202}, {4, 202}, {10, 204}, {13.5, 208}, {11, 212}, {6, 214.5}, {-2, 214.5}}, {{50, 196}, {53, 191.6}, {59, 190}, {66, 191.5}, {72, 193.5}}, {{52, 200}, {58, 201.5}, {66, 199}}, {{66, 194}, {72, 193}, {81, 187.5}},
    {{47, 185.5}, {52, 182}, {59, 180}, {67, 181.3}, {74, 186}}, {{48, 195}, {50, 188.5}, {57, 184.5}, {66, 185}, {75, 188}, {81, 191}, {71, 193.5}, {64, 191.5}, {55, 191.5}}, {{-2, 229.5}, {14, 232.5}, {26, 230}, {34, 226.5}, {45, 226.5}, {55, 236}}, {{-2, 236}, {16, 237}, {34, 238}, {54, 238}},
    {{7, 217}, {14, 215}, {21, 218}, {10, 222}, {17, 222}, {26, 216}}, {{51, 199}, {45, 203}, {40, 210}, {37, 219}}, {58.1, 195.8, 6.4, 3.4}, {58, 212, 11, 5.5}, {58, 211}, {{-2, 198}, {34, 196.5}, {44, 193}, {47, 204}, {42, 224}, {24, 228}, {-2, 227}}};
  return sex ? her : him;
}
inline std::vector<Pt> curve(const std::vector<Pt>& p, bool closed = false) {      // a smooth line through the points
  std::vector<Pt> o; const int n = (int)p.size(); auto at_ = [&](int i) { return closed ? p[(i + n) % n] : i < 0 ? Pt{2 * p[0].x - p[1].x, 2 * p[0].y - p[1].y} : i >= n ? Pt{2 * p[n - 1].x - p[n - 2].x, 2 * p[n - 1].y - p[n - 2].y} : p[i]; };
  for (int i = 0; i < (closed ? n : n - 1); ++i) for (int k = 0; k < 8; ++k) {
    const Pt a = at_(i - 1), b = at_(i), c = at_(i + 1), d = at_(i + 2); const double t = k / 8.; auto f = [t](double a, double b, double c, double d) { return .5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t); };
    o.push_back({f(a.x, b.x, c.x, d.x), f(a.y, b.y, c.y, d.y)});
  }
  if (!closed) o.push_back(p.back()); return o;
}
// How much of a point is covered, from 0 to 1. soft: how wide the edge is, in the game's pixels
struct Shape {
  std::vector<Pt> line; std::vector<double> wide; bool closed = false; double soft = 1, strong = 1, lo[2] = {1e9, 1e9}, hi[2] = {-1e9, -1e9};
  void box(double more) { for (const Pt& q : line) lo[0] = std::min(lo[0], q.x - more), lo[1] = std::min(lo[1], q.y - more), hi[0] = std::max(hi[0], q.x + more), hi[1] = std::max(hi[1], q.y + more); }
  double cover(double x, double y, double least) const {
    const double s = std::max(soft, least); if (x < lo[0] - s || x > hi[0] + s || y < lo[1] - s || y > hi[1] + s) return 0;
    double best = -1e9; bool in = false; const size_t n = line.size();
    for (size_t i = 0; i + (closed ? 0 : 1) < n || (n == 1 && !i); ++i) {
      const Pt a = line[i], b = line[n == 1 ? 0 : (i + 1) % n]; const double vx = b.x - a.x, vy = b.y - a.y, l = vx * vx + vy * vy, t = l > 0 ? std::clamp(((x - a.x) * vx + (y - a.y) * vy) / l, 0., 1.) : 0, d = std::hypot(x - a.x - t * vx, y - a.y - t * vy);
      if (closed) { best = std::max(best, -d); if ((a.y > y) != (b.y > y) && x < a.x + (y - a.y) / (b.y - a.y) * (b.x - a.x)) in = !in; }
      else best = std::max(best, (wide[i] + (wide[n == 1 ? 0 : i + 1] - wide[i]) * t) / 2 - d);
    }
    if (closed && in) best = -best;
    const double v = std::clamp(best / s + .5, 0., 1.); return v * v * (3 - 2 * v) * strong;
  }
};
inline Shape stroke(const std::vector<Pt>& p, double w0, double mid, double w1, double soft, double strong = 1) { Shape s; s.line = curve(p); const size_t n = s.line.size() - 1; for (size_t i = 0; i <= n; ++i) { double t = (double)i / n; s.wide.push_back(t < .5 ? w0 + (mid - w0) * 2 * t : mid + (w1 - mid) * (2 * t - 1)); } s.soft = soft; s.strong = strong; s.box(std::max({w0, mid, w1}) / 2); return s; }
inline Shape area(const std::vector<Pt>& p, double soft, double strong = 1) { Shape s; s.line = curve(p, true); s.closed = true; s.soft = soft; s.strong = strong; s.box(0); return s; }
inline Shape dot(double x, double y, double r, double soft, double strong = 1) { Shape s; s.line = {{x, y}}; s.wide = {2 * r}; s.soft = soft; s.strong = strong; s.box(r); return s; }
inline Shape oval(double x, double y, double a, double b, double soft, double strong = 1) { std::vector<Pt> p; for (int i = 0; i < 10; ++i) p.push_back({x + a * std::cos(i * .628319), y + b * std::sin(i * .628319)}); return area(p, soft, strong); }
inline std::vector<Shape> shapes(int sex, int what, int kind) {
  const Face& f = faceOf(sex); const double *b = f.blush; std::vector<Shape> o;
  if (what == kNose) o = {area(f.nose, 1.2)};
  if (what == kShadow) { if (kind == 1) o = {area(f.shade, 4.2, .8)}; else if (kind == 2) o = {area(f.shade, 2, .92), stroke(f.wing, 4, 2.6, 1, 1.2)}; else o = {area(f.shade, 4), stroke(f.low, 5, 5, 5, 3.6, .9)}; }
  if (what == kLiner) o = {stroke(f.top, 1.2, 1.5, 1.8, .7), stroke(f.wing, 2, 1.3, .5, .7), stroke(f.low, 1, 1.1, 1, .7, .8)};
  if (what == kBrow) {
    if (kind == 1) o = {stroke(f.brow, 1.4, 1.8, .7, .8)}; else if (kind == 2) o = {stroke(f.brow, 3.4, 4.2, 1.4, 1.3)}; else if (kind == 4) o = {oval(f.brow[1].x + 1, f.brow[1].y + 1, 4.6, 3, 1.4)};
    else { std::vector<Pt> p = f.brow; for (size_t i = 1; i < p.size(); ++i) p[i].y += 2.5 - (i - 1) * 1.6; p[0].x -= 1; p[0].y += 2; o = {stroke(p, 4.2, 2.8, .9, 1.1)}; }
  }
  if (what == kLips) o = {stroke(f.lips, 3.2, 3.2, 3, 1.4), stroke(f.lips2, 3.2, 3.2, 3, 1.4)};
  if (what == kCheeks) {
    if (kind == 1) o = {oval(b[0], b[1], b[2] * .8, b[3] * .8, 7.5, .8)};
    else if (kind == 2) { static const double at_[][3] = {{-13, -3, .9}, {-9, 1, .8}, {-6, -4, .75}, {-3, 0, .95}, {1, -3, .8}, {4, 2, .9}, {7, -2, .75}, {-11, 5, .7}, {0, 5, .8}, {-6, 4, .6}, {9, 3, .6}}; for (auto& d : at_) o.push_back(dot(b[0] + d[0], b[1] - 2 + d[1], d[2], .7, .9)); }
    else { std::vector<Pt> p; for (int i = 0; i < 24; ++i) { double t = i * .261799, x = std::pow(std::sin(t), 3), y = -(13 * std::cos(t) - 5 * std::cos(2 * t) - 2 * std::cos(3 * t) - std::cos(4 * t)) / 16; p.push_back({f.heart[0] + 4.4 * x, f.heart[1] + 4.0 * y}); } o = {area(p, .8)}; }
  }
  if (what == kMarks) { if (kind == 1) for (const Pt& p : f.dots) o.push_back(dot(p.x, p.y, 1.1, .7)); else o = {stroke(f.tear, 2.2, 2.6, .8, 1.1)}; }
  return o;
}
// px: the picture the canvas describes. The colour keeps the light and dark of the fur under it.
inline void makeup(uint8_t* px, const Canvas& c, int sex, const Paint* paint) {
  bool any = false; for (int i = 0; i < kPaints; ++i) any |= paint[i].kind > 0; if (!any) return;
  const int y1 = std::max(0, (int)((160 - c.y0) * c.sy)), y2 = std::min(c.h, (int)((256 - c.y0) * c.sy)), W = std::min(c.w, (int)(128 * c.sx)), H = y2 - y1; std::vector<float> l(W * H);
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const uint8_t* q = px + ((y1 + y) * c.w + x) * 3; l[y * W + x] = q[0] * .3f + q[1] * .59f + q[2] * .11f; }
  auto flat = blur(l, W, H, 3 * c.sx); const double least = 1.3 / c.sx; const double* e = faceOf(sex).eye;
  for (int k : {kMarks, kCheeks, kLips, kNose, kShadow, kLiner, kBrow}) {
    if (paint[k].kind <= 0) continue;
    const auto parts = shapes(sex, k, paint[k].kind); const double colour[3] = {(double)(paint[k].colour >> 16 & 255), (double)(paint[k].colour >> 8 & 255), (double)(paint[k].colour & 255)};
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      const double u = (x + .5) / c.sx, v = (y1 + y + .5) / c.sy + c.y0; double a = 0; for (const Shape& s : parts) a = std::max(a, s.cover(u, v, least)); if (a <= 0) continue;
      a *= paint[k].strength / 63.; if (k != kNose) a *= std::clamp((std::hypot((u - e[0]) / (e[2] - 1), (v - e[1]) / (e[3] - .9)) - 1) * 3 + .5, 0., 1.);      // not into the eye
      const double g = std::clamp(.62 + .38 * (l[y * W + x] + 8) / (flat[y * W + x] + 8), .35, 1.3); uint8_t* q = px + ((y1 + y) * c.w + x) * 3;
      for (int j = 0; j < 3; ++j) q[j] = (uint8_t)std::clamp(q[j] + (std::min(255., colour[j] * g) - q[j]) * a + .5, 0., 255.);
    }
  }
}

// ---- the worgen's own ears, which lie on the same picture. His are one strip, the back above and the inside below; hers a strip for the back and the inside at the
// right, where the head goes on into the ear: there the colour fades in.
constexpr int kEarKinds = 6;                            // like the fur, plain, tips, edges, bars, spots: T.wearfurs in menu.lua
struct EarFur { int kind = 0; uint32_t colour[3] = {}; };      // outside, inside, markings
struct EarPatch { std::vector<Pt> outline, inside, rim; Pt base, tip; double fade; std::vector<Pt> spots; };      // base, tip: which way it grows; fade: how much of it, from 0 to 1, belongs to the head as well
inline const std::vector<EarPatch>& earsOnFace(int sex) {
  static const std::vector<EarPatch> him = {{{{-3, 158}, {49, 158}, {49, 180.5}, {38, 180.5}, {17, 175}, {-3, 170}}, {{-3, 168}, {8, 168}, {16, 167.2}, {30, 167.8}, {38, 171}, {44, 177}, {46, 184}, {17, 184}, {-3, 172}}, {{-2, 167.6}, {8, 167.6}, {16, 166.6}, {30, 167}, {38, 170}, {45, 177}}, {48, 170}, {1.5, 167.5}, 0,
    {{12, 164.5}, {20, 163.4}, {27, 165}, {33, 162.2}, {39, 166}, {44, 162.5}, {45, 169.5}}}};
  static const std::vector<EarPatch> her = {{{{-3, 158}, {47.6, 158}, {46, 173.6}, {41, 174.6}, {36, 175.5}, {-3, 172}}, {{-3, 168.6}, {14, 168}, {28, 168.6}, {37, 172}, {42, 178}, {43, 186}, {-3, 186}}, {{-2, 167.8}, {14, 167}, {28, 167.5}, {38, 171}, {43, 178}}, {48, 168}, {2, 167}, 0,
      {{14, 164.6}, {21, 162.6}, {27, 165.2}, {33, 162.2}, {39, 166.4}, {44, 162.6}, {45, 171}}},
    {{{94, 193}, {100, 188.6}, {113, 187.2}, {124, 181}, {131, 178}, {131, 197}, {123.5, 211}, {117, 216}, {103, 216}, {96, 208}, {93, 200}}, {{101, 205.6}, {106, 200.8}, {114.5, 194}, {121, 188}, {126.6, 182.5}, {126, 192}, {120, 202}, {111, 209.4}, {103, 208}}, {{98, 190.5}, {113, 188.2}, {124, 182}, {127.4, 180.4}, {127, 194}, {122, 209.5}, {116, 214}}, {98, 204}, {127, 182}, .26,
      {{109, 192}, {115, 190.2}, {120.4, 186.4}, {125, 203}, {121, 208.4}}}};
  return sex ? her : him;
}
inline Shape polygon(const std::vector<Pt>& p, double soft) { Shape s; s.line = p; s.closed = true; s.soft = soft; s.box(0); return s; }
// What an ear looks like at a point of the face: how much of it is ear, inside and markings. hair: -1 to 1, edges follow it.
inline bool earAt(const EarPatch& e, const Shape& out, const Shape& in, const Shape& rim, const std::vector<Shape>& spots, int kind, double x, double y, double least, double hair, double* v) {
  double a = out.cover(x, y, least); if (a <= 0) return false;
  const double dx = e.tip.x - e.base.x, dy = e.tip.y - e.base.y, along = ((x - e.base.x) * dx + (y - e.base.y) * dy) / (dx * dx + dy * dy); if (e.fade > 0) { const double k = std::clamp((along + .10 + hair * .05) / e.fade, 0., 1.); a *= k * k * (3 - 2 * k); }
  auto step = [](double t) { t = std::clamp(t, 0., 1.); return t * t * (3 - 2 * t); }; const double inside = in.cover(x, y, least); double m = 0;
  if (kind == 2) m = step((along - .56 + hair * .07) / .10 + .5);
  if (kind == 3) m = std::clamp(rim.cover(x, y, least) + hair * .12, 0., 1.);
  if (kind == 4) m = step((std::sin((along + .02 * hair) * 25) - .15) / .5 + .5) * (1 - inside);
  if (kind == 5) { for (const Shape& s : spots) m = std::max(m, s.cover(x + hair * .25, y, least)); m *= 1 - inside; }
  v[0] = a; v[1] = inside; v[2] = m; return a > 0;
}
