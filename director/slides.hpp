#pragma once
#include "cabin.hpp"
#include "letters.h"
// The eight lantern slides, drawn for this film out of plain shapes: a print of flat greys, cut like a lino block and
// scratched by use. x runs from -1.42 to 1.42 and y from -1 at the foot to 1 at the head.
namespace city {
struct Slide {
    static constexpr int W = 960, H = 674;
    static constexpr float X = 1.4243f;
    vector<float> ink = vector<float>(W * H, 0.f);
    using Line = vector<P>;

    template <class Shape, class Tone> void paint(P lo, P hi, const Shape &inside, const Tone &tone) {
        const float s = 2.f / H;
        const int x0 = std::max(0, int((lo.x + X) / s) - 2), x1 = std::min(W, int((hi.x + X) / s) + 3),
                  y0 = std::max(0, int((1 - hi.y) / s) - 2), y1 = std::min(H, int((1 - lo.y) / s) + 3);
        for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) {
            const float x = (i + .5f) * s - X, y = 1 - (j + .5f) * s, c = ss(.7f * s, -.7f * s, inside(x, y));
            if (c > 0) { float &p = ink[j * W + i]; p = mix(p, tone(x, y), c); }
        }
    }
    // A closed outline, sharp or run smoothly through its corners.
    template <class Tone> void area(Line p, const Tone &tone, bool smooth = true) {
        if (smooth) {
            Line q;
            const int n = p.size();
            for (int i = 0; i < n; i++) for (int k = 0; k < 6; k++) {
                const P a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n], d = p[(i + 2) % n];
                const float t = k / 6.f;
                q.push_back(b + (c - a) * (.5f * t) + (a * 2 - b * 5 + c * 4 - d) * (.5f * t * t) + (b * 3 - a - c * 3 + d) * (.5f * t * t * t));
            }
            p.swap(q);
        }
        P lo = p[0], hi = p[0];
        for (P v : p) { lo = {std::min(lo.x, v.x), std::min(lo.y, v.y)}; hi = {std::max(hi.x, v.x), std::max(hi.y, v.y)}; }
        paint(lo, hi, [&](float x, float y) { return Room::polygon(x, y, p.data(), p.size()); }, tone);
    }
    void area(Line p, float tone, bool smooth = true) { area(std::move(p), [tone](float, float) { return tone; }, smooth); }
    void box(float x0, float y0, float x1, float y1, float tone) { area({{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}, tone, false); }
    static float stroke(float x, float y, const Line &p, const vector<float> &r) {
        float d = 1e9f;
        for (size_t i = 1; i < p.size(); i++) {
            const P a = p[i - 1], e = p[i] - a, w{x - a.x, y - a.y};
            const float h = std::clamp(dot(w, e) / (dot(e, e) + 1e-9f), 0.f, 1.f);
            d = std::min(d, len(w - e * h) - mix(r[std::min(i - 1, r.size() - 1)], r[std::min(i, r.size() - 1)], h));
        }
        return d;
    }
    template <class Tone> void line(const Line &p, const vector<float> &r, const Tone &tone) {
        P lo{9, 9}, hi{-9, -9};
        const float m = *std::max_element(r.begin(), r.end());
        for (P v : p) { lo = {std::min(lo.x, v.x - m), std::min(lo.y, v.y - m)}; hi = {std::max(hi.x, v.x + m), std::max(hi.y, v.y + m)}; }
        paint(lo, hi, [&](float x, float y) { return stroke(x, y, p, r); }, tone);
    }
    void line(const Line &p, float r, float tone) { line(p, vector<float>{r}, [tone](float, float) { return tone; }); }
    // A limb: dark at the edge, with the light on the side it comes from.
    void limb(const Line &p, const vector<float> &r, float tone, P light = {-.5f, .7f}) {
        vector<float> out = r;
        for (float &v : out) v += .013f;
        line(p, out, [&](float, float) { return .05f; });
        line(p, r, [&](float x, float y) {
            const float d = stroke(x, y, p, r), e = stroke(x + .02f * light.x, y + .02f * light.y, p, r);
            return std::clamp(tone * (.62f + 24.f * (e - d)) + .25f * ss(-.012f, 0, d) * ss(.004f, .016f, e - d), .06f, 1.f);
        });
    }
    void words(const char *s, float x, float y, float cap, float thick, float tone, float lean = 0) {
        x -= Letters::width(s, cap, .24f) / 2;
        for (; *s; s++) {
            const auto g = Letters::glyph(*s);
            for (const auto &run : g.stroke) {
                Line p;
                for (P q : run) p.push_back({x + (q.x + lean * q.y) * cap, y + q.y * cap});
                line(p, thick, tone);
            }
            x += (g.wide + .24f) * cap;
        }
    }
    template <class F> void ground(const F &f) { paint({-X, -1}, {X, 1}, [](float, float) { return -1.f; }, f); }
    static float rays(float x, float y, P o, int n) { const float a = atan2f(y - o.y, x - o.x) * n / PI; return fabsf(a - floorf(a) - .5f) * 2; }

    void dome(float x, float y, float s, float tone) {
        box(x - s, y, x + s, y + .32f * s, tone * .7f);
        for (int k = -4; k <= 4; k++) box(x + k * s * .21f - .035f * s, y + .03f, x + k * s * .21f + .035f * s, y + .27f * s, tone * 1.5f);
        box(x - .62f * s, y + .32f * s, x + .62f * s, y + .62f * s, tone * .8f);
        for (int k = -3; k <= 3; k++) box(x + k * s * .17f - .025f * s, y + .36f * s, x + k * s * .17f + .025f * s, y + .58f * s, tone * 1.5f);
        Line p;
        for (int k = 0; k <= 16; k++) p.push_back({x + .52f * s * cosf(PI * k / 16), y + .62f * s + .62f * s * sinf(PI * k / 16)});
        area(p, [=](float u, float v) { return tone * (1.25f - .8f * (u - x) / s) * (.85f + .25f * cosf(38 * (u - x) / s / (1.1f - .8f * (v - y - .6f * s) / s))); }, false);
        box(x - .09f * s, y + 1.2f * s, x + .09f * s, y + 1.42f * s, tone);
        box(x - .02f * s, y + 1.4f * s, x + .02f * s, y + 1.66f * s, tone);
    }
    void emblem() {
        ground([](float, float) { return .93f; });
        const P sun{0, -.36f};
        for (int k = 0; k < 21; k++) {
            const float a = PI * (k + .5f) / 21, r = (k & 1 ? .56f : .70f) - .10f * sinf(a);
            const P d{cosf(a), sinf(a)}, n{-d.y, d.x};
            area({sun + d * .17f + n * .020f, sun + d * r, sun + d * .17f - n * .020f}, .16f, false);
        }
        for (int k = 0; k < 6; k++) { const float y = -.40f - .055f * k, x = sqrtf(std::max(0.f, .50f - y * y)) - .03f; box(-x, y - .016f, x, y + .012f, .16f); }
        area({{-.30f, -.60f}, {-.24f, -.40f}, {-.13f, -.33f}, {-.105f, .22f}, {-.07f, .24f}, {-.055f, .40f}, {.055f, .40f}, {.07f, .24f}, {.105f, .22f}, {.13f, -.33f}, {.24f, -.40f}, {.30f, -.60f}}, .13f, false);
        area({{-.045f, .39f}, {-.075f, .50f}, {-.035f, .60f}, {-.028f, .50f}, {0, .47f}, {.028f, .50f}, {.035f, .60f}, {.075f, .50f}, {.045f, .39f}}, .13f, false);
        paint({-.8f, -.8f}, {.8f, .8f}, [](float x, float y) { return fabsf(hypotf(x, y) - .73f) - .013f; }, [](float, float) { return .16f; });
    }
    void flame(P at, float s) {
        area({at, at + P{-.11f, .10f} * s, at + P{-.12f, .28f} * s, at + P{-.03f, .46f} * s, at + P{-.02f, .70f} * s, at + P{.10f, .48f} * s, at + P{.07f, .38f} * s, at + P{.15f, .22f} * s, at + P{.10f, .06f} * s}, 1.f);
        area({at + P{0, .04f} * s, at + P{-.05f, .13f} * s, at + P{-.01f, .33f} * s, at + P{.05f, .13f} * s}, .72f);
    }
    void incinerate() {
        ground([](float x, float y) { return .10f + .62f * expf(-1.9f * (sq(x) + sq(y - .16f))) * (.8f + .3f * rays(x, y, {0, .10f}, 18)); });
        // One hand strikes the flame, another brings the cigarette to it.
        limb({{1.45f, -.62f}, {.95f, -.36f}, {.70f, -.22f}}, {.19f, .16f, .15f}, .22f);
        limb({{.80f, -.27f}, {.58f, -.14f}, {.46f, -.08f}}, {.12f, .13f, .10f}, .78f);
        limb({{.50f, -.20f}, {.36f, -.20f}, {.31f, -.12f}}, {.05f, .045f, .04f}, .74f);
        limb({{.52f, -.13f}, {.35f, -.12f}, {.27f, -.05f}}, {.05f, .045f, .04f}, .78f);
        limb({{.54f, -.05f}, {.34f, -.03f}, {.20f, .03f}}, {.055f, .047f, .038f}, .82f);
        limb({{.55f, .02f}, {.40f, .11f}, {.20f, .07f}}, {.055f, .05f, .036f}, .88f);
        flame({.15f, .09f}, .62f);
        limb({{-1.45f, -.50f}, {-1.05f, -.24f}, {-.86f, -.12f}}, {.13f, .10f, .085f}, .30f, {.6f, .6f});
        limb({{-.90f, -.14f}, {-.72f, -.02f}, {-.62f, .04f}}, {.075f, .085f, .07f}, .84f, {.6f, .6f});
        for (int k = 0; k < 3; k++) limb({{-.66f, -.06f + .07f * k}, {-.50f, .0f + .08f * k}, {-.40f, .07f + .055f * k}}, {.034f, .030f, .022f}, .86f, {.6f, .6f});
        line({{-.46f, .20f}, {-.03f, .28f}}, .022f, .97f);
        line({{-.05f, .277f}, {-.02f, .283f}}, .025f, .40f);
        line({{-.02f, .30f}, {.02f, .42f}, {-.05f, .52f}, {.01f, .66f}}, {.008f, .014f, .010f, .004f}, [](float, float) { return .86f; });
        words("FIRE AT YOUR FINGERTIPS", 0, .76f, .125f, .013f, .97f, .18f);
        box(-X, -.94f, X, -.47f, .05f);
        words("INCINERATE", 0, -.85f, .29f, .030f, .97f, .12f);
    }
    void man(P o, float s, float tone) {      // head and shoulders, three quarters
        area({o + P{-.62f, -.95f} * s, o + P{-.60f, -.38f} * s, o + P{-.34f, -.16f} * s, o + P{-.10f, -.06f} * s, o + P{.14f, -.07f} * s, o + P{.38f, -.18f} * s, o + P{.58f, -.42f} * s, o + P{.62f, -.95f} * s}, tone * .30f);
        area({o + P{-.10f, -.05f} * s, o + P{.02f, -.40f} * s, o + P{.13f, -.06f} * s}, .85f, false);
        area({o + P{.00f, -.12f} * s, o + P{-.03f, -.52f} * s, o + P{.03f, -.60f} * s, o + P{.07f, -.52f} * s, o + P{.04f, -.12f} * s}, .10f, false);
        area({o + P{-.13f, .10f} * s, o + P{-.15f, .33f} * s, o + P{-.06f, .46f} * s, o + P{.10f, .45f} * s, o + P{.17f, .32f} * s, o + P{.17f, .18f} * s, o + P{.215f, .10f} * s, o + P{.17f, .06f} * s, o + P{.165f, -.02f} * s, o + P{.09f, -.09f} * s, o + P{-.03f, -.08f} * s, o + P{-.10f, .0f} * s},
             [=](float x, float y) { return .82f - .55f * ss(.02f, -.14f, (x - o.x) / s) - .15f * ss(.05f, -.08f, (y - o.y) / s); });
        // Hair, brow, eye, moustache.
        area({o + P{-.17f, .10f} * s, o + P{-.19f, .36f} * s, o + P{-.08f, .53f} * s, o + P{.12f, .52f} * s, o + P{.19f, .38f} * s, o + P{.06f, .38f} * s, o + P{-.06f, .30f} * s, o + P{-.10f, .16f} * s}, .07f);
        line({o + P{.05f, .245f} * s, o + P{.16f, .255f} * s}, .014f * s, .08f);
        line({o + P{-.04f, .255f} * s, o + P{.02f, .245f} * s}, .012f * s, .08f);
        line({o + P{.09f, .20f} * s, o + P{.13f, .20f} * s}, .013f * s, .06f);
        line({o + P{-.02f, .20f} * s, o + P{.01f, .20f} * s}, .012f * s, .06f);
        line({o + P{.07f, .065f} * s, o + P{.17f, .055f} * s}, .015f * s, .10f);
        line({o + P{.09f, .02f} * s, o + P{.15f, .02f} * s}, .008f * s, .25f);
    }
    void desk() {
        ground([](float x, float y) { return (.17f + .11f * cosf(21 * x + 1.5f * sinf(3 * y))) * (1.1f - .4f * fabsf(x)); });
        area({{-1.3f, -1.1f}, {-1.34f, -.1f}, {-1.20f, .30f}, {-.95f, .36f}, {-.80f, .10f}, {-.70f, -1.1f}}, .11f);
        for (int k = 0; k < 5; k++) line({{-1.24f + .02f * k, .12f - .2f * k}, {-1.23f + .02f * k, .12f - .2f * k}}, .016f, .45f);
        man({-.42f, .22f}, .88f, .60f);
        area({{-1.5f, -1.05f}, {-1.5f, -.70f}, {1.5f, -.62f}, {1.5f, -1.05f}}, .09f, false);
        line({{-1.5f, -.70f}, {1.5f, -.62f}}, .008f, .55f);
        limb({{-.86f, -.28f}, {-.78f, -.62f}, {-.36f, -.58f}}, {.15f, .13f, .10f}, .20f);
        limb({{-.32f, -.57f}, {-.16f, -.56f}}, {.075f, .085f}, .85f);
        for (int k = 0; k < 4; k++) line({{-.20f + .05f * k, -.54f}, {-.19f + .05f * k, -.60f}}, .005f, .15f);
        limb({{.06f, -.42f}, {.22f, -.30f}, {.12f, -.02f}}, {.13f, .11f, .08f}, .20f);
        limb({{.11f, .05f}, {.09f, .13f}}, {.075f, .065f}, .85f);
        line({{-.27f, .265f}, {.02f, .20f}, {.06f, .22f}}, .013f, .72f);
        area({{.03f, .17f}, {.02f, .30f}, {.13f, .31f}, {.12f, .18f}}, .30f);
        for (int k = 0; k < 3; k++) line({{.08f, .34f}, {.13f + .03f * k, .48f}, {.04f + .06f * k, .62f}, {.14f + .05f * k, .82f}}, {.006f, .016f, .018f, .004f}, [k](float, float) { return .42f + .1f * k; });
        words("FROM THE", .83f, .52f, .15f, .015f, .95f, .16f);
        words("DESK OF", .86f, .27f, .15f, .015f, .95f, .16f);
        words("RYAN", .86f, -.02f, .21f, .026f, .98f);
    }
    void field() {
        ground([](float x, float y) { return y > -.28f ? .95f - .22f * rays(x, y, {.35f, -.1f}, 14) * ss(-.3f, 1.f, y) : .60f; });
        // Furrows run to the horizon.
        for (int k = -9; k <= 9; k++) area({{.55f + .03f * k, -.29f}, {.55f + .42f * k - .09f, -1.05f}, {.55f + .42f * k + .11f, -1.05f}}, .26f, false);
        area({{.80f, -.29f}, {.80f, .02f}, {.88f, .16f}, {1.02f, .23f}, {1.16f, .16f}, {1.24f, .02f}, {1.24f, -.29f}}, .16f, false);
        box(.95f, -.29f, 1.09f, -.06f, .55f);
        line({{.95f, -.29f}, {1.09f, -.06f}}, .007f, .16f); line({{1.09f, -.29f}, {.95f, -.06f}}, .007f, .16f);
        line({{.58f, -.29f}, {.64f, .30f}, {.70f, -.29f}}, .008f, .2f);
        for (int k = 0; k < 10; k++) { const float a = k * TAU / 10; line({{.64f + .03f * cosf(a), .32f + .03f * sinf(a)}, {.64f + .16f * cosf(a), .32f + .16f * sinf(a)}}, vector<float>{.004f, .014f}, [](float, float) { return .2f; }); }
        // The man who earned it wipes his brow.
        area({{-1.5f, -1.05f}, {-1.45f, -.30f}, {-1.15f, -.02f}, {-.82f, .04f}, {-.52f, -.10f}, {-.36f, -.40f}, {-.34f, -1.05f}}, [](float x, float y) { return .52f + .16f * cosf(34 * x + 6 * y) - .30f * ss(-.7f, -1.3f, x); });
        area({{-.90f, -.05f}, {-.98f, .30f}, {-.72f, .34f}, {-.58f, .02f}}, .46f);
        area({{-1.02f, .30f}, {-1.05f, .56f}, {-.92f, .76f}, {-.70f, .78f}, {-.55f, .66f}, {-.49f, .50f}, {-.41f, .41f}, {-.47f, .36f}, {-.48f, .25f}, {-.60f, .17f}, {-.78f, .18f}, {-.92f, .22f}},
             [](float x, float y) { return .80f - .45f * ss(-.62f, -.98f, x) - .1f * ss(.4f, .2f, y); });
        area({{-1.02f, .28f}, {-1.10f, .60f}, {-.95f, .84f}, {-.68f, .86f}, {-.52f, .72f}, {-.68f, .68f}, {-.82f, .56f}, {-.88f, .40f}}, .12f);
        line({{-.60f, .53f}, {-.52f, .51f}}, .012f, .12f); line({{-.55f, .46f}, {-.51f, .455f}}, .010f, .15f); line({{-.55f, .28f}, {-.50f, .28f}}, .008f, .2f);
        limb({{-.50f, -.30f}, {-.12f, -.12f}, {-.22f, .28f}, {-.33f, .50f}}, {.15f, .115f, .085f, .06f}, .74f, {.7f, .4f});
        limb({{-.34f, .50f}, {-.44f, .62f}, {-.55f, .66f}}, {.075f, .06f, .04f}, .84f, {.7f, .4f});
        for (P d : {P{.12f, -.02f}, P{.16f, -.12f}, P{.08f, .06f}}) line({P{-.42f, .30f} + d, P{-.43f, .27f} + d}, .008f, .98f);
    }
    void small(P o, float s) {       // a man throwing up his arms
        limb({o, o + P{0, .34f} * s}, {.17f * s, .20f * s}, .75f);
        limb({o + P{-.14f, .42f} * s, o + P{-.36f, .62f} * s, o + P{-.32f, .92f} * s}, {.075f * s, .06f * s, .045f * s}, .80f);
        limb({o + P{.14f, .42f} * s, o + P{.38f, .56f} * s, o + P{.44f, .86f} * s}, {.075f * s, .06f * s, .045f * s}, .80f);
        limb({o + P{.02f, .66f} * s, o + P{.03f, .74f} * s}, {.11f * s, .115f * s}, .85f);
        line({o + P{-.06f, .84f} * s, o + P{.11f, .85f} * s}, .05f * s, .08f);
    }
    void eagle() {
        ground([](float x, float y) { return .26f + .26f * expf(-3 * sq(y + .3f + .2f * x)) + .07f * cosf(16 * (y + .5f * x) + 3 * sinf(3 * x)); });
        dome(1.02f, -.72f, .40f, .55f);
        auto wing = [&](P root, float side) {
            for (int k = 8; k >= 0; k--) {
                const float a = side > 0 ? 1.18f - .11f * k : 2.20f + .105f * k, r = 1.12f - .055f * k;
                const P d{cosf(a), sinf(a)}, n{-d.y, d.x}, o = root + P{.05f * k * -side, -.045f * k};
                area({o - n * .06f, o + d * (.6f * r) - n * .085f, o + d * r, o + d * (.6f * r) + n * .085f, o + n * .06f},
                     [=](float x, float y) { return .16f + .055f * k + .16f * ss(.10f, 0.f, fabsf(dot(P{x, y} - o, n))) * ss(.2f, 1.f, dot(P{x, y} - o, d)); });
            }
        };
        wing({.18f, .06f}, 1); wing({-.22f, .10f}, -1);
        area({{-.40f, .16f}, {-.10f, .30f}, {.30f, .14f}, {.62f, -.18f}, {.86f, -.46f}, {.52f, -.42f}, {.16f, -.32f}, {-.20f, -.10f}}, [](float x, float y) { return .30f + .13f * cosf(30 * x + 24 * y); });
        // White head, hooked beak, hard eye.
        area({{-.10f, .32f}, {-.36f, .38f}, {-.58f, .28f}, {-.64f, .12f}, {-.52f, .02f}, {-.34f, .02f}, {-.18f, -.06f}, {-.02f, .10f}}, [](float x, float y) { return .93f - .13f * ss(.2f, .9f, cosf(40 * x - 30 * y)); });
        area({{-.56f, .20f}, {-.76f, .16f}, {-.86f, .00f}, {-.83f, -.12f}, {-.76f, -.02f}, {-.60f, .02f}}, .72f);
        line({{-.60f, .24f}, {-.44f, .20f}}, .014f, .08f); line({{-.50f, .165f}, {-.49f, .165f}}, .022f, .06f);
        for (P leg : {P{.10f, -.26f}, P{.40f, -.34f}}) {
            limb({leg, leg + P{-.14f, -.18f}}, {.085f, .045f}, .40f);
            for (int k = 0; k < 3; k++) line({leg + P{-.14f, -.18f}, leg + P{-.30f + .09f * k, -.24f - .03f * k}, leg + P{-.30f + .10f * k, -.38f}}, {.026f, .022f, .004f}, [](float, float) { return .82f; });
        }
        small({-.72f, -1.02f}, .62f);
    }
    void heaven() {
        ground([](float x, float y) { return .14f + .66f * expf(-.9f * hypotf(x - 1.1f, y - .9f)) * (.55f + .6f * rays(x, y, {1.5f, 1.1f}, 26)); });
        dome(1.0f, -.95f, .52f, .34f);
        line({{1.0f, -.12f}, {1.0f, .22f}}, .013f, .5f); line({{.91f, .10f}, {1.09f, .10f}}, .013f, .5f);
        // The open hand comes down out of the light and takes.
        limb({{1.5f, 1.05f}, {.80f, .62f}, {.38f, .34f}}, {.30f, .24f, .22f}, .92f);
        limb({{.44f, .36f}, {.10f, .16f}, {-.12f, .10f}}, {.22f, .25f, .19f}, .88f);
        limb({{.16f, .40f}, {-.18f, .50f}, {-.52f, .42f}, {-.72f, .47f}}, {.10f, .085f, .07f, .05f}, .95f);
        limb({{-.10f, .16f}, {-.52f, .10f}, {-.78f, .20f}}, {.095f, .072f, .05f}, .86f);
        limb({{-.12f, .06f}, {-.56f, -.06f}, {-.84f, .02f}}, {.095f, .074f, .05f}, .84f);
        limb({{-.06f, -.04f}, {-.48f, -.20f}, {-.74f, -.14f}}, {.09f, .072f, .05f}, .82f);
        limb({{.02f, -.10f}, {-.30f, -.30f}, {-.52f, -.28f}}, {.08f, .062f, .043f}, .80f);
        for (int k = 0; k < 3; k++) line({{.22f - .12f * k, .20f + .06f * k}, {.02f - .10f * k, .16f + .02f * k}, {-.08f - .02f * k, .02f + .05f * k}}, .006f, .45f);
        small({-1.05f, -1.05f}, .62f);
    }
    void hammer() {
        ground([](float x, float y) { return .15f + .42f * expf(-1.6f * hypotf(x - .75f, y + .1f)) * (.6f + .5f * rays(x, y, {.75f, -.2f}, 22)); });
        for (int k = 0; k < 5; k++) {        // onion domes behind the wall
            const float x = .52f + .19f * k, s = k == 2 ? .19f : .13f, y = k == 2 ? -.18f : -.42f - .05f * (k & 1);
            box(x - .5f * s, -1, x + .5f * s, y, .20f);
            area({{x - .5f * s, y}, {x - .8f * s, y + .5f * s}, {x - .35f * s, y + 1.2f * s}, {x, y + 2.1f * s}, {x + .35f * s, y + 1.2f * s}, {x + .8f * s, y + .5f * s}, {x + .5f * s, y}}, [=](float u, float v) { return .36f + .16f * cosf(9 * (u - x) / s + 5 * (v - y) / s); });
        }
        box(.25f, -1, X, -.70f, .14f);
        for (int k = 0; k < 10; k++) box(.28f + .12f * k, -.71f, .35f + .12f * k, -.64f, .14f);
        // The sickle, a tapering crescent, and its handle.
        paint({-.5f, -.9f}, {1.4f, 1}, [](float x, float y) { return std::max(hypotf(x - .55f, y - .32f) - .60f, .49f - hypotf(x - .47f, y - .40f)); },
              [](float x, float y) { return .55f + .42f * ss(.52f, .60f, hypotf(x - .55f, y - .32f)); });
        limb({{.02f, .60f}, {-.10f, .84f}, {-.13f, 1.0f}}, {.055f, .07f, .07f}, .42f);
        // The hammer that falls across it.
        limb({{-.72f, .40f}, {.02f, -.72f}}, {.052f, .060f}, .45f);
        area({{-1.16f, .44f}, {-.80f, .72f}, {-.52f, .30f}, {-.88f, .02f}}, [](float x, float y) { return .50f + .28f * ss(-.2f, .3f, .8f * y + .5f * x + .2f); }, false);
        area({{-1.16f, .44f}, {-1.10f, .54f}, {-.74f, .82f}, {-.80f, .72f}}, .92f, false);
        area({{-.80f, .72f}, {-.74f, .82f}, {-.46f, .40f}, {-.52f, .30f}}, .30f, false);
        small({-.86f, -1.05f}, .62f);
    }
    // Slide k from 1 to 8 as RGB. The last is the desk again.
    static vector<unsigned char> make(int k) {
        Slide s;
        switch (k) {
        case 1: s.emblem(); break;
        case 2: s.incinerate(); break;
        case 4: s.field(); break;
        case 5: s.eagle(); break;
        case 6: s.heaven(); break;
        case 7: s.hammer(); break;
        default: s.desk();
        }
        // Wear: a mottled print, long scratches and specks.
        int seed = 0;
        auto range = [&](float a, float b) { return mix(a, b, Room::hash(++seed, k * 7)); };
        for (int n = 0; n < 26; n++) {
            const P a{range(-X, X), range(-1, 1)}, d{range(-.10f, .10f), range(-.34f, .34f)};
            const float tone = k == 1 ? .55f : .92f;
            s.line({a, a + d * .5f + P{.012f, 0}, a + d}, {.0006f, .0021f, .0004f}, [tone](float, float) { return tone; });
        }
        for (int n = 0; n < 90; n++) { const P a{range(-X, X), range(-1, 1)}; const float t = n & 1 ? .12f : .95f; s.line({a, a + P{.003f, .001f}}, range(.001f, .0045f), t); }
        vector<unsigned char> rgb(W * H * 3);
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            const float x = (2.f * i - W) / H, y = 1 - 2.f * j / H, edge = std::max(fabsf(x) / X, fabsf(y));
            float v = std::clamp(s.ink[j * W + i], 0.f, 1.f);
            v = v * (.80f + .32f * Room::fbm(x * 3 + k, y * 3)) + .05f * (Room::hash(i, j) - .5f);
            // The lines of the block show in the half tones.
            v += .10f * v * (1 - v) * cosf(2.2f * (i + j + 5 * Room::fbm(x * 2, y * 2)));
            v *= 1 - .22f * ss(.8f, 1.f, edge);
            const V c = V{1.f, k == 1 ? .955f : .975f, k == 1 ? .85f : k == 4 ? .90f : .94f} * (.085f + .90f * std::clamp(v, 0.f, 1.f));
            auto p = &rgb[3 * (j * W + i)];
            p[0] = 255 * std::min(1.f, c.x); p[1] = 255 * std::min(1.f, c.y); p[2] = 255 * std::min(1.f, c.z);
        }
        return rgb;
    }
};
}
