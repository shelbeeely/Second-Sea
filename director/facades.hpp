#pragma once
#include "animals.hpp"
#include "letters.h"

namespace city {
// One secondary BVH for the nearby parts of the skyline. Work in each
// setback's local axes. The distant CITY surface remains behind the glazing.
struct Facades {
    ::Mesh mesh;
    int windows = 0, ribs = 0, services = 0, ornaments = 0, signs = 0;
    void build(Scene &scene, V eye, float scale, float pitch, const vector<FacadeWall> &added = {}) {
        if (scale <= 0)
            return;
        mesh.facadeScale = scale;
        Builder b(mesh);
        const auto &original = town().facades;
        for (size_t i=0; i<original.size()+added.size(); ++i) {
            const auto &wall = i < original.size() ? original[i] : added[i-original.size()];
            b.O = wall.origin;
            b.X = wall.right;
            b.Z = cross(b.X, b.Y);
            V delta = eye - b.O;
            float x = dot(delta, b.X), y = delta.y, z = dot(delta, b.Z);
            auto range = [&](float a, float c, float d, float e) {
                return sqrtf(sq(x - clamp(x, a, c)) + sq(y - clamp(y, d, e)) + sq(z)) / scale;
            };
            float w = wall.width, h = wall.height;
            if (z < -5 || range(0, w, 0, h) > 240)
                continue;
            P grid = roomGrid(wall.id, pitch);
            float cw = grid.x, ch = grid.y;
            // Each address has a stable name. Mount the enamel backing
            // beyond the existing concrete fins at the fourth row.
            float belt = 3.5f * ch;
            if (wall.shop && w >= 32 && h > belt + 5 &&
                range(.10f * w, .90f * w, belt - 4, belt + 4) < 240) {
                const char *names[] = {"HOTEL", "ATLAS", "LUX", "ARCADE", "MUSE"};
                const char *word = names[wall.id % 5];
                float cap = min(ch * .52f, w * .72f / Letters::width(word, 1, .26f));
                float half = Letters::width(word, cap, .26f) * .5f + 1, mid = w * .5f,
                      front = .031f * w + .35f;
                b.mat = IRON;
                b.id = 0;
                b.box(mid - half, mid + half, belt - cap * .68f, belt + cap * .68f, 0, front, .15f);
                b.mat = BRASS;
                for (int side : {-1, 1}) {
                    float v = belt + side * cap * .61f;
                    b.tube({{mid - half, v, front}, {mid + half, v, front}}, .095f);
                }
                b.mat = NEON;
                Letters::write(b, word, {mid, belt, front + .24f}, cap, .042f * cap, 0);
                signs++;
            }
            int i0 = int(ceilf(wall.u / cw)), i1 = int(floorf((wall.u + w) / cw));
            int j0 = int(ceilf(wall.v / ch)), j1 = int(floorf((wall.v + h) / ch));
            for (int i = i0; i < i1; i++) {
                float a = i * cw - wall.u, c = a + cw, mid = a + .5f * cw;
                if (range(a, c, 0, h) > 185)
                    continue;
                b.id = 0;
                if (i % 4 == 0) {
                    b.mat = BRONZE;
                    b.box(a - .19f, a + .19f, 0, h, 0, .68f, .09f);
                    b.tube({{a, 0, .68f}, {a, h, .68f}}, .13f);
                    ribs++;
                }
                // A utility bay at the edge of each setback. The fixed
                // risers span the wall, fittings are added by floor.
                bool utility = i1 - i0 >= 4 && i == i1 - 1;
                if (utility && range(a, c, 0, h) < 135) {
                    b.mat = IRON;
                    b.box(a, c, 0, h, .01f, .28f);
                    for (int k = 0; k < 3; k++) {
                        float u = a + cw * (.22f + .24f * k), r = k == 0 ? .32f : .12f;
                        b.mat = k == 0 ? BRONZE : BRASS;
                        b.tube({{u, 0, .3f}, {u, .65f, .91f}, {u, h - .65f, .91f}, {u, h, .3f}}, r, r,
                               10);
                    }
                    services++;
                    for (int j = j0; j < j1; j++) {
                        float v = j * ch - wall.v;
                        if (range(a, c, v, v + ch) > 90)
                            continue;
                        b.mat = IRON;
                        b.box(a, c, v, v + .28f, .25f, 1.31f, .05f);
                        if (j % 3 == 0) {
                            b.box(a, c, v + 1, v + 3, .24f, 1.39f);
                            b.mat = BRONZE;
                            for (int k = 0; k < 6; k++)
                                b.box(a + .15f, c - .15f, v + 1.15f + k * .3f, v + 1.29f + k * .3f,
                                      1.38f, 1.66f, .04f);
                        }
                    }
                    continue;
                }
                for (int j = j0; j < j1; j++) {
                    float v = j * ch - wall.v, dist = range(a, c, v, v + ch);
                    if (dist > 110)
                        continue;
                    b.id = 0;
                    if (j % 8 == 3) {
                        b.mat = IRON;
                        b.box(a, c, v + .19f * ch, v + .81f * ch, 0, .54f);
                        if (dist < 76) {
                            b.mat = BRASS;
                            for (int k = -2; k <= 2; k++) {
                                float u = mid + k * cw * .15f;
                                b.box(u - .04f * cw, u + .04f * cw, v + .25f * ch,
                                      v + (.76f - abs(k) * .09f) * ch, .52f, .85f, .15f);
                            }
                            for (int s : {-1, 1})
                                b.tube({{mid, v + .21f * ch, .99f},
                                        {mid + s * .43f * cw, v + .45f * ch, .99f}},
                                       .1f);
                            ornaments++;
                        }
                        continue;
                    }
                    // The window is set back from a projecting surround.
                    // Reuse unwrapped room UVs so the occupants' lights
                    // agree at both levels of detail.
                    float l = a + .345f * cw, r = a + .655f * cw, lo = v + .33f * ch, hi = v + .67f * ch;
                    float depth = .15f + .38f * ss(110, 65, dist);
                    b.mat = BRONZE;
                    b.box(l - .19f, l, lo, hi, 0, depth, .05f);
                    b.box(r, r + .19f, lo, hi, 0, depth, .05f);
                    b.box(l - .2f, r + .2f, lo - .24f, lo, 0, depth + .11f, .06f);
                    b.box(l - .2f, r + .2f, hi, hi + .18f, 0, depth, .05f);
                    float split = lo + .5f * (hi - lo);
                    b.mat = FACADE_GLASS;
                    b.id = wall.id;
                    auto pane = [&](float bottom, float top) {
                        auto uv = [&](float u, float t) { return P{u + wall.u, t + wall.v}; };
                        V A{l, bottom, .065f}, B{r, bottom, .065f}, C{r, top, .065f}, D{l, top, .065f};
                        b.tri(A, B, C, uv(l, bottom), uv(r, bottom), uv(r, top));
                        b.tri(A, C, D, uv(l, bottom), uv(r, top), uv(l, top));
                    };
                    pane(lo, split);
                    pane(split, hi);
                    windows++;
                    if (dist < 62) {
                        b.mat = BRONZE;
                        b.id = 0;
                        b.tube({{l, split, .16f}, {r, split, .16f}}, .078f);
                        for (float u : {l, r})
                            b.tube({{u, lo, depth}, {u, hi, depth}}, .071f);
                    }
                }
            }
        }
        if (!mesh.face.empty()) {
            mesh.build();
            scene.all.push_back(::Instance::turned(mesh));
        }
    }
    J stats() const {
        return {{"windows", windows},     {"ribs", ribs},   {"utilityBays", services},
                {"ornaments", ornaments}, {"signs", signs}, {"triangles", mesh.face.size()}};
    }
};
} // namespace city
