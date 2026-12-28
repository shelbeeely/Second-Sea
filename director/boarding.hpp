#pragma once
#include "cabin.hpp"
// What the passenger sees before the city: in through the hatch, the lever, a turn to the window, down the shaft,
// and the slides on the canvas. Evaluated at presentation time.
namespace city {
struct Boarding {
    J cues;
    vector<unsigned char> plate;
    int current = -1;
    // How far the craft has gone down, in metres.
    static float sunk(float t) { const float u = std::max(0.f, t - 4.4f); return Room::SPEED * (u - .7f * (1 - expf(-u / .7f))); }

    // The owner's graphic leader for builds without the private stills: a skyline, another one for each slide.
    static constexpr int TALL = 674;
    static vector<unsigned char> leader(int k) {
        vector<unsigned char> rgb(960 * TALL * 3);
        for (int j = 0; j < TALL; j++) for (int i = 0; i < 960; i++) {
            const float x = ((i + .5f) / 480 - 1) * 1.04f, y = ((j + .5f) * 2 / TALL - 1) * .73f, a = fabsf(x), r = hypotf(x, y);
            const float tower = floorf(a * 9), roof = -.53f + .105f * tower + .13f * cosf(tower * 4 + k);
            float ink = y > roof && y < .54f && a < .87f ? .18f : .92f;
            if (r > .58f && r < .6f) ink = .27f;
            if (y > roof + .06f && y < .51f && cosf(56 * x) > .6f && cosf(55 * y) > .2f) ink = .67f;
            const V c = V{239, 220, 182} * (ink * (.9f + .1f * cosf(3 * r)));
            auto p = &rgb[3 * (j * 960 + i)];
            p[0] = c.x; p[1] = c.y; p[2] = c.z;
        }
        return rgb;
    }
    bool still = false;       // a private still shows the whole screen, the leader only itself
    void slide(int k) {
        if (k == current) return;
        current = k;
        plate.clear();
        if (!k) return;
        std::ifstream file("local-assets/projector/" + std::to_string(k) + ".rgb", std::ios::binary);
        still = bool(file);
        if (!still) { plate = leader(k); return; }
        plate.resize(960 * 540 * 3);
        file.read(reinterpret_cast<char *>(plate.data()), plate.size());
        require(file && file.peek() == EOF, "invalid 960x540 projector RGB24");
    }
    void draw(double seconds, int w, int h, vector<unsigned char> &rgb) {
        const float t = seconds, gate = cues.at("gate"), shaft = cues.at("shaft"), screen = cues.at("screen");
        rgb.assign(size_t(w) * h * 3, 0);
        if (t >= screen + .3f) { project(t, w, h, rgb); return; }

        // In through the hatch to the lever, then about and back to the place at the window.
        V eye{0, 1.32f, -2.5f + 2.2f * ss(-.2f, 1.6f, t) + 2.45f * ss(.9f, 3.1f, t)};
        eye.y += .012f * sinf(t * 9) * ss(3.2f, 2.6f, t);
        const float turn = PI * ss(3.0f, 4.35f, t), back = ss(3.2f, 4.5f, t);
        eye = mix(eye, Room::EYE, back);
        const V fwd{sinf(turn), -.02f * (1 - back) + .16f * ss(1.6f, 2.8f, t) * (1 - back), cosf(turn)};
        const V z = norm(fwd), x = norm(cross(z, V{0, 1, 0})), y = cross(x, z);
        const float deep = sunk(t), sill = mix(.12f, Room::SILL, ss(gate + .1f, gate + 1.2f, t));
        const bool settled = t >= shaft + .9f;
        const float lamp = mix(1.f, .03f, ss(gate + .5f, shaft + .5f, t));
        const float water = ss(gate + 1.f, gate + 1.6f, t);
        const Room::Frame *frame = settled ? &Room::frame(w, h) : nullptr;

        auto dock = [&](V p) { p.y -= deep; return Room::dock(p); };
        auto wall = [&](V p) { p.y -= deep; return Room::shaft(p); };
        auto room = [&](V p) {
            auto s = Room::cabin(p, sill, true);
            if (p.z < 1 && t < shaft + 1) { auto o = dock(p); if (o.d < s.d) s = o; }
            return s;
        };
        const Room::Light inside[] = {{{0, 2.55f, 1.9f}, V{3.0f, 1.65f, .62f} * lamp}, {{0, 1.9f, 3.1f}, V{.55f, .30f, .12f} * lamp},
                                      {{-1.6f, 3.4f + deep, -3.5f}, V{3.2f, 2.6f, 1.5f}}, {{1.9f, 2.6f + deep, -4.6f}, V{1.9f, 2.0f, 1.6f}}};
        const float maiden = ss(Room::MAIDEN - 3.2f, Room::MAIDEN - 1.8f, deep) * ss(Room::MAIDEN + 4.4f, Room::MAIDEN + 2.6f, deep);
        const V torch = mix(V{5.6f, 6.0f, 3.2f}, V{3.2f, 5.4f, 4.3f}, ss(Room::TEN, Room::MAIDEN, deep));
        const Room::Light down[] = {{{-.5f, 2.15f, -.2f}, torch * ss(3.f, 7.f, t - shaft)}, {{.35f, -1.9f, -1.2f}, V{3.0f, 10.f, 14.f} * maiden}};

        #pragma omp parallel for schedule(dynamic, 2)
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            const size_t at = size_t(j) * w + i;
            if (frame && frame->cover[at] >= 1) continue;
            V sum{};
            const int many = w <= 1440 ? 4 : 2;
            for (int s = 0; s < many; s++) {
                const float u = (2 * (i + .25f + .5f * (s & 1)) - w) / h, v = 1 - 2 * (j + .25f + .5f * (many == 2 ? s & 1 : s >> 1)) / h;
                const V d = norm(z + x * (u * Room::LENS) + y * (v * Room::LENS));
                V c{};
                if (!settled) {
                    auto hit = Room::march(room, eye, d, 14, 130);
                    if (hit.hit && hit.mat == Room::LAMP) c = V{5.f, 3.1f, .8f} * lamp;
                    else if (hit.hit) {
                        V local = hit.p;
                        if (local.z < -.3f) hit.p.y -= deep;       // the pattern belongs to the dock
                        float shine;
                        const V paint = Room::skin(hit.mat, hit.p, shine);
                        hit.p = local;
                        c = Room::lit(room, hit, eye, inside, 4, V{.07f, .045f, .022f} * (.25f + .75f * lamp));
                        const V flat = Room::skin(hit.mat, hit.p, shine);
                        c = V{c.x * paint.x / std::max(flat.x, .004f), c.y * paint.y / std::max(flat.y, .004f), c.z * paint.z / std::max(flat.z, .004f)};
                    }
                    // Steam at the dock and dust under the lamp.
                    const float to = hit.t, out = std::max(0.f, d.z > 0 ? std::min(to, (-.2f - eye.z) / d.z) : to - std::max(0.f, (-.2f - eye.z) / std::min(d.z, -.001f)));
                    const float mist = 1 - expf(-.07f * out);
                    c = mix(c, V{.10f, .095f, .065f} * (.5f + Room::fbm(u * 2 + t * .12f, v * 2 - t * .2f)), mist * (1 - water));
                    const float near = std::clamp(dot(V{0, 0, Room::BACK} - V{eye.x, 0, eye.z}, norm(V{d.x, 0, d.z})), 0.f, to);
                    const V q = eye + d * near;
                    c += V{.10f, .055f, .017f} * (lamp * expf(-14 * (sq(q.x) + sq(q.z - Room::BACK)) / sq(1.25f + .45f * (2.9f - q.y))) * ss(.1f, 2.6f, q.y));
                    if (hit.p.z < -.3f) c = c * mix(1.f, .05f, water);
                }
                if (water > 0) {
                    V sea{};
                    bool open = settled;
                    if (!settled) open = Room::opening(eye.x - d.x * eye.z / d.z, eye.y - d.y * eye.z / d.z, sill) < 0;
                    if (open) {
                        const float gleam = ss(.98f, .46f, hypotf(u, v * 1.04f));
                        if (t > shaft + 2.4f) {
                            auto hit = Room::march(wall, eye, d, 6, 90);
                            if (hit.hit) {
                                V local = hit.p;
                                hit.p.y -= deep;
                                float shine;
                                const V paint = Room::skin(hit.mat, hit.p, shine), flat = Room::skin(hit.mat, local, shine);
                                hit.p = local;
                                V got = Room::lit(wall, hit, eye, down, maiden > 0 ? 2 : 1, V{.02f, .03f, .025f});
                                sea = V{got.x * paint.x / std::max(flat.x, .004f), got.y * paint.y / std::max(flat.y, .004f), got.z * paint.z / std::max(flat.z, .004f)};
                                sea = sea * (hit.mat == Room::STATUE ? .35f + .65f * gleam : gleam);
                            }
                            // The torch in the water, from below.
                            sea += V{.012f, .040f, .046f} * (ss(12, 17, t) * expf(-9 * sq(u - .12f * (v + 1))) * ss(.6f, -1.f, v));
                        }
                        const float air = ss(gate + .9f, gate + 2.1f, t) * (1 - .82f * ss(9.5f, 14.f, t)) * ss(21.f, 16.f, t);
                        const float rise = ss(-1.05f + 2.3f * ss(gate + 1.2f, gate + 2.8f, t), -1.35f + 2.3f * ss(gate + 1.2f, gate + 2.8f, t), v);
                        const float foam = Room::bubbles(u, v, t, .28f, .80f * air) * rise;
                        const float smoke = air * rise * expf(-sq(u / .42f)) * Room::fbm(u * 3 + 5, v * 2 - t * 1.4f);
                        sea = sea * (1 - .5f * std::min(1.f, smoke)) + V{.30f, .33f, .37f} * (.75f * foam) + V{.030f, .034f, .042f} * smoke;
                        sea += drift(u, v, t, deep) + shoal(u, v, t);
                    }
                    c = settled ? sea : c + sea * water;
                }
                sum += c;
            }
            sum = sum / float(many);
            put(rgb, at, sum, seconds);
        }
        if (settled) Room::surround(rgb, w, h, lamp);
        Room::roll(rgb, w, h, 1.1f - 2.3f * ss(screen - .55f, screen + .25f, t));
    }

    // Sparks of life in the torchlight: motes, and red ones.
    static V drift(float u, float v, float t, float deep) {
        V c{};
        for (int k = 0; k < 2; k++) {
            const float size = .15f + .09f * k, x = u + .02f * sinf(t * .7f + v * 4), y = v - deep * (.5f + .25f * k);
            const float i = floorf(x / size), j = floorf(y / size), a = Room::hash(i + 5 * k, j + 40);
            if (a > .30f) continue;
            const float cx = (i + .2f + .6f * Room::hash(i, j)) * size, cy = (j + .2f + .6f * Room::hash(j, i)) * size;
            const float r = hypotf(x - cx, y - cy) / (.006f + .006f * a);
            c += (a < .13f ? V{.75f, .19f, .045f} : V{.30f, .34f, .32f}) * (ss(1.f, .3f, r) * .8f);
        }
        return c * ss(7.5f, 10.f, t);
    }
    // A school that turns off to the left.
    static V shoal(float u, float v, float t) {
        const float q = t - 20.3f;
        if (q < 0 || q > 3.2f) return {};
        float body = 0;
        for (int k = 0; k < 16; k++) {
            const float a = Room::hash(k, 1), b = Room::hash(k, 2), away = 1 - .55f * ss(.6f, 2.8f, q);
            const float x = (.75f - .62f * q + .75f * (a - .5f)) * (.6f + .4f * away), y = -.25f + .62f * (b - .5f) * away + .1f * q + .012f * sinf(9 * q + k);
            const float s = (.050f + .02f * a) * away, dx = (u - x) / s, dy = (v - y) / s;
            const float fat = .27f * sqrtf(std::max(0.f, 1 - dx * dx));
            const float tail = dx > .75f && dx < 1.35f ? .30f * (dx - .7f) / .6f : 0;
            body = std::max(body, ss(.10f, -.06f, fabsf(dy) - std::max(dx * dx < 1 ? fat : -.2f, tail - (tail ? 0.f : .2f))) * (.65f + .5f * ss(-.1f, .2f, dy)));
        }
        return V{.55f, .75f, .72f} * (body * ss(0, .3f, q) * ss(3.2f, 2.6f, q));
    }
    void put(vector<unsigned char> &rgb, size_t at, V c, double seconds) const {
        unsigned seed = unsigned(at) * 2654435761u + unsigned(seconds * 120) * 2246822519u;
        seed = (seed ^ (seed >> 16)) * 2246822519u;
        const float grain = (int(seed >> 24) - 128) * .016f;
        const float v[] = {c.x, c.y, c.z};
        for (int q = 0; q < 3; q++) rgb[3 * at + q] = (unsigned char)std::clamp(Room::byte(v[q]) + grain + .5f, 0.f, 255.f);
    }

    void project(float t, int w, int h, vector<unsigned char> &rgb) {
        const float screen = cues.at("screen"), finish = cues.at("duration");
        int k = 0;
        float change = screen;
        for (auto &cue : cues.at("slides")) {
            if (t < cue.get<float>()) break;
            change = cue.get<float>();
            k++;
        }
        // The last of them goes out before the canvas is drawn up again.
        const float off = finish - .4f, on = k ? ss(off + .12f, off, t) : 0;
        slide(k);
        const int tall = still ? 540 : TALL;
        const float flicker = .97f + .02f * sinf(t * 43) + .01f * cosf(t * 87), jog = .004f * expf(-9 * (t - change)) * sinf(60 * t);
        #pragma omp parallel for
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            const float x = (2 * (i + .5f) - w) / h, y = 1 - 2 * (j + .5f) / h + jog;
            V c = Room::canvas(x, y);
            if (on > 0 && !plate.empty()) {
                const float u = x + .012f * y, v = y - .008f * x;
                const float q = std::max(fabsf(u) - .975f, 0.f), s = std::max(fabsf(v) - .67f, 0.f), edge = hypotf(q, s) - .06f;
                const float inside = ss(.030f, -.030f, edge);
                const float fx = std::clamp(still ? 483 + 278 * u : (u / 1.04f + 1) * 480 - .5f, 0.f, 958.f),
                            fy = std::clamp(still ? 273 - 276 * v : (1 - v / .73f) * tall / 2 - .5f, 0.f, tall - 2.f);
                const int ix = fx, iy = fy;
                V p{};
                for (int b = 0; b < 2; b++) for (int a = 0; a < 2; a++) {
                    auto s = &plate[3 * ((iy + b) * 960 + ix + a)];
                    p += V{float(s[0]), float(s[1]), float(s[2])} * ((a ? fx - ix : 1 - fx + ix) * (b ? fy - iy : 1 - fy + iy));
                }
                p = p / 255.f;
                V light{-logf(1 - .985f * powf(p.x, 2.2f)), -logf(1 - .985f * powf(p.y, 2.2f)), -logf(1 - .985f * powf(p.z, 2.2f))};
                // Out of focus at the edge, where the gate of the projector burns white.
                light += V{.75f, .72f, .70f} * expf(-sq((edge + .018f) / .026f));
                const float flash = 1.6f * expf(-14 * (t - change));
                c = mix(c, light * (flicker + flash) + V{.012f, .009f, .006f}, inside * on);
                c += V{.055f, .050f, .042f} * (on * (1 - inside) * expf(-std::max(edge, 0.f) * 9) * (1 + flash));
            }
            put(rgb, size_t(j) * w + i, c, t);
        }
    }
};
}
