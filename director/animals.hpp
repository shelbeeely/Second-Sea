#pragma once
#include "render.hpp"
#include "pipeline.h"

namespace city {
// Capture the original deforming surface before its screen projection.
// Rorqual uses +Y down. The ray tracer uses +Y up.
struct Swimmer {
    Rorqual skin;
    ::Mesh mesh;
    V nose, eye;
    float size;
    bool calf;
    Scene skyline;
    Rig water;
    static V flip(V a) { return {a.x, -a.y, a.z}; }
    V world(V q) const { return nose + flip(q) * size; }
    static V anchor(const Whale &a) {
        float scale = (1750.f - a.among) / 1500;
        return {40 + (a.nose.x - 960) * scale, 735 + (330 - a.nose.y) * scale, a.among};
    }
    Swimmer(Plate &p, int index, const View &view, bool close = false)
        : skin(p, p.c.whales.at(index)), calf(index == 1) {
        skin.physical = true;
        auto &a = skin.a;
        if (close) {
            if (p.c.city > 0 && p.rig.reflections) {
                p.addSkyline(skyline);
                water = p.rig;
                water.under = true;
                water.city = 1.6f;
                water.key = {};
                water.ground = {.006f, .12f, .055f};
                water.zenith = {.004f, .02f, .03f};
            }
            // Eye-centred rig in iris radii, with the same deformation as the film.
            size = 1 / (.70f * Rorqual::EYE);
            nose = flip(skin.body(.231f, .158f)) * (-size);
            // Centre on the gaze as the pupil opens into the optic.
            if (p.c.shot == 4) {
                P gaze = {.17f + .055f * cosf(.81f * p.c.t) + .05f * p.c.answer,
                          .02f + .030f * sinf(p.c.t * .9f)};
                nose += flip(skin.turned({gaze.x, gaze.y, 0})) * (-p.c.near / .70f);
            }
        } else {
            // Invert the original level staging lens once. The swimming path
            // never depends on the director's lens, position or aim.
            nose = anchor(a);
            size = calf ? 160 : 300;
        }
        eye = world(skin.body(.231f, .158f));
        skin.L = size * view.F / max(.1f, sqrtf(dot(view.eye - eye, view.eye - eye)));
        skin.S = p.s;
        skin.fp = 1 / (skin.L * skin.S);
        skin.bands();
        skin.orbit = {};
        skin.squash = 1;
        skin.seen = 1;
    }
    template <class Fn>
    void surface(Rorqual::Part part, int rows, int cols, float end, float low, float high, Fn fn) {
        struct Point {
            V p, n;
            P uv;
        };
        vector<Point> grid((rows + 1) * (cols + 1));
        auto at = [&](int i, int j) -> Point & {
            return grid[std::clamp(i, 0, rows) * (cols + 1) + std::clamp(j, 0, cols)];
        };
        for (int i = 0; i <= rows; i++)
            for (int j = 0; j <= cols; j++) {
                float u = end * i / rows, v = mix(low, high, float(j) / cols);
                at(i, j) = {world(fn(u, v)), {}, {u, v}};
            }
        auto emit = [&](const Point &a, const Point &b, const Point &c) {
            mesh.tri(a.p, b.p, c.p, a.n, b.n, c.n, SKIN, part, a.uv, b.uv, c.uv);
        };
        for (int i = 0; i <= rows; i++)
            for (int j = 0; j <= cols; j++) {
                auto &a = at(i, j);
                a.n = norm(cross(at(i + 1, j).p - at(i - 1, j).p, at(i, j + 1).p - at(i, j - 1).p));
                if (i && j) {
                    emit(at(i - 1, j - 1), at(i - 1, j), a);
                    emit(at(i - 1, j - 1), a, at(i, j - 1));
                }
            }
    }
    void build(bool close) {
        surface(Rorqual::BODY, close ? 420 : 144, close ? 220 : 64, .939f, -PI / 2, PI * 1.5f,
                [&](float u, float v) { return skin.body(u, v); });
        for (int face : {-1, 1}) {
            surface(Rorqual::DORSAL, 32, 12, 1, 0, 1,
                    [&](float u, float v) { return skin.dorsal(u, v, face); });
            for (int side : {-1, 1})
                surface(Rorqual::FLIPPER, 58, 16, 1, -1, 1,
                        [&](float u, float v) { return skin.fin(u, v, side, face); });
            surface(Rorqual::FLUKE, 52, 16, 1, 0, 1,
                    [&](float u, float v) { return skin.fluke(u, v, face); });
        }
        mesh.build();
    }
    V shade(const Hit &hit, V ray) {
        auto &f = mesh.skin[hit.tri];
        float w = 1 - hit.u - hit.v;
        P uv = f.uv[0] * w + f.uv[1] * hit.u + f.uv[2] * hit.v;
        V n = norm(f.n[0] * w + f.n[1] * hit.u + f.n[2] * hit.v);
        if (dot(n, ray) > 0)
            n = n * -1;
        const auto &tri = mesh.face[hit.tri];
        V d = (tri.a + tri.e * hit.u + tri.f * hit.v - eye) / size;
        // Eye texture follows the flank in its local tangent frame, including
        // the far eye. It cannot paint over an intervening flipper.
        V q = flip(d);
        P e = {dot(q, skin.turned({1, 0, 0})), dot(q, skin.turned({0, 1, 0}))};
        P local = rot(e, skin.a.pitch) * skin.L;
        V normal = {n.x, -n.y, -dot(n, ray)};
        auto part = Rorqual::Part(f.id);
        V color = skin.material(part, normal, uv, local.x, local.y);
        if (part == Rorqual::BODY && len(e) < 6 * Rorqual::EYE && abs(uv.x - .231f) < .06f) {
            static const Pyramid empty;
            P iris = e / Rorqual::EYE;
            if (!skyline.all.empty()) {
                // Place the close-up in front of the skyline. Its optical axis
                // faces the city, so rotate the outgoing ray half a turn.
                V cornea = norm(flip(skin.turned({iris.x * .52f, iris.y * .63f, 1})));
                V reflected = ray - cornea * (2 * dot(ray, cornea));
                V dir = {-reflected.x, reflected.y, -reflected.z};
                Shader glass{skyline, water, 19, 0};
                V town = glass.reflected({40, 675, 1250}, dir, dir, 1400, 1);
                skin.shadeEye(color, iris, empty, &town);
            } else {
                const auto &mirror = skin.c.city > 0 ? Plate::before(skin.p.cache) : empty;
                skin.shadeEye(color, iris, mirror);
            }
        }
        return color;
    }
};

struct Pod {
    vector<std::unique_ptr<Swimmer>> animals;
    void place(Plate &p, Scene &scene) {
        for (size_t i = 0; i < p.c.whales.size(); i++) {
            if (p.c.whales[i].gone >= 1)
                continue;
            auto whale = std::make_unique<Swimmer>(p, i, p.c.town);
            whale->build(false);
            scene.all.push_back(::Instance::turned(whale->mesh));
            animals.push_back(std::move(whale));
        }
        p.animalHit = [this](const ::Mesh *m, const Hit &h, V ray, V &color) {
            for (auto &a : animals)
                if (m == &a->mesh) {
                    color = a->shade(h, ray);
                    return true;
                }
            return false;
        };
    }
    string name(const ::Mesh *m) const {
        for (auto &a : animals)
            if (m == &a->mesh)
                return a->calf ? "calf" : "mother";
        return "environment";
    }
};
} // namespace city
