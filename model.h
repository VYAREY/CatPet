#pragma once
#include "motion.h"
V rgb(U c) {
    return {float(c >> 16 & 255), float(c >> 8 & 255), float(c & 255)};
}
U pack(V c) {
    return 0xff000000 | (U(clamp(c.x, 0.f, 255.f)) << 16) | (U(clamp(c.y, 0.f, 255.f)) << 8) |
           U(clamp(c.z, 0.f, 255.f));
}
float join(float a, float b, float k) {
    float h = max(k - abs(a - b), 0.f);
    return min(a, b) - .25f * h * h / k;
}
float oval(V p, V r) {
    return (V{p.x / r.x, p.y / r.y, p.z / r.z}.len() - 1) * min({r.x, r.y, r.z});
}
float bone(V p, V a, V b, float r, float s) {
    V d = b - a;
    float k = sat((p - a).dot(d) / d.dot(d));
    return (p - a - d * k).len() - mix(r, s, k);
}
float face(V p) {
    p.x = abs(p.x);
    float ear = bone({p.x, p.y, p.z * 1.35f}, {.289f, .252f, 0}, {.385f, .65f, -.033f}, .247f, .085f);
    return join(oval(p, {.555f * (1 - .19f * p.y), .46f, .46f}), ear, .103f);
}
float bodyField(V p) {
    p.x = abs(p.x);
    float torso = join(oval(p - V{0, .723f, -.146f}, {.36f, .345f, .647f}),
                       oval(p - V{0, .804f, .224f}, {.34f, .383f, .349f}), .195f);
    float hip = oval(p - V{.12f, .605f, -.456f}, {.29f, .37f, .326f});
    float chest = join(torso, hip, .172f);
    for (int i = 0; i < 2; i++) {
        // A single continuous taper, rounded at the floor without a separate paw pad.
        float r = i ? .178f : .161f;
        V root = {i ? .219f : .203f, .535f, i ? -.48f : .278f};
        V d = p - root;
        float t = d.y / (d.y > 0 ? r : .537f);
        float leg = (sqrtf((d.x * d.x + d.z * d.z) / (r * r) + t * t * (.64f + .36f * t * t)) - 1) * r;
        chest = join(chest, leg, i ? .135f : .145f);
    }
    return chest;
}
struct Node {
    V p;
    float skin, foot;
    int idx;
};
struct Tri {
    int a, b, c;
};
struct Mesh {
    vector<Node> nodes;
    vector<Tri> tris;
    template <class F> void build(F field, bool head) {
        // Surface nets. All feet and shoulders share vertices with the trunk.
        constexpr int N = 48, D[] = {1, N, N * N};
        constexpr float step = .041f;
        vector<float> f(N * N * N);
        vector<int> idx(f.size(), -1);
        auto at = [=](int n) {
            int row = n / N % N;
            // Put extra rings near the toes for a smooth tip at every scale.
            float y = head       ? row * step - .812f
                      : row < 10 ? row * .018f - .063f
                                 : (row - 10) * step + .117f;
            return V{(n % N - 23.5f) * step, y, n / (N * N) * step - .994f};
        };
        for (int n = 0; n < int(f.size()); n++)
            f[n] = field(at(n));
        for (int n = 0; n < int(f.size()) - N * N; n++) {
            if (n % N == N - 1 || n / N % N == N - 1)
                continue;
            V sum{};
            int count = 0;
            for (int a = 0; a < 8; a++)
                for (int j = 0; j < 3; j++) {
                    if (a & (1 << j))
                        continue;
                    int u = n + (a & 1) + ((a >> 1) & 1) * N + (a >> 2) * N * N, w = u + D[j];
                    if ((f[u] < 0) == (f[w] < 0))
                        continue;
                    sum = sum + blend(at(u), at(w), f[u] / (f[u] - f[w]));
                    count++;
                }
            if (!count)
                continue;
            V p = sum * (1.f / count);
            idx[n] = int(nodes.size());
            float x = abs(p.x);
            Node o{p};
            if (head) {
                o.idx = p.x > 0;
                o.skin = ramp(.23f, .58f, p.y) * ramp(.12f, .34f, x);
            } else {
                o.idx = (p.x > 0) + (p.z < -.12f ? 2 : 0);
                // Linear along the lower leg so a stride does not kink its silhouette.
                float h = max(0.f, .69f - p.y);
                float weight = h < .16f ? h * h / .32f : (h - .08f);
                o.skin =
                    min(1.f, weight / .61f) * ramp(.0f, .045f, x) * ramp(.005f, .126f, abs(p.z + .12f));
                o.foot = ramp(-.48f, .25f, p.z);
            }
            nodes.push_back(o);
            for (int j = 0; j < 3; j++) {
                if ((f[n] < 0) == (f[n + D[j]] < 0))
                    continue;
                int u = D[(j + 1) % 3], v = D[(j + 2) % 3];
                int a = idx[n], b = idx[n - u], c = idx[n - u - v], d = idx[n - v];
                if (min({b, c, d}) < 0)
                    continue;
                if (f[n] > 0)
                    swap(b, d);
                tris.push_back({a, b, c});
                tris.push_back({a, c, d});
            }
        }
    }
    Mesh(bool head) { build(head ? face : bodyField, head); }
};
struct Pt {
    V p, col;
};
struct Painter {
    Mesh body{false}, head{true};
    vector<Pt> pts;
    vector<float> depth;
    vector<U> image, out;
    Skin coat{};
    int part = 0;
    U inner = 0;
    // Evaluate the pattern in bind space per sample, keeping the edges crisp.
    U material(V p) const {
        float x = abs(p.x);
        bool marked = false;
        if (part == 2) {
            if (p.y > .26f && p.z > .008f &&
                bone({x, p.y, 0}, {.322f, .38f, 0}, {.378f, .598f, 0}, .105f, .029f) < 0)
                return inner;
            if (coat.pattern == 1 && p.z > .075f) {
                float u = x > .075f ? x - .145f : x;
                marked = abs(u) < .04f * ramp(.174f, .36f, p.y - .35f * x);
            }
            if (coat.pattern == 2)
                marked = p.y > .391f || (p.z > 0 && V{p.x * .82f, p.y + .065f, 0}.len() < .381f);
        } else if (coat.pattern == 1) {
            float band = abs(remainderf(p.z - .12f + .21f * p.x * p.x, .25f));
            marked = band < .058f * ramp(.67f, .94f, p.y);
        } else if (coat.pattern == 2)
            marked = p.y < .245f;
        return 0xff000000 | (marked ? coat.mark : coat.fur);
    }
    vector<uint64_t> sums;
    int n = 0, ss = 0, w = 0;
    float zoom = 0, ground = 0, origin = 0;
    Rot view{elevation}, yaw{0}, tilt{0}, roll{0}, look{0};
    V center;
    Pt project(V p, V color) const {
        V v = view.pitch(yaw.yaw(p));
        return {{origin + zoom * v.x, ground - zoom * v.y, v.z}, color};
    }
    V headDir(V p) const {
        p.x *= .95f;
        return look.yaw(roll.roll(tilt.pitch(p)));
    }
    void tri(Pt a, Pt b, Pt c, bool cull = false) {
        V d = b.p - a.p, e = c.p - a.p;
        float det = d.x * e.y - d.y * e.x;
        if ((cull && det >= 0) || abs(det) < .00001f)
            return;
        int l = max(0, int(ceilf(min({a.p.x, b.p.x, c.p.x})))),
            r = min(w - 1, int(max({a.p.x, b.p.x, c.p.x})));
        int t = max(0, int(ceilf(min({a.p.y, b.p.y, c.p.y})))),
            bottom = min(w - 1, int(max({a.p.y, b.p.y, c.p.y})));
        if (l > r || t > bottom)
            return;
        float k = 1 / det;
        V dc = b.col - a.col, ec = c.col - a.col;
        for (int y = t; y <= bottom; y++) {
            float dx = l - a.p.x, dy = y - a.p.y;
            float u = (dx * e.y - dy * e.x) * k, v = (dy * d.x - dx * d.y) * k;
            for (int x = l; x <= r; x++, u += e.y * k, v -= d.y * k) {
                if (u < -.0001f || v < -.0001f || u + v > 1.0001f)
                    continue;
                int i = y * w + x;
                float z = a.p.z + d.z * u + e.z * v;
                if (z > depth[i]) {
                    depth[i] = z;
                    V value = a.col + dc * u + ec * v;
                    image[i] = part == 1 || part == 2 ? material(value) : pack(value);
                }
            }
        }
    }
    void mesh(Mesh &m, bool isHead, const Pose &a) {
        pts.clear();
        part = isHead ? 2 : 1;
        for (auto &o : m.nodes) {
            V p = o.p;
            if (isHead) {
                float twist = a.ear[o.idx] * o.skin;
                p.y -= abs(twist) * .21f;
                p.x += (o.idx ? 1 : -1) * twist * .24f;
                p.z += twist * .33f;
                p = center + headDir(p);
            } else {
                V delta = a.body + V{0, mix(a.back, a.front, o.foot), 0};
                V move = a.foot[o.idx];
                if (o.idx == 1 && a.wash > 0) {
                    float k = a.wash * o.skin;
                    V pivot{.202f, .11f, .27f};
                    Rot wrist(-1.92f * k);
                    V v = p - pivot;
                    move = move + (wrist.pitch(v) - v) * o.skin;
                    move.x += a.wash * .084f * sin(pi * o.skin);
                }
                if (o.skin > .05f && a.wash < 1) {
                    // Tilt the cross section with the leg. This avoids stretching the toes into points.
                    float dz = move.z - delta.z, dy = max(.08f, .61f + delta.y - move.y);
                    float inv = 1 / sqrtf(dz * dz + dy * dy);
                    float across =
                        (p.z - (o.idx < 2 ? .278f : -.48f)) * ramp(.06f, .6f, o.skin) * (1 - a.wash);
                    p.y += dz * inv * across;
                    p.z += (dy * inv - 1) * across;
                }
                // Tuck the belly up between extended front legs.
                delta.y += max(0.f, -a.front) * .37f * o.foot * (1 - ramp(.35f, .71f, p.y));
                p = p + blend(delta, move, o.skin);
            }
            pts.push_back(project(p, o.p));
        }
        for (auto f : m.tris)
            tri(pts[f.a], pts[f.b], pts[f.c], true);
    }
    void tail(const Pose &a, Skin skin) {
        constexpr int K = 14;
        Pt ring[2][K];
        V oldN{1, 0, 0};
        auto &b = a.tail;
        V root = b[0] + a.body + V{0, a.back, 0};
        for (int i = 0; i <= 40; i++) {
            float t = min(1.f, i / 36.f), u = 1 - t;
            V p = root * (u * u * u) + b[1] * (3 * t * u * u) + b[2] * (3 * t * t * u) +
                  b[3] * (t * t * t);
            V dir = ((b[1] - root) * (u * u) + (b[2] - b[1]) * (2 * u * t) + (b[3] - b[2]) * (t * t))
                        .unit();
            V y = dir.cross(oldN).unit(), x = y.cross(dir);
            oldN = x;
            float end = max(0, i - 36) * pi / 8, rad = .089f - .047f * t * t;
            V color = rgb(skin.pattern == 2 || (skin.pattern == 1 && i / 5 % 2) ? skin.mark : skin.fur);
            for (int j = 0; j < K; j++) {
                V normal =
                    (x * cosf(tau * j / K) + y * sinf(tau * j / K)) * cosf(end) + dir * sinf(end);
                ring[i % 2][j] = project(p + normal * rad, color);
            }
            if (i)
                for (int j = 0; j < K; j++) {
                    int m = (j + 1) % K;
                    auto h = ring[i % 2], g = ring[1 - i % 2];
                    tri(g[j], g[m], h[j]);
                    tri(g[m], h[m], h[j]);
                }
        }
    }
    // Small face markings conform to the curved forehead and cheeks.
    Pt dot(float x, float y, float dz, V color) {
        float xx = x / (.555f * (1 - .19f * y));
        float z = .46f * sqrtf(max(0.f, 1 - xx * xx - y * y / (.46f * .46f))) + dz;
        return project(center + headDir({x, y, z}), color);
    }
    void disc(float x, float y, float rx, float ry, float dz, U color) {
        Pt last{}, c = dot(x, y, dz, rgb(color));
        for (int i = 0; i <= 24; i++) {
            float ang = tau * i / 24;
            Pt next = dot(x + rx * cosf(ang), y + ry * sinf(ang), dz, rgb(color));
            if (i)
                tri(c, last, next);
            last = next;
        }
    }
    void facePaint(float open, Skin skin) {
        U ink = skin.pattern == 2 || rgb(skin.fur).y < 90 ? 0xffddbc : 0x493641;
        for (float sign : {-1.f, 1.f}) {
            V normal = view.pitch(yaw.yaw(headDir({sign * .41f, -.04f, .91f})));
            if (normal.z < -.16f)
                continue;
            float x = sign * .226f, y = -.037f;
            if (open > .135f) {
                disc(x, y, .16f, .165f * open, .009f, 0x29232b);
                disc(x, y, .147f, .152f * open, .015f, skin.eyes);
                if (skin.pupil)
                    disc(x - sign * .012f, y - .003f * open, .099f, .111f * open, .024f, 0x08080c);
            } else
                for (int i = -10; i <= 10; i++)
                    disc(x + i * .012f, y + i * i * .0005f, .016f, .016f, .012f, ink);
        }
    }
    // Supersampled, premultiplied BGRA, suitable for UpdateLayeredWindow.
    void render(const Pose &a, Skin skin, int side, float scale, int samples, float fx = 0,
                float fy = 0) {
        n = side;
        ss = samples;
        w = n * ss;
        zoom = scale * ss;
        ground = w * .5f + .901f * zoom + fy * ss;
        origin = w * .5f + fx * ss;
        depth.assign(w * w, -10);
        image.assign(w * w, 0);
        out.assign(n * n, 0);
        sums.assign(n * n, 0);
        center = a.head;
        yaw = Rot(a.yaw);
        tilt = Rot(a.pitch);
        roll = Rot(a.roll);
        look = Rot(a.look);
        coat = skin;
        V ear = rgb(skin.pattern == 2 ? skin.mark : skin.fur);
        inner = pack(ear.dot({.299f, .587f, .114f}) < 88 ? ear + V{18, 18, 19} : ear * .89f);
        part = 0;
        tail(a, skin);
        mesh(body, false, a);
        mesh(head, true, a);
        part = 3;
        facePaint(a.eyes, skin);
        U line = rgb(skin.fur).y < 100 ? 0xfff9f7f0 : 0xff413746;
        int offset = clamp(int(zoom * .016f + .5f), max(1, ss - 1), ss * 3), total = ss * ss;
        int lo = max(offset + 1, int(w * .5f - zoom * 1.78f)), hi = w - lo;
        for (int y = lo; y < hi; y++) {
            int row = (y / ss) * n;
            for (int x = lo; x < hi; x++) {
                int k = y * w + x;
                U c = image[k];
                if (!c) {
                    if (!(image[k + offset] | image[k - offset] | image[k + w * offset] |
                          image[k - w * offset]))
                        continue;
                    c = line;
                }
                sums[row + x / ss] += (c & 0xff00ff) + (uint64_t(c & 0xff00) << 24) + (1ull << 48);
            }
        }
        for (int i = 0; i < n * n; i++)
            if (auto v = sums[i]) {
                U r = (v >> 16) & 65535, g = (v >> 32) & 65535, b = v & 65535, alpha = U(v >> 48);
                out[i] = (alpha * 255 / total << 24) | (r / total << 16) | (g / total << 8) | b / total;
            }
    }
};
