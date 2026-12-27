#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>
using namespace std;
using U = uint32_t;
constexpr float pi = 3.14159265f, tau = 2 * pi;
constexpr float elevation = .61547971f, groundScale = .577350269f;
float sat(float v) {
    return clamp(v, 0.f, 1.f);
}
float mix(float a, float b, float t) {
    return a + (b - a) * t;
}
float ease(float x) {
    x = sat(x);
    return x * x * (3 - 2 * x);
}
float ramp(float a, float b, float x) {
    return ease((x - a) / (b - a));
}
struct V {
    float x = 0, y = 0, z = 0;
    V operator+(V v) const { return {x + v.x, y + v.y, z + v.z}; }
    V operator-(V v) const { return {x - v.x, y - v.y, z - v.z}; }
    V operator*(float f) const { return {x * f, y * f, z * f}; }
    V mul(V v) const { return {x * v.x, y * v.y, z * v.z}; }
    float dot(V v) const { return x * v.x + y * v.y + z * v.z; }
    float len() const { return sqrtf(dot(*this)); }
    V unit() const { return *this * (1 / max(.00001f, len())); }
    V cross(V v) const { return {y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x}; }
};
V blend(V a, V b, float t) {
    return a + (b - a) * t;
}
struct Rot {
    float s, c;
    Rot(float a) : s(sinf(a)), c(cosf(a)) {}
    V yaw(V v) const { return {v.x * c + v.z * s, v.y, v.z * c - v.x * s}; }
    V pitch(V v) const { return {v.x, v.y * c - v.z * s, v.z * c + v.y * s}; }
    V roll(V v) const { return {v.x * c - v.y * s, v.y * c + v.x * s, v.z}; }
};
struct Skin {
    U fur, mark, eyes;
    int pattern;
    bool pupil;
    bool operator==(const Skin &b) const {
        return fur == b.fur && mark == b.mark && eyes == b.eyes && pattern == b.pattern &&
               pupil == b.pupil;
    }
};
constexpr Skin skins[] = {{0xfff9ef, 0xcbbaa4, 0x55cb84, 0, true},
                          {0x0d0d13, 0x383740, 0xf5cd72, 0, true},
                          {0xf5a552, 0xbd5c28, 0x89d25c, 1, true},
                          {0xb2b1b8, 0x615e70, 0xffc144, 1, true},
                          {0xf7e8d1, 0x644338, 0x62baff, 2, true}};
constexpr const wchar_t *names[] = {L"White", L"Black", L"Ginger", L"Gray Tabby", L"Colorpoint"};
constexpr const wchar_t *patterns[] = {L"Solid", L"Stripes", L"Colorpoint"};
int preset(Skin s) {
    for (int i = 0; i < 5; i++)
        if (s == skins[i])
            return i;
    return -1;
}
struct Config {
    Skin skin = skins[0];
    int size = 1;
};
constexpr float sizes[] = {25, 34, 46, 60};
enum Act {
    Idle,
    Walk,
    Corner,
    Nap,
    Zoom,
    Stalk,
    Chase,
    Jump,
    Bat,
    Rest,
    Sit,
    Stretch,
    Dig,
    Wash,
    Spin
};
struct Box {
    float l, t, r, b, scale, hz = 60;
};
struct Pose {
    V head, body, foot[4], tail[4];
    float pitch = 0, roll = 0, look = 0, yaw = 0, eyes = 1, ear[2]{}, wash = 0, back = 0, front = 0;
};
struct Brain {
    mt19937 gen;
    Brain(unsigned seed) : gen(seed) { nextEar = rnd(8, 22); }
    float rnd(float a, float b) { return mix(a, b, generate_canonical<float, 24>(gen)); }
    V pos{}, target{}, start{};
    Act act = Idle, last = Idle;
    double time = 0, cool = 0, hunt = 90, race = 120, nextEar = 0;
    float age = 0, dur = 2, edge = 0, lift = 0, angle = 0;
    float earAge = 1, blink = 2, phase = 0, tailSide = 1;
    int ear = 0, dir = 0, laps = 0;
    vector<double> flips;
    Pose old{}, pose{};
    bool initialized = false, tracking = false;
    void go(Act s, float d = 0) {
        old = pose;
        act = s;
        age = 0;
        dur = d;
        lift = 0;
    }
    // Convert a screen direction to an azimuth on the foreshortened ground.
    void faceDelta(V d) {
        if (d.dot(d) > .0001f)
            angle = atan2f(d.x * groundScale, d.y);
    }
    float turnStep(float dt) const {
        float limit = dt * (act == Walk ? 14.f : 21.f);
        return clamp(remainderf(angle - pose.yaw, tau), -limit, limit);
    }
    bool shake(float x, float scale) {
        if (!tracking) {
            tracking = true;
            edge = x;
        }
        float d = x - edge;
        if (dir * d > 0)
            edge = x;
        else if (abs(d) > 60 * scale) {
            dir = d > 0 ? 1 : -1;
            edge = x;
            flips.push_back(time);
        }
        while (!flips.empty() && time - flips.front() > 1.2f)
            flips.erase(flips.begin());
        return flips.size() >= 4;
    }
    static V fit(V p, Box b, float unit) {
        float m = min((b.r - b.l) * .45f, unit * b.scale * 1.51f);
        return {clamp(p.x, b.l + m, b.r - m),
                clamp(p.y, b.t + min((b.b - b.t) * .7f, unit * b.scale * 2.35f),
                      b.b - unit * b.scale * .67f)};
    }
    static Box nearBox(V p, const vector<Box> &screens) {
        float best = 1e20f;
        Box result = screens[0];
        for (auto b : screens) {
            V v = p - V{clamp(p.x, b.l, b.r), clamp(p.y, b.t, b.b)};
            if (v.dot(v) < best) {
                best = v.dot(v);
                result = b;
            }
        }
        return result;
    }
    void step(float dt, V cursor, const vector<Box> &displays, bool away, float unit) {
        time += dt;
        age += dt;
        Box b = nearBox(pos, displays);
        float q = b.scale * unit / 34;
        auto move = [&](V to, float speed) {
            V d = to - pos;
            float n = d.len();
            if (n > .01f) {
                faceDelta(d);
                // Finish a sharp turn before pushing off, including a U-turn at a screen edge.
                if (abs(remainderf(angle - pose.yaw - turnStep(dt), tau)) > .001f)
                    return 1e9f;
                pos = pos + d * min(1.f, speed * dt * q / n);
            }
            return n / q;
        };
        if (shake(cursor.x, b.scale) && !away && (act < Stalk || act > Bat) && time > cool)
            go(Stalk, .8f);
        if (away && act != Corner && act != Nap) {
            target = fit({pos.x < (b.l + b.r) / 2 ? b.l : b.r, b.b}, b, unit);
            go(Corner);
        } else if (!away && (act == Corner || act == Nap))
            go(Idle, 1.8f);
        switch (act) {
        case Idle:
            angle = pose.yaw;
            pos = fit(pos, b, unit);
            if (age > dur) {
                float r = rnd(0, 1);
                if (r < .08f && time > hunt)
                    go(Stalk, 1);
                else if (r < .34f && time > race) {
                    race = time + 240;
                    laps = 3;
                    target = pos;
                    go(Zoom);
                } else if (r < .5f) {
                    constexpr float durations[] = {6, 8, 2.9f, 3.5f, 4.6f, 2.6f};
                    int i;
                    do {
                        i = int(gen() % 6);
                    } while (i + Rest == last);
                    last = Act(i + Rest);
                    go(last, durations[i]);
                } else {
                    Box a = rnd(0, 1) < .3f ? displays[gen() % displays.size()] : b;
                    target =
                        fit((a.l == b.l && a.t == b.t) ? pos + V{rnd(-500, 500) * q, rnd(-250, 250) * q}
                                                       : V{rnd(a.l, a.r), rnd(a.t, a.b)},
                            a, unit);
                    faceDelta(target - pos);
                    go(Walk);
                }
            }
            break;
        case Walk:
            if (move(target, 58) < 3)
                go(Idle, rnd(2, 7));
            break;
        case Zoom:
            if (move(target, 330) < 5) {
                if (laps-- > 0)
                    target = fit({rnd(b.l, b.r), pos.y + rnd(-120, 120) * q}, b, unit);
                else
                    go(Idle, 3);
            }
            break;
        case Corner:
            if (move(target, 220) < 3)
                go(Nap);
            break;
        case Nap:
            angle = 0;
            break;
        case Stalk:
            faceDelta(cursor - pos);
            if (age > dur)
                go(Chase);
            break;
        case Chase: {
            V d = cursor - pos;
            float reach = V{d.x, d.y / groundScale}.len();
            // Stop one paw length short along the approach ray, never off to the side.
            V aim = fit(pos + d * max(0.f, 1 - 28 * q / max(.001f, reach)), nearBox(cursor, displays),
                        unit);
            if (move(aim, 300) < 64) {
                start = pos;
                target = aim;
                faceDelta((target - start).len() > .5f ? target - start : d);
                go(Jump, .46f);
            } else if (age > 9) {
                cool = time + 6;
                hunt = time + 150;
                go(Idle, 2);
            }
        } break;
        case Jump: {
            float k = sat(age / dur);
            pos = blend(start, target, k);
            lift = sin(pi * k) * 40 * q;
            if (k >= 1)
                go(Bat, 1.05f);
        } break;
        case Bat:
            if ((cursor - pos).len() > 3 * q)
                faceDelta(cursor - pos);
            if (age > dur || (cursor - pos).len() > 62 * q) {
                cool = time + 5;
                hunt = time + 150;
                go(Idle, 2);
            }
            break;
        default:
            if (age > dur)
                go(Idle, rnd(1, 4));
            break;
        }
        animate(dt);
    }
    // Continuous gait and facial clocks are independent of frame rate.
    void animate(float dt) {
        bool run = act == Chase || act == Zoom || act == Corner,
             walk = act == Walk || run || act == Spin;
        float t = float(fmod(time, 200.0 * 3.141592653589793)), a = age, breath = sin(t * 2.65f),
              wave = sin(t * 1.7f);
        if ((blink -= dt) < -.19f)
            blink = rnd(2.6f, 6.2f);
        earAge += dt;
        if (time >= nextEar) {
            nextEar = time + rnd(8, 22);
            ear = gen() & 1;
            earAge = act == Nap ? 1.f : 0.f;
        }
        Pose p;
        p.eyes = 1 - ramp(0, .075f, -blink) * (1 - ramp(.09f, .19f, -blink));
        if (earAge < .22f)
            p.ear[ear] = sin(pi * earAge / .22f) * sin(tau * earAge / .22f) * .38f;
        bool directed = act == Walk || run || act == Stalk || act == Jump || act == Bat;
        p.yaw = directed ? remainderf(pose.yaw + turnStep(dt), tau) : 0;
        if (act == Idle)
            p.yaw = (sinf(old.yaw) > 0 ? 1 : -1) * pi / 4 + .027f * wave;
        p.head = {.012f * wave, 1.235f + .019f * breath, .456f};
        p.roll = .062f * sin(t * .89f);
        p.pitch = directed ? -.24f : -.32f;
        p.look = directed ? 0 : -p.yaw * .285f + .055f * sin(t * .72f);
        p.body.y = .009f * breath;
        float sw = sin(t * 2.25f), flutter = sin(t * 2.25f - 1);
        p.tail[0] = {0, .82f, -.7f};
        p.tail[1] = {.055f * sw, 1.19f, -.98f};
        p.tail[2] = {.12f * sw, 1.64f, -1.05f};
        p.tail[3] = {.19f * flutter, 1.92f + .054f * sw, -.817f};
        if (walk) {
            phase = fmodf(phase + dt * tau * (run ? 2.95f : act == Spin ? 2.3f : 1.55f), tau);
            float bounce = -cos(phase * 2);
            p.body.y += (run ? .058f : .024f) * (1 + bounce);
            p.body.x = .029f * sin(phase);
            p.head.y += p.body.y * .76f;
            p.head.x += p.body.x;
            p.roll = .045f * sin(phase - .4f);
            for (int i = 0; i < 4; i++) {
                float f = phase + (i == 1 || i == 2 ? pi : 0) + (i > 1 ? .46f : 0);
                // Keep the planted half of each stride on the floor.
                float up = max(0.f, sinf(f)), stride = -cos(f);
                // Keep room between the front and back feet when they pass in profile.
                bool inward = i < 2 ? stride < 0 : stride > 0;
                float length = run ? (inward ? .244f : .374f) : .247f;
                p.foot[i] = {0, up * up * (run ? .212f : .142f), stride * length};
            }
            if (run) {
                p.head.y -= .088f;
                p.head.z += .08f;
                p.tail[2].y -= .36f;
                p.tail[3].y -= .47f;
                p.tail[3].z -= .45f;
            }
            if (act == Spin) {
                p.yaw = tau * 2 * ease(a / dur);
                p.look = .32f;
                p.roll = .15f;
                p.tail[3].x = 1.03f;
            }
        }
        bool sit = act == Sit || act == Wash, low = act == Rest || act == Nap;
        if (sit || low) {
            p.yaw = .73f;
            p.look = -.3f;
            p.back = -.295f;
            p.tail[1] = {-.51f, .17f, -.99f};
            p.tail[2] = {-1.05f, .115f, -.3f};
            p.tail[3] = {-.7f + .07f * sw, .106f, .35f + .1f * flutter};
            for (int i = 2; i < 4; i++)
                p.foot[i] = {i == 2 ? -.07f : .07f, 0, .365f};
            if (sit) {
                p.front = .04f;
                p.head.y += .055f;
                p.head.z -= .16f;
                p.roll += .096f * sin(t * 1.3f);
            } else {
                p.front = -.3f;
                p.head.y -= .37f;
                p.head.z += .085f;
                for (int i = 0; i < 2; i++)
                    p.foot[i] = {i == 0 ? -.033f : .033f, 0, .45f};
                if (act == Nap) {
                    p.yaw = .61f;
                    p.head.y -= .198f;
                    p.roll = .19f;
                    p.pitch = -.23f;
                    p.eyes = 0;
                    p.head.x = -.08f;
                    p.tail[2] = {-1.13f, .106f, .41f};
                    p.tail[3] = {-.3f + .042f * wave, .104f, 1.02f};
                }
            }
            if (act == Wash) {
                float w = (1 + sinf(a * 8)) * .5f;
                p.eyes = 0;
                p.head.y -= .16f + .065f * w;
                p.pitch = -.16f;
                p.roll = -.19f + .09f * w;
                p.foot[1] = {.15f - .12f * w, .575f + .30f * w, .52f};
                p.wash = 1;
            }
        }
        if (act == Stretch || act == Dig) {
            p.yaw = .94f;
            p.look = -.26f;
            p.front = act == Dig ? -.17f : -.315f;
            p.back = .08f;
            p.head.y -= act == Dig ? .31f : .49f;
            p.head.z += .16f;
            if (act == Stretch) {
                p.eyes = 0;
                p.pitch = -.29f;
                p.foot[0].z = p.foot[1].z = .53f + .065f * wave;
                p.foot[2].z = p.foot[3].z = -.14f;
            } else {
                p.pitch = -.03f + .076f * sin(a * 16);
                p.look = -.39f;
                for (int i = 0; i < 2; i++)
                    p.foot[i] = {0, .16f * max(0.f, cosf(17 * a + i * pi)),
                                 .24f + .28f * sinf(17 * a + i * pi)};
            }
        }
        if (act == Stalk || act == Bat) {
            p.front = -.235f;
            p.back = -.105f;
            p.head.y -= .263f;
            p.pitch = .035f;
            p.body.x = .045f * sin(t * 18);
            p.tail[3].x += .2f * sin(t * 10);
            if (act == Bat) {
                float u = a / .35f;
                int i = int(u) % 2;
                u -= floorf(u);
                float hit = ramp(.15f, .52f, u) * (1 - ramp(.61f, 1, u));
                p.foot[i] = {(i ? -1 : 1) * .12f * hit, .39f * sin(pi * ramp(0, .58f, u)), .57f * hit};
                p.head.z += .13f * hit;
                p.roll = (i ? 1 : -1) * .07f * hit;
                p.pitch += hit * .18f;
            }
        }
        if (act == Jump) {
            float u = sat(a / dur), k = sin(pi * u);
            p.head.z += .2f * k;
            p.head.y += .16f - .37f * u;
            p.pitch = -.39f + .52f * u;
            p.front = .16f - .35f * u;
            p.back = -p.front;
            for (int i = 0; i < 4; i++)
                p.foot[i] = {0, .12f * k, (i < 2 ? .55f : -.43f) * k};
        }
        if (directed) {
            // As the cat runs away, swing the tail clear of the ears.
            float away = ramp(-.18f, -.89f, cosf(p.yaw));
            float dx = sin(p.yaw);
            if (abs(dx) > .09f)
                tailSide += (copysignf(1, dx) - tailSide) * (1 - expf(-dt * 20));
            float sweep = away * tailSide * (1 + .26f * ramp(.45f, 0, abs(dx)));
            p.tail[1].x += .48f * sweep;
            p.tail[2].x += .96f * sweep;
            p.tail[3].x += .79f * sweep;
            p.tail[1].y -= .25f * away;
            p.tail[3].y += .27f * away;
            p.pitch += .33f * away;
            float front = ramp(.76f, .99f, cosf(p.yaw));
            p.tail[2].x -= .37f * front * tailSide;
            p.tail[3].x -= .66f * front * tailSide;
            p.look = clamp(remainderf(angle - p.yaw, tau), -.22f, .22f);
        } else if (act != Spin)
            p.roll -= .17f * p.yaw;
        // Interpolate from the actual last frame, including interrupted actions.
        float k = initialized ? ease(a / (act == Jump || act == Bat ? .115f
                                          : walk                    ? .215f
                                          : act == Nap              ? .73f
                                                                    : .4f))
                              : 1;
        if (!initialized)
            old = p;
        initialized = true;
        if (k < 1) {
            p.head = blend(old.head, p.head, k);
            p.body = blend(old.body, p.body, k);
            for (int i = 0; i < 4; i++) {
                p.foot[i] = blend(old.foot[i], p.foot[i], k);
                p.tail[i] = blend(old.tail[i], p.tail[i], k);
            }
            p.pitch = mix(old.pitch, p.pitch, k);
            p.roll = mix(old.roll, p.roll, k);
            if (!directed) {
                p.look = mix(old.look, p.look, k);
                p.yaw = old.yaw + remainderf(p.yaw - old.yaw, tau) * k;
            }
            p.front = mix(old.front, p.front, k);
            p.back = mix(old.back, p.back, k);
            p.wash = mix(old.wash, p.wash, k);
            if (act == Nap || act == Stretch || act == Wash || old.eyes < .02f)
                p.eyes = mix(old.eyes, p.eyes, k);
        }
        pose = p;
    }
};
