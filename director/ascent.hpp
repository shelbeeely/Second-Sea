#pragma once
#include "cabin.hpp"
namespace city {
// Local clock starts after the final dark frame. It excludes the loading card.
struct Ascent {
    double start=0, duration=0;
    float begin=0, settle=0, height=0, climb=5;
    V from{},to{},aim{};
    void configure(const J &a,double last) {
        start=ceil(last*FPS)/FPS;
        duration=a.at("seconds").get<int>();
        begin=a.at("rise"); settle=a.at("settle"); height=a.at("height"); climb=a.value("climb",5.f);
        from=vec(a.at("wideFrom")); to=vec(a.at("wideTo")); aim=vec(a.at("wideAim"));
        require(a.at("seconds").is_number_integer() && duration>0 && duration<=60 &&
                begin>=0 && begin<settle && settle<=duration && height>0 && height<=50 && climb>0 && climb<=8,
                "invalid station ascent");
    }
    bool active(double t) const { return duration && t>=start; }
    // The film goes out with its last chord, and the last picture of it is black.
    float fade(double t) const { return ss(duration-1./FPS,duration-1.4f,t-start); }
    float progress(double t) const { return ss(begin,settle,t-start); }

    // Up out of the lock, past the lamps in the marble, to the landing. A real room, seen from the passenger's place.
    void draw(double time, int w, int h, vector<unsigned char> &rgb) const {
        const float t = time - start, light = ss(0, 1, t) * fade(time);
        const float eye = 1.25f - climb * (1 - progress(time));     // above the floor of the landing
        const float wet = ss(-.9f, -.1f, eye);
        const auto &frame = Room::frame(w, h);
        rgb.assign(size_t(w) * h * 3, 0);
        auto map = [&](V p) { p.y += eye - Room::EYE.y; return Room::landing(p); };
        const V up{0, Room::EYE.y - eye, 0};
        const Room::Light lights[] = {{V{-.42f, -1.02f, -1.0f} + up, V{.30f, .29f, .15f}}, {V{.42f, -1.02f, -1.0f} + up, V{.30f, .29f, .15f}},
                                      {V{.2f, 3.9f, -4.9f} + up, V{4.6f, 3.1f, 1.7f} * wet}, {V{0, 2.6f, -10.4f} + up, V{1.6f, 3.6f, 3.1f}},
                                      {V{-3.7f, 2.4f, -5.65f} + up, V{5.2f, 3.6f, 1.8f} * wet}, {V{3.7f, 2.4f, -5.65f} + up, V{5.2f, 3.6f, 1.8f} * wet}};
        vector<float> close(Room::taken() ? size_t(w) * h : 0);
        #pragma omp parallel for schedule(dynamic, 2)
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            const size_t at = size_t(j) * w + i;
            if (frame.cover[at] >= 1) continue;
            V sum{};
            const int many = w <= 1440 ? 4 : 2;
            for (int s = 0; s < many; s++) {
                float u = (2 * (i + .25f + .5f * (s & 1)) - w) / h, v = 1 - 2 * (j + .25f + .5f * (many == 2 ? s & 1 : s >> 1)) / h;
                // Water runs off the glass once the window is above it.
                const float run = wet * ss(9.f, 5.f, t - begin - 3) * (Room::fbm(u * 9, v * 2.2f + t * 1.7f) - .5f);
                const float ru = u + .05f * run + .006f * (1 - wet) * sinf(17 * v + 3 * t), rv = v + .03f * run;
                const V d = norm(V{ru * Room::LENS, rv * Room::LENS, -1});
                auto hit = Room::march(map, Room::EYE, d, 17, 170);
                // Down in the lock the light of the hall falls through the water, in shafts that wander.
                const float shafts = (.45f + 1.3f * ss(-1.f, 1.1f, v)) * (.65f + .8f * Room::fbm(u * 2.6f + .25f * v + .10f * t, 3 + .05f * t));
                const V sea = V{.0045f, .024f, .024f} * mix(shafts, .10f, wet);
                V c = sea;
                if (hit.hit) {
                    if (!close.empty()) close[at] = 1 / std::max(.25f, hit.t * -d.z);
                    if (hit.mat == Room::BULB) c = V{1.75f, 1.30f, .68f} * (.16f + .95f * powf(std::max(0.f, -dot(hit.n, d)), 1.4f));   // frosted glass, brightest where one looks straight in
                    else if (hit.mat == Room::SLIT) c = V{.085f, .27f, .24f} * (.75f + .35f * Room::fbm(hit.p.x * 5, (hit.p.y + eye) * 2)) * (fabsf(hit.p.y + eye - Room::EYE.y - 1.55f) < .05f ? .3f : 1.f);
                    else {
                        // The pattern belongs to the building, not to the window.
                        V local = hit.p;
                        hit.p.y += eye - Room::EYE.y;
                        float shine;
                        const V paint = Room::skin(hit.mat, hit.p, shine), flat = Room::skin(hit.mat, local, shine);
                        hit.p = local;
                        c = Room::lit(map, hit, Room::EYE, lights, 6, V{.030f, .045f, .045f});
                        c = V{c.x * paint.x / std::max(flat.x, .004f), c.y * paint.y / std::max(flat.y, .004f), c.z * paint.z / std::max(flat.z, .004f)};
                    }
                    c = mix(sea, c, expf(-hit.t * mix(.22f, .012f, wet)));
                }
                if (wet < 1) {
                    for (int k = 0; k < 2; k++) {                          // the two lamps glow in the water before them
                        const V to = lights[k].at - Room::EYE;
                        const float along = std::clamp(dot(to, d), 0.f, hit.hit ? hit.t : 17.f), off = length(to - d * along);
                        c += lights[k].power * ((1 - wet) * (.16f * expf(-3.2f * off) + .035f * expf(-.9f * off)));
                    }
                    c += V{.16f, .22f, .20f} * (Room::bubbles(u, v, t, -climb * progress(time), 1.1f, .10f) * (1 - wet));
                }
                sum += c * (1 - .5f * std::max(0.f, run)) + V{.018f, .020f, .018f} * std::max(0.f, run - .20f);
            }
            sum = sum * (light / many * (.99f + .01f * sinf(17 * t)));
            const float v[] = {sum.x, sum.y, sum.z};
            for (int q = 0; q < 3; q++) rgb[3 * at + q] = Room::byte(v[q]);
        }
        Room::surround(rgb, w, h, .02f * light + .03f * wet * light);
        Room::take(rgb, w, h, std::move(close), true, 9, time);
    }
};
}
