// Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
#include "world.h"
#include <algorithm>
#include <cmath>
using namespace tune;

enum { kSofa = 1, kTable, kChairLeg, kShelf, kPlant, kBox };
static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// Resting volts of a lithium cell, from empty to full.
static float cellVolts(float full) {
  static const float at[] = {0, 0.05f, 0.10f, 0.20f, 0.50f, 0.80f, 1}, v[] = {3.00f, 3.55f, 3.66f, 3.73f, 3.84f, 4.02f, 4.17f};
  int i = 0;
  while (i < 5 && full > at[i + 1]) i++;
  return v[i] + (v[i + 1] - v[i]) * (full - at[i]) / (at[i + 1] - at[i]);
}

float Cat::likes(const Move& m) const {
  const float s = 1.5f * likesMotion[(int)m.motion] + 1.2f * likesPace[(int)m.pace] + 1.0f * likesNoise[(int)m.noise] - 0.9f - lazy;
  return 1 / (1 + std::exp(-1.7f * s));
}

V2 World::fromDock(float o, float s) const {
  const float c = cosf(dockHeading), n = sinf(dockHeading);
  return {dock.x + o * c - s * n, dock.y + o * n + s * c};
}

void World::box(float cx, float cy, float w, float h, float angle, float height, int kind) {
  boxes.push_back({cx, cy, w, h, angle, height, kind});
  const float c = cosf(angle), s = sinf(angle);
  V2 p[4];
  const float sx[4] = {-1, 1, 1, -1}, sy[4] = {-1, -1, 1, 1};
  for (int i = 0; i < 4; i++) p[i] = {cx + sx[i] * w / 2 * c - sy[i] * h / 2 * s, cy + sx[i] * w / 2 * s + sy[i] * h / 2 * c};
  for (int i = 0; i < 4; i++) walls.push_back({p[i], p[(i + 1) % 4], 0, height < 45});
}

World::World(uint32_t seed, HouseOptions o) : brain(seed * 7 + 3), opt_(o), dice_(seed * 2654435761u + 11) {
  // ---- the dock: a round cradle with two flared guide rails, and the tower ----
  const float W = dice_.range(4600, 5600), H = dice_.range(3700, 4600);
  dock = {W * dice_.range(0.35f, 0.65f), 125};
  dockHeading = kPi / 2;
  auto dockWall = [&](float o1, float s1, float o2, float s2, float r) { walls.push_back({fromDock(o1, s1), fromDock(o2, s2), r, false}); };
  for (int i = 0; i < 12; i++) {                         // the wall behind the parked toy
    const float a1 = deg(90 + i * 15), a2 = deg(105 + i * 15);
    dockWall(81 * cosf(a1), 81 * sinf(a1), 81 * cosf(a2), 81 * sinf(a2), 4);
  }
  for (int s = -1; s <= 1; s += 2) {                     // the rails curve out, then run straight
    dockWall(0, s * 81, 8, s * 82, 4);
    dockWall(8, s * 82, 15.2f, s * 84.4f, 4);
    dockWall(15.2f, s * 84.4f, 46.9f, s * 99.2f, 4);
  }
  dockWall(-84, -32, -84, 32, 0);
  dockWalls_ = walls.size();

  // ---- the house: a living room, and a second room through a doorway ----
  floor = {0, 0, W, H + 2700};
  auto wall = [&](float x0, float y0, float x1, float y1) { walls.push_back({{x0, y0}, {x1, y1}, 0, false}); rooms.push_back(walls.back()); };
  const float door = dice_.range(700, W - 1700), top = H + 2700;
  wall(0, 0, W, 0); wall(W, 0, W, top); wall(W, top, 0, top); wall(0, top, 0, 0);
  wall(0, H, door, H); wall(door + 950, H, W, H);
  if (opt_.rug) rugs.push_back({W * 0.25f, H * 0.42f, W * 0.78f, H * 0.85f});
  if (opt_.stairs) {                                     // an open stairwell in the second room
    const bool left = dice_.chance(0.5f);
    stairs.push_back(left ? Rect{0, H + 1250, 1000, top} : Rect{W - 1000, H + 1250, W, top});
  }
  if (opt_.furniture) {
    box(W * 0.52f, H - 480, 1900, 800, dice_.range(-0.05f, 0.05f), 700, kSofa);
    const float tx = W * 0.5f + dice_.range(-150, 150), ty = H * 0.56f;    // a coffee table: four legs
    for (int i = 0; i < 4; i++) box(tx + (i & 1 ? 420 : -420), ty + (i & 2 ? 220 : -220), 45, 45, 0, 400, kTable);
    box(170, H * 0.5f, 340, 1300, 0, 900, kShelf);
    box(W - 260, 300 + dice_.range(0, 250), 330, 330, dice_.range(0, 1), 800, kPlant);
    const float cx = W * 0.5f + dice_.range(-300, 300), cy = H + 1300 + dice_.range(-150, 150);   // two chairs
    for (int k = 0; k < 2; k++) for (int i = 0; i < 4; i++)
      box(cx + (k ? 330 : -330) + (i & 1 ? 190 : -190), cy + (i & 2 ? 190 : -190), 30, 30, 0, 450, kChairLeg);
    box(dice_.range(700, 1500), H * dice_.range(0.16f, 0.26f), 300, 220, dice_.range(0, 3), 240, kBox);
  }
  if (opt_.heater) { hasHeater = true; heater = {W - 40, H * 0.55f}; }
  if (opt_.sunPatch) { const float sx = dice_.range(500, W - 1300), sy = H * 0.30f; sun = {sx, sy, sx + 600, sy + 400}; }

  // ---- the cat ----
  auto freeSpot = [&]() {
    for (int tries = 0; tries < 400; tries++) {
      const V2 p{dice_.range(400, W - 400), dice_.range(700, top - 400)};
      bool ok = !overStairs(p.x, p.y) && !overStairs(p.x + 350, p.y) && !overStairs(p.x - 350, p.y) && !overStairs(p.x, p.y - 350);
      for (const Wall& w : walls) {
        const float dx = w.b.x - w.a.x, dy = w.b.y - w.a.y, l2 = dx * dx + dy * dy;
        const float u = l2 > 0 ? clampf(((p.x - w.a.x) * dx + (p.y - w.a.y) * dy) / l2, 0, 1) : 0;
        ok = ok && std::hypot(p.x - w.a.x - u * dx, p.y - w.a.y - u * dy) > 330;
      }
      if (ok) return p;
    }
    return V2{W / 2, 1200};
  };
  for (int i = 0; i < 3; i++) catSpots.push_back(freeSpot());
  cat.x = catSpots[0].x; cat.y = catSpots[0].y;
  cat.heading = dice_.range(-3, 3);
  for (float& v : cat.likesMotion) v = dice_.range(-1, 1);
  for (float& v : cat.likesPace) v = dice_.range(-1, 1);
  for (float& v : cat.likesNoise) v = dice_.range(-1, 1);
  cat.lazy = dice_.range(0.1f, 0.7f);

  placeToy(dock.x, dock.y, dockHeading + kPi + dice_.range(-0.2f, 0.2f));   // starts parked, a bit crooked
  gyroDrift_ = dice_.range(-0.0015f, 0.0015f);
  for (float& h : heat) h = 21;
}

bool World::overStairs(float px, float py) const {
  for (const Rect& r : stairs) if (px > r.x0 && px < r.x1 && py > r.y0 && py < r.y1) return true;
  return false;
}

// How far until something solid, looking from (px, py) in direction a.
float World::ray(float px, float py, float a, float limit, bool sensor, bool ignoreDock) const {
  const float dx = cosf(a), dy = sinf(a);
  float best = limit;
  for (size_t i = ignoreDock ? dockWalls_ : 0; i < walls.size(); i++) {
    const Wall& w = walls[i];
    if (sensor && w.low) continue;
    const float ex = w.b.x - w.a.x, ey = w.b.y - w.a.y, det = dx * ey - dy * ex;
    if (std::fabs(det) < 1e-6f) continue;
    const float qx = w.a.x - px, qy = w.a.y - py;
    const float t = (qx * ey - qy * ex) / det, u = (qx * dy - qy * dx) / det;
    if (t > 0 && t - w.r < best && u >= 0 && u <= 1) best = t - w.r;
  }
  if (sensor && useCat) {                                // the cat is solid too
    const float qx = cat.x - px, qy = cat.y - py, along = qx * dx + qy * dy;
    const float off = std::fabs(qx * dy - qy * dx), r = cat.lying ? 150 : 110;
    if (along > 0 && off < r) best = std::min(best, std::max(0.0f, along - std::sqrt(r * r - off * off)));
  }
  return best;
}

// ---------------------------------------------------------------- moving the toy

void World::physics(float dt) {
  constexpr float kMass = 0.62f, kInertia = 0.0019f, kMotorMass = 0.16f;   // kg, kg m2
  constexpr float kStallForce = 2.3f, kTopSpeed = 0.53f;                   // N per wheel, m/s
  if (held) { vx = vy = spin = 0; wheelL_ = wheelR_ = 0; return; }
  bool rug = false;
  for (const Rect& r : rugs) rug = rug || (x > r.x0 && x < r.x1 && y > r.y0 && y < r.y1);
  const float grip = (rug ? 0.85f : 0.65f) * kMass * 9.81f * 0.40f;        // each tyre carries 40%
  const float c = cosf(heading), s = sinf(heading);
  const float fwd = (vx * c + vy * s) / 1000, lat = (-vx * s + vy * c) / 1000, half = kTrack / 2000;

  // Motors push the wheels, the wheels push the floor, and tyres slip past their grip.
  float force[2];
  float* wheel[2] = {&wheelL_, &wheelR_};
  const float power[2] = {out.motorLeft, out.motorRight};
  const bool jam[2] = {jamLeft, jamRight};
  float* turns[2] = {&turnsL_, &turnsR_};
  for (int i = 0; i < 2; i++) {
    const float ground = fwd + (i ? half : -half) * spin;
    const float slip = *wheel[i] - ground;
    force[i] = clampf(slip * 60, -grip, grip);
    float push = kStallForce * (power[i] - *wheel[i] / kTopSpeed);
    const float rub = (rug ? 0.30f : 0.10f);
    if (std::fabs(*wheel[i]) > 0.003f) push -= rub * (*wheel[i] > 0 ? 1 : -1);
    else if (std::fabs(push - force[i]) < rub) { push = force[i]; *wheel[i] = 0; }   // not enough to get it going
    *wheel[i] += (push - force[i]) / kMotorMass * dt;
    if (jam[i]) *wheel[i] = 0;
    *turns[i] += *wheel[i] * 1000 * dt;
  }
  float fx = (force[0] + force[1]), fy = clampf(-lat * 90, -2 * grip, 2 * grip);
  float torque = (force[1] - force[0]) * half - clampf(spin * 0.02f, -0.02f, 0.02f);
  float ax = fx * c - fy * s, ay = fx * s + fy * c;      // to house directions

  // Bumping into things: a stiff spring at the bumper, with a little rubbing.
  auto bump = [&](float nx, float ny, float depth) {
    const float vn = (vx * nx + vy * ny) / 1000;
    const float f = std::max(0.0f, depth / 1000 * 9000 - vn * 45);
    const float tx = -ny, ty = nx, vt = (vx * tx + vy * ty) / 1000 - spin * kBumperRadius / 1000;
    const float ft = clampf(-vt * 30, -0.25f * f, 0.25f * f);
    ax += f * nx + ft * tx; ay += f * ny + ft * ty;
    torque -= ft * kBumperRadius / 1000;
  };
  for (const Wall& w : walls) {
    const float dx = w.b.x - w.a.x, dy = w.b.y - w.a.y, l2 = dx * dx + dy * dy;
    const float u = l2 > 0 ? clampf(((x - w.a.x) * dx + (y - w.a.y) * dy) / l2, 0, 1) : 0;
    const float px = x - w.a.x - u * dx, py = y - w.a.y - u * dy, d = std::hypot(px, py);
    const float depth = kBumperRadius + w.r - d;
    if (depth > 0 && d > 1e-3f) bump(px / d, py / d, depth);
  }
  if (useCat) {
    const float px = x - cat.x, py = y - cat.y, d = std::hypot(px, py), depth = kBumperRadius + (cat.lying ? 130 : 90) - d;
    if (depth > 0 && d > 1e-3f) bump(px / d, py / d, std::min(depth, 6.0f));
  }
  if (kick_ > 0) { ax += kickX_; ay += kickY_; kick_ -= dt; }              // a paw

  vx += ax / kMass * dt * 1000; vy += ay / kMass * dt * 1000;
  spin += torque / kInertia * dt;
  x += vx * dt; y += vy * dt;
  heading = wrapAngle(heading + spin * dt);

  // What the motion sensor feels as a knock: speed changes too quick to be the motors.
  slowVx_ += (vx - slowVx_) * dt / 0.03f; slowVy_ += (vy - slowVy_) * dt / 0.03f;
  jolt_ = std::max(jolt_, std::hypot(vx - slowVx_, vy - slowVy_) / 1000 / 0.03f / 9.81f);

  // A tyre past the edge, or the toy's middle: it has gone down the stairs.
  const float hx = -s * kTrack / 2, hy = c * kTrack / 2;
  if (overStairs(x, y) || overStairs(x + hx, y + hy) || overStairs(x - hx, y - hy)) fell = true;
}

// ---------------------------------------------------------------- what the toy senses

void World::sense() {
  const float n = opt_.sensorNoise;
  auto noise = [&]() { return (dice_.unit() + dice_.unit() + dice_.unit() - 1.5f) * 2; };   // about -3 to 3, mostly near 0
  auto at = [&](float fwd, float left) { return V2{x + fwd * cosf(heading) - left * sinf(heading), y + fwd * sinf(heading) + left * cosf(heading)}; };
  in.ms = ms_;
  in.countLeft = (int32_t)std::lround(turnsL_ / kMmPerCount);
  in.countRight = (int32_t)std::lround(turnsR_ / kMmPerCount);
  in.gyroZ = spin * 1.004f + gyroDrift_ + noise() * 0.006f * n;
  in.accel[0] = noise() * 0.02f; in.accel[1] = noise() * 0.02f; in.accel[2] = held ? 0.4f : 1 + noise() * 0.02f;
  in.jolt = jolt_ + std::fabs(noise()) * 0.03f * n;
  jolt_ = 0;

  // Front distance sensors: a cone each, so take the nearest of a few rays.
  static const float fx[3] = {46, 57, 46}, fy[3] = {40, 19.4f, -40};
  static const float fa[3] = {deg(41), 0, deg(-41)};
  for (int i = 0; i < 3; i++) {
    if ((ms_ / 20 + i) % 2) continue;                    // each one updates every other step
    const V2 p = at(fx[i], fy[i]);
    float d = 1300;
    for (int k = -2; k <= 2; k++) d = std::min(d, ray(p.x, p.y, heading + fa[i] + deg(k * 5.5f), 1300, true, false));
    d += noise() * (3 + d * 0.012f) * n;
    in.front[i] = d > 1200 || dice_.chance(0.01f * n) ? 2000 : std::max(0.0f, d);
  }
  // Drop sensors
  for (int i = 0; i < kDrops; i++) {
    if (deadDropSensor && i == 0) { in.dropAgeMs[i] = ms_ - dropAt_[i]; continue; }
    if ((ms_ / 20 + i) % 2 == 0) {
      const V2 p = at(kDropX[i], kDropY[i]);
      in.drop[i] = held ? 400 : overStairs(p.x, p.y) ? 190 + noise() * 6 : 15 + noise() * 3 * n;
      dropAt_[i] = ms_;
    }
    in.dropAgeMs[i] = ms_ - dropAt_[i];
  }

  // The dock's lights: which ones reach which finder.
  static const float bx[3] = {51.7f, 54.6f, 51.7f}, by[3] = {30.5f, -19.4f, -30.5f}, ba[3] = {deg(30.5f), 0, deg(-30.5f)};
  static const float lightOut[3] = {-81, -76, -81}, lightSide[3] = {-18, 0, 18}, lightAim[3] = {deg(-20), 0, deg(20)};
  // How far the light carries, compared with straight ahead. The nose looks out of a tunnel.
  auto carries = [](int light, float off) {
    if (light == 1) return off > deg(11.3f) ? 0.0f : std::sqrt(std::max(0.0f, off < deg(4.6f) ? 1 - 0.5f * off / deg(4.6f) : 0.5f - 0.5f * (off - deg(4.6f)) / deg(6.7f)));
    return std::max(std::exp(-0.3466f * (off / deg(10)) * (off / deg(10))), off < deg(50) ? 0.12f : 0.04f);
  };
  if (ms_ % 60 == 0) {
    for (int i = 0; i < 3; i++) {
      uint8_t bits = 0;
      const V2 p = at(bx[i], by[i]);
      for (int k = 0; k < 3; k++) {
        const V2 l = fromDock(lightOut[k], lightSide[k]);
        auto sees = [&](const V2& from, float reach) {                     // can this finder see light coming from there?
          const float d = std::hypot(p.x - from.x, p.y - from.y), a = atan2f(from.y - p.y, from.x - p.x);
          const float off = std::fabs(wrapAngle(a - heading - ba[i]));
          return off < deg(40) && d < reach * std::sqrt(cosf(off)) && ray(p.x, p.y, a, d, false, true) > d - 15;
        };
        const float offLight = std::fabs(wrapAngle(atan2f(p.y - l.y, p.x - l.x) - dockHeading - lightAim[k]));
        // Straight from the dock, or bounced off whatever that light shines on.
        const float aim = dockHeading + lightAim[k], far = ray(l.x, l.y, aim, 9000, false, true) - 20;
        const V2 spot{l.x + far * cosf(aim), l.y + far * sinf(aim)};
        const bool lit = sees(l, opt_.beaconRange * carries(k, offLight)) || (far < opt_.beaconRange && sees(spot, opt_.beaconRange * 0.15f));
        if (lit && dice_.chance(0.93f)) bits |= 1 << k;
      }
      if (dice_.chance(0.002f * n)) bits |= 1 << dice_.pick(3);           // a stray reflection
      in.beacon[i] = held ? 0 : bits;
    }
  }

  // On the pad? The coils have to line up within a few millimetres.
  const float c = cosf(dockHeading), s = sinf(dockHeading), dx = x - dock.x, dy = y - dock.y;
  const float o = dx * c + dy * s, side = -dx * s + dy * c;
  const float coilO = o - 28 * cosf(wrapAngle(heading - dockHeading - kPi)), coilS = side - 28 * sinf(wrapAngle(heading - dockHeading - kPi));
  parked = !held && std::hypot(coilO + 28, coilS) < 7;
  in.coilV = parked ? 5 + noise() * 0.03f : 0;
  in.batteryV = cellVolts(battery) - 0.06f * (std::fabs(out.motorLeft) + std::fabs(out.motorRight)) + noise() * 0.004f;

  in.heat = nullptr;
  if (ms_ % 260 == 0) { drawHeat(); in.heat = heat; }
}

void World::drawHeat() {
  const float room = 21, px = x + 59.5f * cosf(heading), py = y + 59.5f * sinf(heading);
  const float perCol = kHeatFovX / kHeatCols, perRow = kHeatFovY / kHeatRows;
  for (int col = 0; col < kHeatCols; col++) {
    const float a = heading + ((kHeatCols - 1) / 2.0f - col) * perCol;
    const float clear = ray(px, py, a, 9000, false, false);
    // Where this column crosses the cat, and how much of the column the cat fills.
    const float qx = cat.x - px, qy = cat.y - py, dist = std::max(120.0f, (float)std::hypot(qx, qy));
    const float turn = std::fabs(sinf(atan2f(qy, qx) - cat.heading));
    const float wide = cat.lying ? 330 : 150 + 230 * turn, tall = cat.lying ? 170 : 300;
    const float off = std::fabs(wrapAngle(atan2f(qy, qx) - a)) * dist;
    const float fill = useCat && dist < clear + 120 ? clampf((wide / 2 - off) / (perCol * dist) + 0.5f, 0, 1) : 0;
    // The heater on its wall, and warm sun on the floor.
    const float hx = heater.x - px, hy = heater.y - py, hd = std::hypot(hx, hy);
    const bool hot = hasHeater && std::fabs(wrapAngle(atan2f(hy, hx) - a)) * hd < 300 && hd < clear + 60;
    for (int row = 0; row < kHeatRows; row++) {
      const float up = ((kHeatRows - 1) / 2.0f - row) * perRow;
      float t = room;
      if (hot && tanf(up) * hd + 36 < 600) t = 47;
      if (up < 0) {
        const float g = 36 / tanf(-up), gx = px + g * cosf(a), gy = py + g * sinf(a);
        if (g < clear && gx > sun.x0 && gx < sun.x1 && gy > sun.y0 && gy < sun.y1) t = room + 3.2f;
      }
      if (fill > 0) {
        const float h = tanf(up) * dist + 36, edge = perRow * dist;
        const float f = fill * clampf((tall - h) / edge + 0.5f, 0, 1) * clampf(h / edge + 0.5f, 0, 1);
        t += (room + 8.5f - t) * f;
      }
      heat[row * kHeatCols + col] = t + (dice_.unit() + dice_.unit() - 1) * 0.8f * opt_.sensorNoise;
    }
  }
}

// ---------------------------------------------------------------- the cat

void World::moveCat(float dt) {
  const float dx = x - cat.x, dy = y - cat.y, d = std::hypot(dx, dy);
  const bool performing = brain.mode() == Mode::Play && std::string(brain.doing()) == "playing";
  if (performing && d < 2500 && !held) {
    // A move it likes wakes it up. One it has seen too often does less and less.
    const float fun = cat.likes(brain.lastMove()) * (1 - 0.6f * cat.bored);
    cat.excitement += (fun * 1.05f - cat.excitement) * dt * (fun > cat.excitement ? 0.55f : 0.10f);
    cat.bored = std::min(1.0f, cat.bored + dt * 0.004f);
  } else {
    cat.excitement -= cat.excitement * dt * 0.09f;
    cat.bored = std::max(0.0f, cat.bored - dt * 0.0015f);
  }
  const float e = cat.excitement;
  cat.swatIn -= dt;
  cat.speed = 0;
  auto walk = [&](float gx, float gy, float v) {
    const float a = atan2f(gy - cat.y, gx - cat.x);
    cat.heading = wrapAngle(cat.heading + clampf(wrapAngle(a - cat.heading), -4 * dt, 4 * dt));
    const float nx = cat.x + cosf(a) * v * dt, ny = cat.y + sinf(a) * v * dt;
    bool ok = !overStairs(nx, ny);
    for (const Wall& w : walls) {
      const float ex = w.b.x - w.a.x, ey = w.b.y - w.a.y, l2 = ex * ex + ey * ey;
      const float u = l2 > 0 ? clampf(((nx - w.a.x) * ex + (ny - w.a.y) * ey) / l2, 0, 1) : 0;
      ok = ok && std::hypot(nx - w.a.x - u * ex, ny - w.a.y - u * ey) > 120;
    }
    if (ok) { cat.x = nx; cat.y = ny; cat.speed = v; } else cat.walking = false;
  };
  if (e > 0.42f && d < 2600) {                           // hunting: creep up and swat
    cat.lying = false; cat.walking = false;
    if (d > 260) walk(x, y, 250 + 700 * e);
    else {
      cat.heading = wrapAngle(cat.heading + clampf(wrapAngle(atan2f(dy, dx) - cat.heading), -5 * dt, 5 * dt));
      if (cat.swatIn <= 0 && !held) {
        cat.swatIn = dice_.range(0.6f, 1.9f) / (0.5f + e);
        cat.swats++;
        const float a = atan2f(dy, dx) + dice_.range(-0.8f, 0.8f), f = dice_.range(4, 11);
        kick_ = 0.022f; kickX_ = f * cosf(a); kickY_ = f * sinf(a);
      }
    }
  } else if (e > 0.16f && d < 2600) {                    // watching
    cat.lying = false;
    cat.heading = wrapAngle(cat.heading + clampf(wrapAngle(atan2f(dy, dx) - cat.heading), -2 * dt, 2 * dt));
  } else if (cat.walking) {                              // off to another favourite spot
    walk(cat.goX, cat.goY, 350);
    if (std::hypot(cat.goX - cat.x, cat.goY - cat.y) < 60) { cat.walking = false; cat.wanderIn = dice_.range(150, 500); }
  } else {
    cat.wanderIn -= dt;
    if (cat.wanderIn < 0) { const V2 g = catSpots[dice_.pick((int)catSpots.size())]; cat.goX = g.x; cat.goY = g.y; cat.walking = true; cat.lying = false; cat.wanderIn = 300; }
    else cat.lying = true;
  }
}

void World::step(float secs) {
  constexpr float kTick = 0.001f;
  for (int left = (int)std::lround(secs * 50); left > 0; left--) {
    for (int i = 0; i < 20; i++) physics(kTick);
    ms_ += 20;
    seconds += 0.02;
    if (useCat) moveCat(0.02f);
    if (parked) battery = std::min(1.0f, battery + 0.02f / 3600 / 5.5f);
    else battery = std::max(0.0f, battery - 0.02f / 3600 * drainPerHour);
    sense();
    if (board) board(*this);                             // through the real wiring and driver code
    else brain.step(in, out);
    if (out.sound != Sound::None) newSound = out.sound;
  }
}
