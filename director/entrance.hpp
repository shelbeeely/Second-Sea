#pragma once
#include "animals.hpp"

namespace city {
// The INTO_CITY export uses raw Max coordinates, with the bevel facing -Z.
// Its radial centre and extruded depth would be lost by unit-box fitting.
inline void buildEntrance(::Mesh &station, const fs::path &path) {
    auto letters = readObj(path, false);
    require(letters.points.size() == 408 && letters.faces.size() == 780,
            "expected the 408-vertex INTO_CITY lettering export");
    Builder b(station);
    Entrance::build(b, true);
    Entrance::sloped(b);
    constexpr int k = Entrance::ARCHES - 1;
    constexpr float scale = Entrance::ROUND[k] / 436.f;
    constexpr float front = Entrance::EXPORT_DEPTH + 1;
    b.mat = ARCH;
    b.id = Entrance::LETTER + k;
    for (auto &v : letters.points) {
        const float radius = std::hypot(v.x, v.y);
        require(radius > 400 && radius < 472 && v.z > -176 && v.z < -151 && v.y > 0,
                "unexpected INTO_CITY coordinate system");
        v = {-v.x * scale, v.y * scale, front - (v.z + 175.5654f) * scale};
    }
    for (auto f : letters.faces)
        b.tri(letters.points[f.a], letters.points[f.b], letters.points[f.c]);

    // The source ends at T. Complete the final Y in the remaining arc
    // with the same stroke weight, facing and depth as the other capitals.
    constexpr float angle = .695f;
    auto stroke = [&](vector<P> outline) {
        for (auto &p : outline) {
            const float r = p.y + 436.f;
            p = {(p.x * cosf(angle) + r * sinf(angle)) * scale,
                 (r * cosf(angle) - p.x * sinf(angle)) * scale};
        }
        b.slab(outline, front - 24.1373f * scale, front);
    };
    stroke({{-6,-31},{6,-31},{6,-5},{-6,-5}});
    stroke({{-6,-5},{0,8},{-10,31},{-23,31}});
    stroke({{6,-5},{23,31},{10,31},{0,8}});
    stroke({{-6,-5},{6,-5},{0,8}});
    station.build();
}
} // namespace city
