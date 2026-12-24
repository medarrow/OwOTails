// Offline tests: the tail physics in made-up situations, and body.h on player models (paths as arguments).
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include "../src/body.h"
#include "../src/look.h"
#include "../src/tailsim.h"
using namespace tail;
int fails = 0;
void check(bool ok, const char* what, double got) { printf("%s %-58s %.3f\n", ok ? "ok  " : "FAIL", what, got); fails += !ok; }

// The tail's rest shape (make_tail.py): out from the hips, down, tip curling up. Facing +x, turned by yaw.
Input pose(V3 at, double yaw, bool legs = true) {
  static const double S[] = {0, .12, .35, .6, .8, 1}, A[] = {25, 48, 66, 48, 8, -38};
  Input in; V3 p{-.06, 0, 1.1};
  auto place = [&](V3 q) { return at + V3{q.x * cos(yaw) - q.y * sin(yaw), q.x * sin(yaw) + q.y * cos(yaw), q.z}; };
  for (int i = 0; i < kPts; ++i) {
    in.pose[i] = place(p); double s = (i + .5) / kSeg; int k = 0; while (k < 4 && S[k + 1] < s) ++k;
    double a = (A[k] + (A[k + 1] - A[k]) * (s - S[k]) / (S[k + 1] - S[k])) * 3.14159 / 180;
    p = p + V3{-cos(a), 0, -sin(a)} * .087;
  }
  if (legs) for (int s = -1; s <= 1; s += 2) in.cap[in.caps++] = {place({0, s * .1, 1.0}), place({0, s * .1, .1}), .08};
  in.ground = true; in.groundZ = at.z; return in;
}
const V3 kBase{-9000, 120, 60};
double tipBack(const State& s, const Input& in, double yaw) { V3 d = s.x[kSeg] - in.pose[kSeg]; return -(d.x * cos(yaw) + d.y * sin(yaw)); }
double off(const State& s, const Input& in) { return len(s.x[kSeg] - in.pose[kSeg]); }

int main(int argc, char** argv) {
  Tuning t;
  double runLag[3]; int fi = 0;
  for (double fps : {20., 60., 200.}) {
    printf("-- %.0f fps\n", fps); double dt = 1 / fps; State s; Input in; double x = 0;
    for (int i = 0; i < 2 * fps; ++i) step(s, in = pose(kBase, 0), dt, t);
    check(off(s, in) < .02, "standing still: tip stays on its pose", off(s, in));
    for (int i = 0; i < 3 * fps; ++i) x += 7 * dt, step(s, in = pose(kBase + V3{x, 0, 0}, 0), dt, t);
    runLag[fi++] = off(s, in); check(runLag[fi - 1] > .18 && runLag[fi - 1] < .8, "running: tip moved from its pose", runLag[fi - 1]);
    check(tipBack(s, in, 0) > .03, "  backwards", tipBack(s, in, 0)); check(s.x[kSeg].z > in.pose[kSeg].z + .1, "  and up", s.x[kSeg].z - in.pose[kSeg].z);
    { State w; Input q; double y = 0; for (int i = 0; i < 3 * fps; ++i) y += 2.5 * dt, step(w, q = pose(kBase + V3{y, 0, 0}, 0), dt, t); printf("     walking %.3f", off(w, q)); y = 0; for (int i = 0; i < 3 * fps; ++i) y += 14 * dt, step(w, q = pose(kBase + V3{y, 0, 0}, 0), dt, t); printf(", mounted speed %.3f\n", off(w, q)); }
    double fwd = 0; for (int i = 0; i < .8 * fps; ++i) step(s, in = pose(kBase + V3{x, 0, 0}, 0), dt, t), fwd = std::max(fwd, -tipBack(s, in, 0));
    check(fwd > .02, "stopping: tip swings past", fwd);
    for (int i = 0; i < 3 * fps; ++i) step(s, in = pose(kBase + V3{x, 0, 0}, 0), dt, t);
    check(off(s, in) < .02, "stopping: settles", off(s, in));
    double side = 0; for (int i = 0; i < .5 * fps; ++i) step(s, in = pose(kBase + V3{x, 0, 0}, i * dt * 3.1), dt, t), side = std::max(side, off(s, in));
    check(side > .15, "turning: tip swings out", side);
    State f; double z = 0, vz = 0; step(f, pose(kBase, 0), dt, t);
    for (int i = 0; i < 1.2 * fps; ++i) vz += 19.3 * dt, z -= vz * dt, step(f, in = pose(kBase + V3{0, 0, z}, 0), dt, t);
    check(f.x[kSeg].z - in.pose[kSeg].z > .25, "falling: tip lifts", f.x[kSeg].z - in.pose[kSeg].z);
    // backwards: pressed against the legs, never inside them; and the length holds
    State b; double worst = 1, stretch = 0, zlow = 9, kink = 0; x = 0;
    for (int i = 0; i < 2 * fps; ++i) {
      x -= 4.5 * dt; step(b, in = pose(kBase + V3{x, 0, 0}, 0), dt, t);
      for (int k = 2; k < kPts; ++k) {
        for (int c = 0; c < in.caps; ++c) worst = std::min(worst, len(b.x[k] - closest(in.cap[c], b.x[k])) - in.cap[c].r - in.r[k]);
        kink = std::max(kink, 57.3 * acos(std::clamp(dot(unit(b.x[k] - b.x[k - 1], {}), unit(b.x[k - 1] - b.x[k - 2], {})), -1., 1.)));
        stretch = std::max(stretch, fabs(len(b.x[k] - b.x[k - 1]) - .087)); zlow = std::min(zlow, b.x[k].z - in.groundZ);
      }
    }
    check(worst > -.045, "backing up: depth inside a leg (tail radius .07)", worst); check(stretch < 1e-6, "length holds", stretch); check(kink < 55, "backing up: sharpest bend, degrees", kink);
    // sitting: hips near the ground
    State g; zlow = 9; for (int i = 0; i < 2 * fps; ++i) { in = pose(kBase + V3{0, 0, -.95}, 0, false); in.groundZ = kBase.z; step(g, in, dt, t); }
    for (int k = 2; k < kPts; ++k) zlow = std::min(zlow, g.x[k].z - in.groundZ);
    check(zlow > .03, "sitting: tail lies on the ground, not in it", zlow);
    step(s, in = pose(kBase + V3{500, 0, 0}, 0), dt, t); check(off(s, in) < .02, "teleport: starts over", off(s, in));
  }
  check(fabs(runLag[0] - runLag[2]) < .06, "same trail at 20 and 200 fps", fabs(runLag[0] - runLag[2]));
  { State a, b; Input p, q; for (int i = 0; i < 300; ++i) step(a, p = pose(kBase + V3{i * 7 / 60., 0, 0}, 0), 1 / 60., t), q = pose(kBase, 0), q.wind = {-7, 0, 0}, step(b, q, 1 / 60., t);
    check(fabs(off(a, p) - off(b, q)) < .01, "headwind looks the same as running", fabs(off(a, p) - off(b, q))); }
  { // jittery frame times and violent movement: stays finite and attached
    State s; Input in; unsigned r = 1; double worst = 0; V3 p = kBase;
    for (int i = 0; i < 20000; ++i) { r = r * 1103515245 + 12345; double dt = .001 + (r >> 16 & 127) * .0008; p = p + V3{sin(i * .3) * 30, cos(i * .7) * 30, sin(i * .11) * 20} * dt; step(s, in = pose(p, i * .4), dt, t); worst = std::max(worst, len(s.x[kSeg] - s.x[0])); }
    check(worst < .88, "thrown about: tip never further than the tail is long", worst);
  }
  { // a pose that reaches into the back: rests against it, quietly
    State s; Input in; V3 p{-.1, 0, 1}; double far = -9, fast = 0;
    for (int i = 0; i < kPts; ++i) { in.pose[i] = kBase + p; double a = (150 - i * 22) * 3.14159 / 180; p = p + V3{cos(a), 0, sin(a)} * .087; }
    in.cap[in.caps++] = {kBase + V3{0, 0, 1.1}, kBase + V3{0, 0, 1.6}, .15};
    Input q = in; clearPose(q, {-1, 0, 0});
    for (int i = 0; i < 600; ++i) { step(s, q, 1 / 30., t); if (i > 200) for (int k = 2; k < kPts; ++k) fast = std::max(fast, len(s.v[k])), far = std::max(far, s.x[k].x - kBase.x); }
    check(far < -.1, "pose inside the back: stays behind it", far); check(fast < .05, "pose inside the back: lies still", fast);
  }
  // a stutter: the next frame comes much later, in another place and another pose
  for (double gap : {.3, .6, 2., 9.}) {
    State s; Input in; for (int i = 0; i < 120; ++i) step(s, in = pose(kBase + V3{i * 7 / 60., 0, 0}, 0), 1 / 60., t);
    V3 at = kBase + V3{14 + std::min(gap, 2.) * 2, 0, 0}; double low = 9, deep = 9, jerk = 0; V3 a{}, b{};
    auto frame = [&](double dt) { in = pose(at + V3{0, 0, -.95}, .4); in.groundZ = at.z; in.caps = 0; in.cap[in.caps++] = {at + V3{-.3, .3, .1}, at + V3{-.3, -.3, .1}, .08}; step(s, in, dt, t); };
    frame(gap);
    for (int i = 0; i < 60; ++i) {
      for (int k = 2; k < kPts; ++k) low = std::min(low, s.x[k].z - in.groundZ), deep = std::min(deep, len(s.x[k] - closest(in.cap[0], s.x[k])) - in.cap[0].r - in.r[k]);
      V3 c = s.x[kSeg]; if (i > 1) jerk = std::max(jerk, len((c - a) - (a - b))); b = a; a = c; frame(1 / 60.);
    }
    printf("     after %.1f s\n", gap); check(low > .03, "stutter: not in the ground", low); for (int i = 0; i < 600; ++i) frame(1 / 60.);
    double rest = 9; for (int k = 2; k < kPts; ++k) rest = std::min(rest, len(s.x[k] - closest(in.cap[0], s.x[k])) - in.cap[0].r - in.r[k]);
    printf("     settled depth %.3f\n", rest); check(deep > rest - .01, "stutter: no deeper in the body than at rest", deep - rest); check(jerk < .05, "stutter: no jerk afterwards", jerk);
  }
  // curled up: a body sitting with its legs out in front, and one lying on its back
  for (int lying = 0; lying < 2; ++lying) for (int side = -1; side <= 1; side += 2) {
    Input in = pose(kBase + V3{0, 0, -.9}, 0, false); in.groundZ = kBase.z; State s;
    auto cap = [&](V3 a, V3 b, double r) { in.cap[in.caps++] = {kBase + a, kBase + b, r}; };
    if (lying) { in = Input(); in.ground = true; in.groundZ = kBase.z; V3 p{0, 0, .05}; for (int i = 0; i < kPts; ++i) in.pose[i] = kBase + p, p = p + V3{0, 0, -.087}; }
    for (int q = -1; q <= 1; q += 2) cap({0, q * .1, .14}, {.4, q * .15, .12}, .09), cap({.4, q * .15, .12}, {.8, q * .15, .08}, .06);
    if (lying) cap({-.2, 0, .15}, {-.6, 0, .15}, .15); else cap({0, .1, .14}, {0, -.1, .14}, .13);
    curl(in, kBase + V3{0, 0, .14}, {0, -1, 0}, {1, 0, 0}, lying, side, 1);
    double kink = 1, deep = 1, moved = 0; for (int i = 2; i < kPts; ++i) kink = std::min(kink, dot(unit(in.pose[i] - in.pose[i - 1], {}), unit(in.pose[i - 1] - in.pose[i - 2], {})));
    for (int i = 0; i < 180; ++i) step(s, in, 1 / 60., t);
    for (int i = 4; i < kPts; ++i) { for (int c = 0; c < in.caps; ++c) deep = std::min(deep, len(s.x[i] - closest(in.cap[c], s.x[i])) - in.cap[c].r - in.r[i]); moved = std::max(moved, len(s.v[i])); }
    V3 tip = s.x[kSeg] - kBase; printf("     %s, side %d: tip at %.2f %.2f %.2f\n", lying ? "lying" : "sitting", side, tip.x, tip.y, tip.z);
    check(kink > .4, "curl: no sharp kinks (cosine)", kink); check(deep > -.03, "curl: outside the body", deep); check(moved < .05, "curl: comes to rest", moved);
    check(tip.y * -side > .1, "curl: tip on the chosen side", tip.y * -side);
    check(tip.z > .05 && tip.z < .15, "curl: tip on the floor", tip.z); if (!lying) check(tip.x > -.1, "curl: reaches round to the front", tip.x);
  }
  puts("-- looks");
  { int bad = 0, made = 0, dull = 0, all[4] = {}; look::Look l;
    for (const look::AutoBody& b : look::kAuto) for (int s = 0; s < b.skins; ++s) for (int h = 0; h < b.hairs; ++h) {
      if (!look::automatic(b.model, s, h, "Somebody", l)) { ++bad; continue; }
      look::Look q; ++made; if (!look::parse(look::encode(l).c_str(), q) || look::encode(q) != look::encode(l) || !look::allowed(l.shape, l.pattern, "x")) ++bad;
      if (fabs(look::light(l.colour[0]) - look::light(l.colour[1])) < .04 || fabs(look::light(l.colour[0]) - look::light(l.colour[2])) < .04) ++dull;
    }
    printf("     %d looks\n", made); check(bad == 0 && made > 1000, "automatic look for every race, skin and hair", bad); check(dull == 0, "markings can be told from the fur", dull);
    for (int i = 0; i < 900; ++i) { char n[8]; snprintf(n, 8, "P%d", i); look::automatic("HumanMale", 1, 1, n, l); ++all[l.shape == 3 ? 0 : l.shape == 2 ? 1 : l.shape == 1 ? 2 : 3]; }
    check(all[0] > 200 && all[1] > 200 && all[2] > 200 && !all[3], "species spread over names", all[0]);
    look::Look a, b; look::automatic("TrollFemale", 3, 2, "Ann", a); look::automatic("trollfemale", 3, 2, "Ann", b); check(look::encode(a) == look::encode(b), "same character, same tail", 0);
    check(look::automatic("HumanMale", 1, 99, "x", l) && !look::automatic("HumanMale", 99, 99, "x", l) && !look::automatic("Worgen", 0, 0, "x", l), "unknown hair, skin or body", 0);
    for (const char* c : {"T1:22C8602AF4EEE42A1C1474748080808010", "T1:A8EBDDAAA8323AF2F6FF80808080804611", "T1:22C8602AF4EEE42A1C147474808080801000", "T1:22C8602AF4EEE42A1C1474748080808010FF"}) { look::parse(c, l); check(std::string(look::encode(l)).substr(0, strlen(c)) == c, "code survives a round trip", 0); }
    for (const char* c : {"", "T1:", "T2:22C8602AF4EEE42A1C14747480808080100", "T1:F2C8602AF4EEE42A1C147474808080801000", "T1:22G8602AF4EEE42A1C1474748080808010", "T1:22C8602AF4EEE42A1C147474808080801000000"}) check(!look::parse(c, l), "bad code refused", 0); }
  puts("-- bodies");
  for (int i = 1; i < argc; ++i) {
    std::ifstream f(argv[i], std::ios::binary); std::string d((std::istreambuf_iterator<char>(f)), {});
    uintptr_t b = reinterpret_cast<uintptr_t>(d.data());
    auto o = body::read(b, b + *reinterpret_cast<const uint32_t*>(d.data() + 0x50), b);
    const char* n = strrchr(argv[i], '/'); 
    printf("%s %-20s anchor %.2f %.2f size %.2f limbs %d:", o.ok && o.limbs == 6 ? "ok  " : "FAIL", n ? n + 1 : argv[i], o.anchor.x, o.anchor.z, o.size, o.limbs); fails += !(o.ok && o.limbs == 6);
    for (int k = 0; k < o.limbs; ++k) printf("  b%d z%.2f-%.2f y%.2f r%.2f", o.limb[k].bone, o.limb[k].a.z, o.limb[k].b.z, o.limb[k].b.y, o.limb[k].r);
    auto own = body::ownTail(b, b + *reinterpret_cast<const uint32_t*>(d.data() + 0x50), b); printf("  own tail:"); for (int q : own) printf(" %d", q);
    if ((strstr(argv[i], "tauren") != nullptr) != !own.empty()) printf(" FAIL"), ++fails;
    puts("");
  }
  printf("%d failed\n", fails); return fails != 0;
}
