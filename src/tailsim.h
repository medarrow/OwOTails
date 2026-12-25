// The tail's own physics. No client code in here, so it can also run offline.
//
// The tail is a chain of points in world space. Each point is pulled by a damped spring towards where the
// animated pose puts it, slowed by the air, kept at its distance from the point before it, bent no further than
// a limit, and pushed out of capsules (legs, hips) and the ground.
#pragma once

#include <algorithm>
#include <cmath>

namespace tail {

struct V3 { double x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
inline double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 lerp(V3 a, V3 b, double t) { return a + (b - a) * t; }
inline V3 unit(V3 a, V3 other) { double l = len(a); return l > 1e-9 ? a * (1 / l) : other; }

constexpr int kSeg = 10, kPts = kSeg + 1, kMaxCaps = 12;

struct Capsule { V3 a, b; double r = 0; };

struct Tuning {
  double freqRoot = 1.7, freqTip = 0.95;   // Hz
  double damping = 0.32;                   // 1 = no overshoot
  double drag = 11, dragSpeed = 10;         // air: pull per yard/s, levelling off above dragSpeed
  double bendRoot = 25, bendTip = 95;      // most a segment may turn away from the pose, degrees
};

struct Input {
  V3 pose[kPts];            // the animated tail, world space
  double r[kPts];           // the tail's radius at each point
  Capsule cap[kMaxCaps];
  int caps = 0;
  bool ground = false;
  double groundZ = 0;
  V3 wind;                  // yards/s
  Input() { for (double& q : r) q = .07; }
};

struct State {
  bool init = false;
  V3 x[kPts], v[kPts];
  Input last;
};

inline V3 closest(const Capsule& c, V3 p) {
  V3 d = c.b - c.a; double l = dot(d, d);
  return c.a + d * (l > 1e-12 ? std::clamp(dot(p - c.a, d) / l, 0.0, 1.0) : 0.0);
}

// Turns `d` towards `ref` until they are at most `maxAng` apart (unit vectors).
inline V3 limitAngle(V3 d, V3 ref, double maxAng) {
  double c = std::clamp(dot(d, ref), -1.0, 1.0);
  if (c >= std::cos(maxAng)) return d;
  V3 side = d - ref * c; double l = len(side);
  if (l < 1e-9) side = std::fabs(ref.z) < .9 ? cross(ref, {0, 0, 1}) : cross(ref, {1, 0, 0}), l = len(side);
  return ref * std::cos(maxAng) + side * (std::sin(maxAng) / l);
}

// Moves the posed tail out of the body, backwards. Without this a pose that reaches into the body (a husky's curl, a leg
// swinging back) keeps pulling the tail through it.
inline void clearPose(Input& in, V3 back) {
  V3 from = in.pose[0];
  for (int i = 1; i < kPts; ++i) {
    V3 seg = in.pose[i] - from, d = unit(seg, back); double L = len(seg); from = in.pose[i];
    for (int n = 0; i > 1 && n < 3; ++n) {
      V3 p = in.pose[i - 1] + d * L; bool hit = false;
      for (int k = 0; k < in.caps; ++k) {
        V3 o = p - closest(in.cap[k], p); double r = (in.cap[k].r + in.r[i]) * 1.01, b = dot(o, back), in2 = r * r - dot(o, o);
        if (in2 > 0) p = p + back * (std::sqrt(b * b + in2) - b), hit = true;
      }
      if (!hit) break;
      d = unit(p - in.pose[i - 1], d);
    }
    in.pose[i] = in.pose[i - 1] + d * L;
  }
}

// Lays the posed tail on the ground, curled around the hips and whatever legs are in the way. For sitting and lying.
// hips: middle of the hips. toward: where the legs are, seen from there. lying: the body is on its back, side or front.
// side: 1 = around the right side, -1 = left. w: 0 = as posed, 1 = curled. On a chair groundZ is the seat, which the tail
// must not start out through: chair.
inline void curl(Input& in, V3 hips, V3 across, V3 toward, bool lying, double side, double w, bool chair = false) {
  if (w <= 0) return;
  double L[kPts], tail = 0; V3 dir[kPts], old = in.pose[0];
  for (int i = 1; i < kPts; ++i) L[i] = len(in.pose[i] - in.pose[i - 1]), dir[i] = unit(in.pose[i] - in.pose[i - 1], {0, 0, -1}), tail = std::max(tail, in.r[i]);
  // how far the body reaches from the hips in a direction, near the ground
  auto reach = [&](double a, double r) {
    double ux = std::cos(a), uy = std::sin(a), most = 0;
    for (int k = 0; k < in.caps; ++k)
      for (int n = 0; n <= 8; ++n) {
        V3 q = lerp(in.cap[k].a, in.cap[k].b, n / 8.); double R = in.cap[k].r + r;
        if (q.z - R > in.groundZ + 2 * r || q.z + R < in.groundZ) continue;
        double x = q.x - hips.x, y = q.y - hips.y, on = x * ux + y * uy, off = std::fabs(x * uy - y * ux);
        if (off < R) most = std::max(most, on + std::sqrt(R * R - off * off));
      }
    return most;
  };
  double x = old.x - hips.x, y = old.y - hips.y, a, turn = -side; V3 p = old, last = dir[1];
  if (lying) {   // out from under the body on one side, then along the legs
    a = std::atan2(across.y * side, across.x * side);
    turn = std::cos(a) * toward.y - std::sin(a) * toward.x > 0 ? 1 : -1;
  } else a = std::hypot(x, y) > .3 * L[1] ? std::atan2(y, x) : std::atan2(-toward.y, -toward.x), turn = side;
  double rho = std::max(.0, x * std::cos(a) + y * std::sin(a));
  for (int i = 1; i < kPts; ++i) {
    double dz = std::clamp(in.groundZ + in.r[i] * 1.05 - p.z, -.75 * L[i], .75 * L[i]), h = std::sqrt(L[i] * L[i] - dz * dz);
    double ahead = turn * h * .7 / std::max(rho, L[i]);
    double want = std::max(reach(a, in.r[i]), reach(a + ahead, in.r[i])) * 1.04, dr = std::clamp(want - rho, -.6 * h, .97 * h);
    double b = a + turn * std::sqrt(h * h - dr * dr) / std::max(rho + dr, .5 * L[i]), q = rho + dr;
    V3 to{hips.x + std::cos(b) * q, hips.y + std::sin(b) * q, p.z + dz};
    V3 d = limitAngle(unit(to - p, last), last, .95);
    double k = w * std::min(1., i / (chair ? 1. : 3.));   // the first bit still leaves the body as it is posed
    d = unit(lerp(dir[i], d, k), d);
    p = p + d * L[i]; last = d; in.pose[i] = p;
    x = p.x - hips.x; y = p.y - hips.y; rho = std::hypot(x, y); if (rho > .3 * L[i]) a = std::atan2(y, x);
  }
}

// Sitting on a chair without a curl: back over the seat (groundZ), then up in front of the backrest. back: the body's own backwards.
// room: how far behind the body's middle the tail may go. Chairs have their backs .55 to .75 yards behind it.
inline void perch(Input& in, V3 middle, V3 back, double room, double w) {
  if (w <= 0) return;
  back = unit({back.x, back.y, 0}, {-1, 0, 0}); V3 p = in.pose[0], old = p, last{}; bool tight = room - in.r[0] - dot(p - middle, back) < .16;
  for (int i = 1; i < kPts; ++i) {
    V3 seg = in.pose[i] - old; double L = len(seg), left = room - in.r[i] - dot(p - middle, back), down = in.groundZ + in.r[i] * 1.05 - p.z; old = in.pose[i];
    double b = std::clamp(left, -.3 * L, .95 * L), z = std::sqrt(L * L - b * b);
    if (left > (tight ? .6 : 1.3) * L) z = std::clamp(down, -.6 * L, .6 * L), b = std::sqrt(L * L - z * z);      // on the seat
    V3 d = unit(back * b + V3{0, 0, z}, back); if (i > 1) d = limitAngle(d, last, tight ? 1.25 : .75);
    d = unit(lerp(unit(seg, d), d, w), d); p = p + d * L; in.pose[i] = p; last = d;
  }
}

// ---- moods: the pose moves, and the physics above makes the tail follow
inline V3 rotate(V3 p, V3 ax, double a) { double c = std::cos(a); return p * c + cross(ax, p) * std::sin(a) + ax * (dot(ax, p) * (1 - c)); }

// How a kind of tail wags: beats per second, reach to each side at the tip in degrees, and how much of it only the tip does.
struct WagStyle { double hz, amp, tip; };

struct Mood {
  double wag = 0, zest = 0, puff = 0, droop = 0, phase = 0;   // 0-1 each, eased; phase of the beat
  // want: what the tail is asked to do now. quick: a flick, over before it has begun
  void ease(double wantWag, double wantPuff, double wantDroop, bool quick, double hz, double dt) {
    dt = std::clamp(dt, 0., .1);
    auto to = [dt](double& v, double w, double up, double down) { v += std::clamp(w - v, -down * dt, up * dt); };
    if (wag <= 0) phase = 0;
    to(wag, wantWag, quick ? 12 : 4, 2); to(puff, wantPuff, 5, 1.2); to(droop, wantDroop, 2, .8);
    if (wantWag > 0) zest = wantWag;
    phase = std::fmod(phase + dt * 2 * 3.14159265358979 * hz * (.6 + .6 * zest), 2 * 3.14159265358979 * 100);
  }
  bool any() const { return wag > 0 || puff > 0 || droop > 0; }
};

// How heavy the tail is: 1 as posed, 3 pulled down, 0 weightless (straight out behind, drifting), -1 rising. up: the world's; time: seconds, for the drift.
inline void weigh(Input& in, double g, V3 back, V3 across, double time) {
  if (std::fabs(g - 1) < 1e-3) return;
  const V3 up{0, 0, 1}; double loose = std::clamp(1 - g, 0., 1.), rise = std::clamp(-g, 0., 1.), heavy = std::clamp((g - 1) / 2, 0., 1.);
  auto towards = [](V3 d, V3 to, double k) { return limitAngle(d, to, std::acos(std::clamp(dot(d, to), -1., 1.)) * (1 - k)); };
  V3 from = in.pose[0], at = from; double drift = loose * (1 - .5 * rise);
  for (int i = 1; i < kPts; ++i) {
    double f = (double)i / kSeg, k = std::min(1., (i + 1) / 5.); V3 seg = in.pose[i] - from; from = in.pose[i]; double L = len(seg); V3 d = unit(seg, back);
    d = towards(d, back, .8 * k * loose); d = towards(d, up, .8 * k * rise); d = towards(d, up * -1, .85 * k * heavy);
    if (drift > 0) d = rotate(rotate(d, up, .28 * drift * f * std::sin(time * .9 - 2 * f)), across, .2 * drift * f * std::sin(time * .63 - 2.4 * f));
    in.pose[i] = at = at + d * L;
  }
}
// The springs that go with it: a weightless tail follows slowly, and water holds it back.
inline Tuning weighed(Tuning t, double g, double water) {
  double loose = std::clamp(1 - std::fabs(g), 0., 1.), f = 1 - .45 * loose; t.freqRoot *= f; t.freqTip *= f; t.drag *= 1 + .4 * water; t.damping *= 1 + .8 * water; return t;
}

// Moves the posed tail from side to side (across: the body's own side direction), raises or lowers it.
inline void express(Input& in, const Mood& m, const WagStyle& w, V3 across) {
  if (!m.any()) return;
  constexpr double deg = 3.14159265358979 / 180;
  V3 mean = unit(in.pose[5] - in.pose[0], {0, 0, -1}), axis = unit(cross(across, mean), {0, 0, 1}), from = in.pose[0], at = from;
  for (int i = 1; i < kPts; ++i) {
    double f = (double)i / kSeg; V3 seg = in.pose[i] - from; from = in.pose[i]; double L = len(seg); V3 d = unit(seg, mean);
    d = rotate(d, axis, w.amp * deg * m.wag * (1 - w.tip + w.tip * f) * std::sin(m.phase - 1.6 * f));
    double lift = (28 * m.puff + 10 * m.wag * m.zest) * std::min(1., 2 * f) - 60 * m.droop * std::min(1., 1.5 * f);
    V3 side = cross(d, {0, 0, 1}); double s = len(side);   // turning around it by a positive angle raises
    if (s > .02) d = rotate(d, side * (1 / s), std::clamp(lift * deg, -.9 * std::acos(std::clamp(-d.z, -1., 1.)), .9 * std::acos(std::clamp(d.z, -1., 1.))));
    in.pose[i] = at = at + d * L;
  }
}

// Curled up on the ground there is no room to wag: the tip thumps instead.
inline void thump(Input& in, const Mood& m, double w) {
  if (w * m.wag <= 0) return;
  V3 from = in.pose[0], at = from;
  for (int i = 1; i < kPts; ++i) {
    double f = std::max(0., (double)i / kSeg - .5) * 2; V3 seg = in.pose[i] - from; from = in.pose[i];
    V3 side = cross(seg, {0, 0, 1}); double s = len(side);
    if (s > 1e-6) seg = rotate(seg, side * (1 / s), 1.0 * f * w * m.wag * std::fabs(std::sin(m.phase / 2)));
    in.pose[i] = at = at + seg;
  }
}
// A wag needs a tail that keeps up with it.
inline Tuning brisk(Tuning t, const Mood& m, double hz) {
  hz *= .6 + .6 * m.zest;
  t.freqRoot += (std::max(t.freqRoot, 2.4 * hz) - t.freqRoot) * m.wag; t.freqTip += (std::max(t.freqTip, 1.5 * hz) - t.freqTip) * m.wag;
  return t;
}

// turned: how far each segment of the pose turns in this step, in radians
inline void substep(State& s, const Input& in, V3 rootVel, double h, const Tuning& t, const double* turned) {
  constexpr double kPi = 3.14159265358979;
  V3 old[kPts], free[kPts]; bool held[kPts] = {};   // free: the speed before constraints. held: something was in the way
  for (int i = 0; i < kPts; ++i) old[i] = s.x[i];
  s.x[0] = in.pose[0];
  for (int i = 1; i < kPts; ++i) {
    double f = (double)i / kSeg, w = 2 * kPi * (t.freqRoot + (t.freqTip - t.freqRoot) * f);
    double air = t.drag * (.25 + .75 * f) / (1 + len(s.v[i] - in.wind) / t.dragSpeed);
    // semi-implicit, so a long step can't blow it up
    V3 push = (in.pose[i] - s.x[i]) * (w * w) + rootVel * (2 * t.damping * w);
    s.v[i] = (s.v[i] + (push + in.wind * air) * h) * (1 / (1 + h * (2 * t.damping * w + air) + h * h * w * w));
    s.x[i] = s.x[i] + s.v[i] * h; free[i] = s.v[i] - rootVel;
  }
  // Lengths, shared between both ends of a segment, so a pull at the tip reaches the root...
  for (int it = 0; it < 10; ++it)
    for (int n = 1; n < kPts; ++n) {
      int i = it & 1 ? n : kPts - n;
      V3 d = s.x[i] - s.x[i - 1]; double l = len(d), L = len(in.pose[i] - in.pose[i - 1]);
      if (l < 1e-9) continue;
      V3 fix = d * ((l - L) / l);
      if (i == 1) s.x[1] = s.x[1] - fix; else s.x[i] = s.x[i] - fix * .5, s.x[i - 1] = s.x[i - 1] + fix * .5;
    }
  // ...then from the root out: collision, bend limits, and exact lengths.
  for (int pass = 0; pass < 2; ++pass) {
    V3 before, beforeRef;   // the segment before this one, as it is and as posed
    for (int i = 1; i < kPts; ++i) {
      double f = (double)i / kSeg;
      V3 seg = in.pose[i] - in.pose[i - 1]; double L = len(seg); V3 ref = unit(seg, {0, 0, -1});
      double most = (t.bendRoot + (t.bendTip - t.bendRoot) * f) * kPi / 180;
      V3 d = limitAngle(unit(s.x[i] - s.x[i - 1], ref), ref, most);
      // Out of the body, keeping the length. This may bend the tail further than it would by itself, but not fold it.
      for (int n = 0; i > 1 && n < 3; ++n) {
        V3 p = s.x[i - 1] + d * L; bool hit = false;
        for (int k = 0; k < in.caps; ++k) {
          V3 q = closest(in.cap[k], p), o = p - q; double r = in.cap[k].r + in.r[i], l = len(o);
          if (l < r) p = q + unit(o, ref) * r, hit = true;
        }
        if (!hit) break;
        held[i] = true;
        d = limitAngle(unit(p - s.x[i - 1], d), ref, most + .6);
      }
      if (i > 1) d = limitAngle(d, before, std::acos(std::clamp(dot(ref, beforeRef), -1., 1.)) + .5);   // no crumpling
      double low = in.groundZ + in.r[i] - s.x[i - 1].z;   // the ground wins over the bend limit
      if (in.ground && d.z * L < low) {
        double z = std::clamp(low / L, -1.0, 1.0), flat = std::hypot(d.x, d.y), k = std::sqrt(1 - z * z);
        V3 away = flat > 1e-6 ? V3{d.x / flat, d.y / flat, 0} : unit({ref.x, ref.y, 0}, {1, 0, 0});
        d = {away.x * k, away.y * k, z};
      }
      // Something in the way may turn the tail aside only so fast, or it snaps round a leg from one frame to the next.
      if ((held[i] || held[i - 1]) && pass == 1) {
        V3 was = unit(old[i] - old[i - 1], d); double most_ = 9 * h + turned[i];
        if (!(in.ground && d.z * L < low + 1e-9)) d = limitAngle(d, was, most_);
      }
      s.x[i] = s.x[i - 1] + d * L; before = d; beforeRef = ref;
    }
  }
  s.v[0] = rootVel;
  for (int i = 1; i < kPts; ++i) {
    s.v[i] = (s.x[i] - old[i]) * (1 / h);
    held[i] = held[i] || held[i - 1];
    if (!held[i]) continue;
    // being pushed aside must not fling the tail away
    V3 rel = s.v[i] - rootVel; double now = len(rel), was = len(free[i]);
    if (now > was) s.v[i] = rootVel + rel * (was / now);
  }
}

// Starts over from the pose, but clear of the ground and the body.
inline void reset(State& s, const Input& in, const Tuning& t) {
  for (int i = 0; i < kPts; ++i) s.x[i] = in.pose[i], s.v[i] = {};
  s.last = in; s.init = true;
  const double any[kPts] = {9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9};
  for (int k = 0; k < 2; ++k) substep(s, in, {}, 1 / 120., t, any);
}

// After a stutter: what happened in between is unknown, so carry the tail along and let it settle for a moment.
inline void resume(State& s, const Input& in, const Tuning& t) {
  V3 moved = in.pose[0] - s.last.pose[0];
  for (int i = 0; i < kPts; ++i) s.x[i] = s.x[i] + moved, s.v[i] = {};
  s.last = in;
  const double any[kPts] = {9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9};
  for (int k = 0; k < 30; ++k) substep(s, in, {}, 1 / 120., t, any);
}

inline void step(State& s, const Input& in, double dt, const Tuning& t) {
  double jump = len(in.pose[0] - s.last.pose[0]);
  // first frame, loading screen, teleport, or another model shape
  if (!s.init || dt < 0 || dt > 5 || jump > 3 + 60 * std::min(dt, .5)) { reset(s, in, t); return; }
  if (dt > .25) { resume(s, in, t); return; }
  if (dt == 0) return;
  int n = std::clamp((int)std::ceil(dt * 120), 1, 30); double h = dt / n;
  V3 rootVel = (in.pose[0] - s.last.pose[0]) * (1 / dt);
  bool caps = in.caps == s.last.caps;
  double turned[kPts] = {};
  for (int i = 1; i < kPts; ++i) turned[i] = std::acos(std::clamp(dot(unit(in.pose[i] - in.pose[i - 1], {0, 0, 1}), unit(s.last.pose[i] - s.last.pose[i - 1], {0, 0, 1})), -1., 1.)) / n;
  for (int k = 1; k <= n; ++k) {
    double f = (double)k / n; Input m = in;
    for (int i = 0; i < kPts; ++i) m.pose[i] = lerp(s.last.pose[i], in.pose[i], f);
    for (int i = 0; caps && i < in.caps; ++i) m.cap[i].a = lerp(s.last.cap[i].a, in.cap[i].a, f), m.cap[i].b = lerp(s.last.cap[i].b, in.cap[i].b, f);
    substep(s, m, rootVel, h, t, turned);
  }
  for (int i = 0; i < kPts; ++i)
    if (!(len(s.x[i] - in.pose[0]) < 1e3)) { reset(s, in, t); return; }   // also catches NaN
  s.last = in;
}

}  // namespace tail
