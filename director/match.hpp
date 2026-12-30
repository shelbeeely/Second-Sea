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
// The directed beacon camera uses units of one Fresnel radius.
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
    if(p.c.opens)lampView(p,v);
    else if(p.c.shot==4)Crash::dive(p,p.c.local);
    else Crash::draw(p,p.c.local);
}
// Shortest-arc lens orientation for the return to the original wide shot.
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
