#pragma once
#include "cabin.hpp"
#include "feature.hpp"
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
    Feature reel;             // the film in the projector
    bool still = false;       // an older private still shows the whole screen, the leader only itself
    float bright = .4f;       // how much light a slide throws back into the cabin
    void slide(int k) {
        if (k == current) return;
        load(k);
        double all = 0;
        const auto &seen = k && !reel.pictures.empty() ? reel.pictures[k - 1] : plate;
        for (unsigned char v : seen) all += powf(v / 255.f, 2.2f);
        bright = k && !seen.empty() ? float(all / seen.size()) : 0.f;
    }
    void load(int k) {
        current = k;
        plate.clear();
        if (!k || !reel.pictures.empty()) return;
        std::ifstream file("local-assets/projector/" + std::to_string(k) + ".rgb", std::ios::binary);
        still = bool(file);
        if (!still) { plate = leader(k); return; }
        plate.resize(960 * 540 * 3);
        file.read(reinterpret_cast<char *>(plate.data()), plate.size());
        require(file && file.peek() == EOF, "invalid 960x540 projector RGB24");
    }
    // The lens that follows stays behind Jack until he is in, and then behind the craft on its way down.
    bool behind = false;
    static constexpr float SHUT = 3.75f;
    // In the shaft, before the first mark, he looks down at his own hands.
    static constexpr float DOWN = 9.55f, AGAIN = 13.2f;
    void follow(float t, int w, int h, vector<unsigned char> &rgb) const {
        const float deep = sunk(t), lit = ss(SHUT, SHUT + .7f, t) * ss(float(double(cues.at("leaves"))), float(double(cues.at("leaves"))) - .8f, t), sway = .5f * sinf(.23f * t);
        const V mid{0, 1.1f, Room::BACK};
        constexpr float SIZE = 2.6f / ::World::HULL, WALL = 4.7f;
        const V eye = mid + V{1.8f * sway + .5f, 5.4f + .8f * sinf(.31f * t + 1), 6.2f}, aim = mid + V{0, -.9f, -.6f};
        const V z = norm(aim - eye), x = norm(cross(z, V{0, 1, 0})), y = cross(x, z);
        const ::Mesh &pod = ::world().pod;
        // Over the water line there is the dock, and under it the shaft with its relief, all the way round.
        auto place = [&](V p) {
            p.y -= deep;
            Room::Surf s;
            if (p.y > -4.1f) { s = Room::dock(p); s.d = std::min(s.d, p.y + 4.1f + .03f); }
            else { s = Room::shaft(p); s.d = std::min(s.d, -4.1f - p.y + .03f); }
            // The same courses on the walls to either side; the one behind the lens is never seen.
            const auto side = Room::shaft({p.z - .9f, p.y, Room::SHAFT + WALL - fabsf(p.x)});
            if (side.d < s.d) s = side;
            s.d = std::min(s.d, 11 - p.z);
            return s;
        };
        const float wet = ss(-.5f, 1.8f, deep), low = ss(3.f, 7.f, deep);
        const V torch = mix(V{5.6f, 6.0f, 3.2f}, V{3.2f, 5.4f, 4.3f}, ss(Room::TEN, Room::MAIDEN, deep));
        const Room::Light lights[] = {{{-.5f, 1.2f, -1.25f}, torch * (1.f + 2.6f * low)}, {{0, 3.6f + deep, -4.4f}, V{5.f, 4.2f, 2.6f}}, {{1.5f, 7.4f, 6.f}, V{4.5f, 6.4f, 6.6f}},
                                      {{-3.5f, .2f, 1.5f}, torch * (.35f + .5f * low)}, {{3.5f, .2f, 1.5f}, torch * (.35f + .5f * low)}};
        #pragma omp parallel for schedule(dynamic, 2)
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            V sum{};
            const int many = w <= 1440 ? 4 : 2;
            for (int s = 0; s < many; s++) {
                const float u = (2 * (i + .25f + .5f * (s & 1)) - w) / h, v = 1 - 2 * (j + .25f + .5f * (many == 2 ? s & 1 : s >> 1)) / h;
                const V d = norm(z + x * (u * .50f) + y * (v * .50f));
                V c{};
                float far = 14;
                ::Hit hull;
                const V o = eye - mid;
                // The craft of the city, turned so that its great window looks at the wall.
                const bool craft = pod.cast<false>(V{-o.x, o.y, -o.z} / SIZE, V{-d.x, d.y, -d.z}, hull);
                if (craft) {
                    far = hull.t * SIZE;
                    const auto &k = pod.skin[hull.tri];
                    V n = norm(k.n[0] * (1 - hull.u - hull.v) + k.n[1] * hull.u + k.n[2] * hull.v);
                    n = V{-n.x, n.y, -n.z};
                    if (dot(n, d) > 0) n = n * -1;
                    if (k.mat == PORTHOLE) c = V{1.5f, .86f, .32f};
                    else {
                        Room::Hit at;
                        at.hit = true; at.p = eye + d * far; at.n = n; at.mat = k.mat == BRASS ? Room::GOLD : k.mat == IRON ? Room::PIPE : Room::BRASS;
                        const V p = at.p;
                        float shine;
                        V paint = Room::skin(at.mat, p, shine);
                        const V to = d * -1;
                        if (k.mat == BRONZE && k.id == 901) {                                  // the same plates as before the city
                            const V q = (V{-o.x, o.y, -o.z} + V{-d.x, d.y, -d.z} * far) / SIZE;
                            const float see = far * .0011f / SIZE;
                            float bare;
                            paint = Shell::colour(q, see, bare); shine = .25f + .5f * bare;
                            const V look = Shell::out(q, see);
                            n = V{-look.x, look.y, -look.z};
                        }
                        V light = V{.10f, .16f, .16f} * (.6f + .4f * n.y);
                        for (const auto &l : lights) {
                            const V q = l.at - p; const float r = length(q); const V g = q / r;
                            light += l.power * (std::max(0.f, dot(n, g)) / (.25f + r * r));
                            c += l.power * (.45f * shine * powf(std::max(0.f, dot(n, norm(g + to))), 34) / (.25f + r * r));
                        }
                        c = c * V{.72f, 1.05f, 1.f} + paint * V{.62f, 1.05f, .98f} * light + V{.05f, .10f, .10f} * (.7f * sq(1 - fabsf(dot(n, d))));
                    }
                } else {
                    auto hit = Room::march(place, eye, d, 14, 130);
                    far = hit.t;
                    if (hit.hit) {
                        const V local = hit.p;
                        hit.p.y -= deep;
                        float shine;
                        const V paint = Room::skin(hit.mat, hit.p, shine, hit.jackUV), flat = Room::skin(hit.mat, local, shine);
                        hit.p = local;
                        const V got = Room::lit(place, hit, eye, lights, 5, V{.075f, .105f, .090f});
                        c = V{got.x * paint.x / std::max(flat.x, .004f), got.y * paint.y / std::max(flat.y, .004f), got.z * paint.z / std::max(flat.z, .004f)};
                    }
                }
                // Lit water in front of the craft, and the murk between.
                const V beam = V{-.5f, 1.2f, -1.6f} - eye;
                const float near = std::clamp(dot(beam, d), 0.f, far), off = length(eye + d * near - V{-.5f, 1.2f, -1.6f});
                c = mix(c, V{.012f, .034f, .036f}, wet * (1 - expf(-.045f * far)));
                c += V{.10f, .15f, .13f} * (wet * low * expf(-1.1f * off));
                const float air = wet * ss(17.f, 8.f, t);
                c += V{.26f, .32f, .33f} * (.55f * Room::bubbles(u * 1.1f, v, t, .75f * deep, .55f, .75f * air) * (craft ? 0.f : 1.f));
                c += drift(u, v, t, deep) * wet;
                sum += c;
            }
            put(rgb, size_t(j) * w + i, sum * (lit / many), t);
        }
    }
    void draw(double seconds, int w, int h, vector<unsigned char> &rgb) {
        const float t = seconds, gate = cues.at("gate"), shaft = cues.at("shaft"), screen = cues.at("screen");
        rgb.assign(size_t(w) * h * 3, 0);
        if (behind && t >= SHUT) { follow(t, w, h, rgb); if (Room::filmed()) Room::take(rgb, w, h, vector<float>(size_t(w) * h, 1 / 7.f), false, 9, t); return; }      // the craft hangs seven metres before that lens
        if (t >= screen + .3f) { project(t, w, h, rgb); if (Room::filmed()) Room::take(rgb, w, h, {}, false, -9, t, .62f); return; }

        // In through the hatch to the lever, then about and down on one knee at the window.
        const float deep = sunk(t), sill = mix(.12f, Room::SILL, ss(gate + .1f, gate + 1.2f, t));
        const bool glance = t > DOWN && t < AGAIN, settled = t >= shaft + .9f && !glance;
        V eye = Room::EYE, z{0, 0, -1}, x{1, 0, 0}, y{0, 1, 0};
        ::Mesh whole, seen;
        if (!settled) {
            whole = Room::jack(t, Jack::View::Body);
            if (!behind) seen = Room::jack(t, Jack::View::Own);
            const auto e = Room::eyes(t);
            eye = e.at; x = e.right; y = e.up; z = e.ahead;
        }
        if (behind) { eye = V{.42f, 1.72f, -5.5f + 1.5f * ss(0, 3.3f, t)}; z = norm(V{0, .16f * ss(1.6f, 2.8f, t) - .02f, 1}); x = {-1, 0, 0}; y = cross(x, z); }
        const ::Mesh &him = behind ? whole : seen;
        const float lamp = mix(1.f, .03f, ss(gate + .5f, shaft + .5f, t));
        const float water = ss(gate + 1.f, gate + 1.6f, t);
        const Room::Frame *frame = settled ? &Room::frame(w, h) : nullptr;

        auto dock = [&](V p) { p.y -= deep; return Room::dock(p); };
        auto wall = [&](V p) { p.y -= deep; return Room::shaft(p); };
        auto room = [&](V p) {
            auto s = Room::cabin(p, sill, true, Room::lever(t));
            if (p.z < 1 && t < shaft + 1) { auto o = dock(p); if (o.d < s.d) s = o; }
            return s;
        };
        const Room::Light inside[] = {{{0, 2.55f, 1.9f}, V{3.0f, 1.65f, .62f} * lamp}, {{0, 1.9f, 3.1f}, V{.55f, .30f, .12f} * lamp},
                                      {{-1.6f, 3.4f + deep, -3.5f}, V{3.2f, 2.6f, 1.5f}}, {{1.9f, 2.6f + deep, -4.6f}, V{1.9f, 2.0f, 1.6f}}};
        const float maiden = ss(Room::MAIDEN - 3.2f, Room::MAIDEN - 1.8f, deep) * ss(Room::MAIDEN + 4.4f, Room::MAIDEN + 2.6f, deep);
        const V torch = mix(V{5.6f, 6.0f, 3.2f}, V{3.2f, 5.4f, 4.3f}, ss(Room::TEN, Room::MAIDEN, deep));
        const Room::Light down[] = {{{-.5f, 2.15f, -.2f}, torch * ss(3.f, 7.f, t - shaft)}, {{.35f, -1.9f, -1.2f}, V{3.0f, 10.f, 14.f} * maiden}};

        // What is outside, for a ray and the place in the window it goes through.
        auto outside = [&](V from, V d, float u, float v) {
            V sea{};
            // His torch: a bright middle, and round it what the glass and the water spread.
            const float r = hypotf(u, v * 1.04f), gleam = .86f * powf(ss(1.06f, .16f, r), 1.25f) + .15f * expf(-.60f * r * r);
            if (t > shaft + 2.4f) {
                auto hit = Room::march(wall, from, d, 6, 90);
                if (hit.hit) {
                    V local = hit.p;
                    hit.p.y -= deep;
                    float shine;
                    const V paint = Room::skin(hit.mat, hit.p, shine, hit.jackUV), flat = Room::skin(hit.mat, local, shine);
                    hit.p = local;
                    V got = Room::lit(wall, hit, from, down, maiden > 0 ? 2 : 1, V{.02f, .03f, .025f});
                    sea = V{got.x * paint.x / std::max(flat.x, .004f), got.y * paint.y / std::max(flat.y, .004f), got.z * paint.z / std::max(flat.z, .004f)};
                    sea = sea * (hit.mat == Room::STATUE ? .35f + .65f * gleam : gleam);
                }
                // The torch in the water, from below.
                sea += V{.012f, .040f, .046f} * (ss(12, 17, t) * expf(-9 * sq(u - .12f * (v + 1))) * ss(.6f, -1.f, v));
            }
            const float air = ss(gate + .9f, gate + 2.1f, t) * (1 - .82f * ss(9.5f, 14.f, t)) * ss(21.f, 16.f, t);
            const float rise = ss(-1.05f + 2.3f * ss(gate + 1.2f, gate + 2.8f, t), -1.35f + 2.3f * ss(gate + 1.2f, gate + 2.8f, t), v);
            const float foam = Room::bubbles(u, v, t, .75f * deep, .28f, .80f * air) * rise;
            const float smoke = air * rise * expf(-sq(u / .42f)) * Room::fbm(u * 3 + 5, v * 2 - t * 1.4f);
            sea = sea * (1 - .5f * std::min(1.f, smoke)) + V{.30f, .33f, .37f} * (.75f * foam) + V{.030f, .034f, .042f} * smoke;
            const float on = ss(9.5f, 13, t);
            sea += V{.020f, .027f, .019f} * (on * expf(-sq((u + .30f * v + .05f) / .62f)) * (.55f + .9f * Room::fbm(u * 2.4f + t * .10f, v * 1.7f - deep * .6f)));      // the beam in the water
            sea += drift(u, v, t, deep) * (.16f + .84f * std::min(1.f, 1.3f * gleam));
            float cover;
            const V fish = shoal(u, v, t, cover);
            sea = sea * (1 - cover) + fish;
            return sea;
        };
        // In the dark of the shaft the room has the lamp's last glow and what comes through the window, as in Room::surround,
        // which draws it once he keeps still. It goes over to that before it does.
        const float over = ss(shaft - .2f, shaft + .8f, t);
        V view{};
        if (!settled && over > 0) {
            float n = 0;
            for (int j = 0; j < 56; j++) for (int i = 0; i < 132; i++) {
                const float u = (i - 65.5f) / 62, v = (j - 27.5f) / 28;
                const V d = norm(V{u * Room::LENS, v * Room::LENS, -1});
                if (const auto hit = Room::march(room, Room::EYE, d, 3); hit.hit && hit.p.z >= -.35f) continue;
                const V c = outside(Room::EYE, d, u, v);
                view += V{sq(Room::byte(c.x) / 255.f), sq(Room::byte(c.y) / 255.f), sq(Room::byte(c.z) / 255.f)};
                n++;
            }
            view = view * (1.1f / n);
        }
        const Room::Light dusk[] = {{{0, 2.6f, 1.9f}, V{2.6f, 1.5f, .6f} * lamp}, {{0, 1.2f, -.9f}, view}, {{.3f, 1.9f, .1f}, view * .10f}};
        // His eyes get used to the dark of it, once the window is out of their sight.
        const float used = glance ? 1 + 8 * ss(.50f, .88f, -z.y) : 1;
        const V dim = V{.16f, .09f, .035f} * lamp + view * .03f;

        vector<float> close(Room::taken() ? size_t(w) * h : 0);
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
                bool through = true;                              // past the metal, as in Room::frame
                if (!settled) {
                    auto hit = Room::march(room, eye, d, 14, 130);
                    ::Hit on;
                    on.t = hit.hit ? hit.t : 14;
                    if (him.cast<false>(eye, d, on)) {
                        const auto &k = him.skin[on.tri];
                        hit.hit = true; hit.t = on.t; hit.p = eye + d * on.t;
                        hit.n = norm(k.n[0] * (1 - on.u - on.v) + k.n[1] * on.u + k.n[2] * on.v);
                        if (dot(hit.n, d) > 0) hit.n = norm(hit.n - d * (1.02f * dot(hit.n, d)));
                        hit.jackUV = Jack::Rig::coordinates(k, on.u, on.v);
                        hit.mat = Room::JACK + int(k.uv[0].x);
                    }
                    through = d.z < 0 && (!hit.hit || hit.p.z < -.35f);
                    if (!close.empty() && hit.hit) close[at] = std::max(close[at], 1 / std::max(.25f, hit.t * dot(d, z)));
                    if (hit.hit && hit.mat == Room::LAMP) c = V{5.f, 3.1f, .8f} * lamp;
                    else if (hit.hit) {
                        V local = hit.p;
                        if (local.z < -.3f) hit.p.y -= deep;       // the pattern belongs to the dock
                        float shine;
                        const V paint = Room::skin(hit.mat, hit.p, shine, hit.jackUV);
                        hit.p = local;
                        c = over < 1 ? Room::lit(room, hit, eye, inside, 4, V{.07f, .045f, .022f} * (.25f + .75f * lamp), &whole) * (1 - over) : V{};
                        if (over > 0) c += Room::lit(room, hit, eye, dusk, 3, dim, &whole) * over;
                        const V flat = Room::skin(hit.mat, hit.p, shine, hit.jackUV);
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
                    // Through the window: a place in the glass is the same place in the water, wherever his head is.
                    V sea{};
                    if (settled) sea = outside(eye, d, u, v);
                    else if (through) {
                        const V q = eye - d * (eye.z / d.z);
                        sea = outside(eye, d, (q.x - Room::EYE.x) / (Room::EYE.z * Room::LENS), (q.y - Room::EYE.y) / (Room::EYE.z * Room::LENS));
                    }
                    c = settled ? sea : c + sea * water;
                }
                sum += c;
            }
            sum = sum * (used / many);
            if (behind) sum = sum * ss(SHUT, SHUT - .4f, t);
            put(rgb, at, sum, seconds);
        }
        if (settled) Room::surround(rgb, w, h, lamp);
        const float hem = 1.1f - 2.3f * ss(screen - .55f, screen + .25f, t);
        Room::roll(rgb, w, h, hem);
        if (!behind || Room::filmed()) Room::take(rgb, w, h, std::move(close), settled, hem, t, settled ? 3 : 0);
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
    // A school that turns off to the left: herring, dark on the back and silver on the side, that flash as they turn.
    static V shoal(float u, float v, float t, float &cover) {
        cover = 0;
        const float q = t - 20.3f;
        if (q < 0 || q > 3.2f) return {};
        V out{};
        for (int k = 0; k < 22; k++) {                                  // the near ones last
            const float a = Room::hash(k, 1), b = Room::hash(k, 2), near = k / 21.f, away = 1 - .55f * ss(.6f, 2.8f, q);
            const float x = (.85f - (.52f + .20f * near) * q + .85f * (a - .5f)) * (.6f + .4f * away), y = -.22f + .75f * (b - .5f) * away + (.06f + .05f * a) * q + .010f * sinf(3 * q + k);
            const float s = (.046f + .050f * near * near + .012f * a) * away, tilt = .16f * (b - .5f) - .10f, beat = sinf(11 * q + 2.4f * k), turn = .90f + .10f * beat;
            const float rx = ((u - x) + tilt * (v - y)) / s, dy = ((v - y) - tilt * (u - x)) / s, dx = rx > .2f ? .2f + (rx - .2f) / turn : rx;
            if (dx < -1.1f || dx > 1.6f || fabsf(dy) > .6f) continue;
            const float z = std::clamp((dx + 1) / 2, 0.f, 1.f), high = .30f * powf(z, .52f) * powf(1 - z, .80f) * 1.75f + .030f * ss(0, .2f, z), soft = .012f / s * .10f;
            const float body = ss(soft, -soft, fabsf(dy) - high) * (dx > -1 && dx < 1);
            // Fins: a forked tail, one on the back, one under the belly. One sees a little light through them.
            const float fork = dx > .93f && dx < 1.52f ? ss(soft, -soft, fabsf(dy) - (.05f + .62f * (dx - .93f))) * ss(-soft, soft, fabsf(dy) - (dx - 1.16f) * .85f) : 0;
            const float back = ss(soft, -soft, std::max(std::max(-.12f - dx, dy - high - .20f + .55f * (dx + .12f)), dx - .30f)) * (dy > 0), belly = ss(soft, -soft, std::max(std::max(.05f - dx, -dy - high - .13f + .40f * (dx - .05f)), dx - .38f)) * (dy < 0);
            const float fin = std::max(fork, std::max(back, belly)) * (1 - body), on = std::max(body, .62f * fin);
            if (on <= 0) continue;
            const float ny = std::clamp(dy / std::max(high, .02f), -1.f, 1.f), nz = sqrtf(std::max(0.f, 1 - ny * ny));
            const float scales = .80f + .40f * Room::hash(floorf(dx * 17 + (int(floorf(dy * 24)) & 1) * .5f), floorf(dy * 24) + 9 * k), roll = .28f * beat + .5f * (a - .5f);
            V c = mix(V{.24f, .29f, .27f}, V{.020f, .040f, .045f}, ss(.18f, .55f, ny)) * (.22f + .60f * std::max(0.f, .35f * ny + .9f * nz));
            c += V{.80f, .92f, .82f} * (scales * ss(.62f, .30f, ny) * (.10f + .85f * powf(std::max(0.f, cosf(ny * 1.35f + roll + 1.6f * (dx - .1f) * roll)), 22)));     // each side is a mirror
            c = c * (1 - .45f * ss(.035f, .0f, fabsf(dx + .50f - .30f * dy * dy)) * (body > .5f));                                       // the gill
            const float eye = hypotf(dx + .76f, (dy - .035f));
            c = mix(c, eye < .036f ? V{.004f, .005f, .005f} : V{.42f, .44f, .36f}, ss(.066f, .050f, eye));
            if (body < .5f) c = V{.10f, .125f, .11f} * (.6f + .5f * fabsf(sinf(dy * 40)));
            const float lit = .10f + .90f * ss(1.10f, .25f, hypotf(u, v * 1.04f));
            out = out * (1 - on) + c * (on * lit * (.55f + .6f * near));
            cover = cover + on * (1 - cover);
        }
        const float there = ss(0, .3f, q) * ss(3.2f, 2.6f, q);
        cover *= there;
        return out * there;
    }
    void put(vector<unsigned char> &rgb, size_t at, V c, double seconds) const {
        unsigned seed = unsigned(at) * 2654435761u + unsigned(seconds * 120) * 2246822519u;
        seed = (seed ^ (seed >> 16)) * 2246822519u;
        const float grain = (int(seed >> 24) - 128) * .016f;
        const float v[] = {c.x, c.y, c.z};
        for (int q = 0; q < 3; q++) rgb[3 * at + q] = (unsigned char)std::clamp(Room::byte(v[q]) + grain + .5f, 0.f, 255.f);
    }

    void project(float t, int w, int h, vector<unsigned char> &rgb) {
        const float finish = cues.at("duration");
        int k = 0;
        for (auto &cue : cues.at("slides")) {
            if (t < cue.get<float>()) break;
            k++;
        }
        // The last of them goes out before the canvas is drawn up again.
        const float off = finish - .4f, on = k ? ss(off + .12f, off, t) : 0;
        reel.thread(cues.at("slides"), off + .12);
        const int n = int(floor((t - cues.at("slides").at(0).get<double>()) * FPS + 1e-3));         // the picture of the film that is in the gate now
        const bool clear = k && reel.empty(n), ours = !reel.pictures.empty();
        const P off_ = Feature::weave(n);
        slide(k);
        const float throws = clear ? 1 : bright;
        const int tall = still ? 540 : TALL;
        const float flicker = .97f + .02f * sinf(t * 43) + .01f * cosf(t * 87), jog = 0;
        #pragma omp parallel for
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            const float x = (2 * (i + .5f) - w) / h, y = 1 - 2 * (j + .5f) / h + jog;
            V c = Room::canvas(x, y, 2.f / h);
            if (on > 0) {
                // The projector is over his head, so the folds of the canvas shade the picture and bend it.
                const Room::Cloth cloth = Room::cloth(x, y, 2.f / h);
                const float fold = Room::drape(x, y) - .012f, falls = std::max(0.f, dot(cloth.n, norm(V{-.10f, .62f, 1}))) / .85f, weave = cloth.thread * (.62f + .45f * cloth.stain);
                const V dyed = V{1, .955f, .86f} * (falls * weave);
                const float u = x + .020f * y + .06f * fold + off_.x, v = y - .0142f * x + .0195f * x * y + .20f * fold + off_.y;     // it hangs a little askew, as in the capture
                const float q = std::max(fabsf(u) - .975f, 0.f), s = std::max(fabsf(v) - .67f, 0.f), edge = hypotf(q, s) - .06f;
                const float inside = ss(.030f, -.030f, edge);
                V p{1, 1, 1};
                if (clear);
                else if (ours) { p = reel.light(k - 1, {u / Feature::REACH, -v / Feature::RISE}); p = {powf(p.x, 1 / 2.2f), powf(p.y, 1 / 2.2f), powf(p.z, 1 / 2.2f)}; }
                else {
                    const float fx = std::clamp(still ? 483 + 278 * u : (u / 1.04f + 1) * 480 - .5f, 0.f, 958.f),
                                fy = std::clamp(still ? 273 - 276 * v : (1 - v / .73f) * tall / 2 - .5f, 0.f, tall - 2.f);
                    const int ix = fx, iy = fy;
                    p = V{};
                    for (int b = 0; b < 2; b++) for (int a = 0; a < 2; a++) {
                        auto s = &plate[3 * ((iy + b) * 960 + ix + a)];
                        p += V{float(s[0]), float(s[1]), float(s[2])} * ((a ? fx - ix : 1 - fx + ix) * (b ? fy - iy : 1 - fy + iy));
                    }
                    p = p / 255.f;
                }
                p *= powf(Feature::dirt(n, {u / Feature::REACH, -v / Feature::RISE}), 1 / 2.2f);
                V light{-logf(1 - .985f * powf(p.x, 2.2f)), -logf(1 - .985f * powf(p.y, 2.2f)), -logf(1 - .985f * powf(p.z, 2.2f))};
                // Out of focus at the edge, where the gate of the projector burns white.
                light += V{.75f, .72f, .70f} * expf(-sq((edge + .018f) / .026f));
                light = light * (1 - .22f * sq(hypotf(u, v * 1.2f) / 1.15f));                                                   // the lamp of it burns brightest in the middle
                c = mix(c, light * dyed * flicker + c * .4f, inside * on);
                // What the picture throws back fills the cabin and comes to the canvas again, most of it close by.
                c += V{.105f, .092f, .062f} * (on * (1 - inside) * weave * falls * throws * flicker * (.55f * expf(-std::max(edge, 0.f) * 7) + .75f * expf(-std::max(edge, 0.f) * 1.3f)));
                // Its beam over his head, and the dust in it.
                const float down = std::clamp((1.30f - y) / .62f, 0.f, 1.f), wide = mix(.10f, 1.0f, down), cone = ss(wide + .10f, wide - .12f, fabsf(x)) * ss(-.75f, .75f, y);
                float dust = .022f * (.35f + 1.1f * Room::fbm(x * 2.2f + t * .05f, y * 2.6f - t * .035f) * Room::fbm(x * 5 - t * .04f, y * 4 + t * .06f));
                for (int k = 0; k < 2; k++) {
                    const float cell = .17f + .10f * k, px = x + t * (.012f + .006f * k) + .02f * sinf(t * .4f + 5 * y), py = y + t * .009f * (k ? 1 : -1);
                    const float ci = floorf(px / cell), cj = floorf(py / cell), a = Room::hash(ci + 31 * k, cj + 7);
                    const float mx = (ci + .2f + .6f * Room::hash(ci, cj + 3)) * cell, my = (cj + .2f + .6f * Room::hash(cj, ci + 9)) * cell, r = hypotf(px - mx, py - my) / (.0022f + .0045f * a * a);
                    if (a > .35f) dust += .20f * expf(-r * r) * (.5f + .5f * sinf(t * (.8f + a) + 20 * a));
                }
                c += V{1, .93f, .78f} * (dust * cone * on * (.45f + throws) * flicker);
            }
            put(rgb, size_t(j) * w + i, c, t);
        }
    }
};
}
