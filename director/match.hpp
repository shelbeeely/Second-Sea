#pragma once
#include "animals.hpp"
namespace city {
inline View lens(const Frame &f, float scale) {
    View v;
    v.eye = f.cam.eye;
    v.right = f.right;
    v.up = f.up;
    v.fwd = f.forward;
    v.F = f.focal / scale;
    v.center = {WIDTH * .5f, HEIGHT * .5f};
    return v;
}
// The match cut has two physical spaces. A unit is an iris radius in one
// and one Fresnel radius in the other. The optical axis is shared.
inline void lampView(Plate &lamp, const View &v) {
    const auto basis = Cut(Cut::marks[1]).view();
    auto rotate = [&](V a) { return basis.right * a.x + basis.up * a.y - basis.fwd * a.z; };
    lamp.cam = v;
    lamp.cam.eye = rotate(v.eye) * 12.2f;
    lamp.cam.right = rotate(v.right);
    lamp.cam.fwd = rotate(v.fwd);
    lamp.cam.up = rotate(v.up);
    lamp.c.lamp = lamp.cam.project({});
    lamp.c.size = lamp.cam.F / max(1.f, dot(lamp.cam.eye * -1, lamp.cam.fwd));
    lamp.c.lens = v.F;
    lamp.set.all.clear();
    lamp.stage();
    lamp.c.horizon = v.center.y + v.F * lamp.cam.fwd.y / max(.05f, lamp.cam.up.y);
    lamp.split();
}
inline void match(Plate &p, const View &v) {
    auto &c = p.c;
    P anchor = v.project({});
    if (c.opens)
        lampView(p, v);
    else {
        p.abyss();
        Swimmer whale(p, 0, v, true);
        whale.build(true);
        const float fade =
            c.shot == 4 ? ss(Cut::marks[5] - Plate::OVER - 1, Cut::marks[5] - 4, c.frame) : 0;
        if (fade < 1) {
            for (int j = 0; j < p.h; j++)
                for (int i = 0; i < p.w; i++) {
                    V sum;
                    for (int sample = 0; sample < 4; sample++) {
                        V ray = v.ray((i + .25f + .5f * (sample % 2)) * p.px,
                                      (j + .25f + .5f * (sample / 2)) * p.px);
                        Hit hit;
                        if (whale.mesh.cast<false>(v.eye, ray, hit))
                            sum += whale.shade(hit, ray);
                        else
                            sum += p.pix(i, j);
                    }
                    p.pix(i, j) = sum * .25f;
                }
            if (c.shot == 4)
                p.focus(anchor, 300, 1150, 11 * (1 - c.near));
            p.snow(c.shot == 4 ? 700 : 900, 1 - c.near);
        }
        if (fade > 0) {
            Plate lamp(Cut::marks[1] + c.frame - Cut::marks[5], p.w, p.cache, false, false, 1);
            lamp.rig.reflections = p.rig.reflections;
            lampView(lamp, v);
            for (size_t i = 0; i < p.img.size(); i++)
                p.img[i] = mix(p.img[i], lamp.img[i], fade);
        }
    }
    if (c.kindle > .003f && dot(v.eye, v.fwd) < 0) {
        float radius = v.F / max(.01f, -dot(v.eye, v.fwd));
        p.box(0, 0, WIDTH, HEIGHT, [&](V &color, float x, float y) {
            float d = len(P{x, y} - anchor) / radius;
            color += V{1, .60f, .26f} *
                     (c.kindle * (1.5f * expf(-sq(d / .75f)) + .24f * expf(-sq(d / 2.05f))));
        });
    }
}
// Shortest-arc lens orientation for the return to the original bottle shot.
inline View dock(View from, const View &to, float t) {
    if (t <= 0)
        return from;
    if (t >= 1)
        return to;
    V axis = cross(from.fwd, to.fwd);
    float sine = sqrtf(dot(axis, axis)), angle = atan2f(sine, dot(from.fwd, to.fwd));
    axis = sine < 1e-6f ? from.up : axis / sine;
    auto turn = [](V p, V n, float a) {
        return p * cosf(a) + cross(n, p) * sinf(a) + n * (dot(n, p) * (1 - cosf(a)));
    };
    V end = turn(from.right, axis, angle);
    float roll = atan2f(dot(cross(end, to.right), to.fwd), dot(end, to.right));
    from.fwd = norm(turn(from.fwd, axis, t * angle));
    from.right = norm(turn(turn(from.right, axis, t * angle), from.fwd, t * roll));
    from.up = norm(cross(from.right, from.fwd));
    from.eye = mix(from.eye, to.eye, t);
    from.center = mix(from.center, to.center, t);
    from.F = mix(from.F, to.F, t);
    return from;
}
} // namespace city
