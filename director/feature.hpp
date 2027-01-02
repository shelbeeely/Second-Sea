#pragma once
#include "cabin.hpp"
// The film that Andrew Ryan shows in the bathysphere. It is a piece of 16 mm film like any other: eight pictures, each of them printed a hundred times
// and more, five empty ones of clear film before every one, and his voice beside them. The projector in the cabin throws it on the canvas, picture by
// picture, 24 a second, and `director FILE reel` hands over the film itself. Timed after the owner's capture 37368.
namespace city {
struct Feature {
    static constexpr int EMPTY = 5, WIDE = 816, HIGH = 560;
    static constexpr float REACH = .986f, RISE = .681f;                     // how far from its middle a picture reaches on the canvas
    vector<vector<unsigned char>> pictures;                                 // the owner's, from director/import_projector.py
    vector<int> from;                                                       // on which picture of the film each begins, its empty ones first
    void thread(const J &slides, double end) {
        if (!from.empty()) return;
        const double first = slides.at(0);
        for (auto &cue : slides) from.push_back(int(std::lround((cue.get<double>() - first) * FPS)));
        from.push_back(int(std::lround((end - first) * FPS)));
        for (int k = 1; k < int(from.size()); k++) {
            std::ifstream file("local-assets/projector/" + std::to_string(k) + ".slide", std::ios::binary);
            if (!file) { pictures.clear(); break; }
            vector<unsigned char> p(size_t(WIDE) * HIGH * 3);
            file.read(reinterpret_cast<char *>(p.data()), p.size());
            require(file && file.peek() == EOF, "invalid 816x560 projector picture");
            pictures.push_back(std::move(p));
        }
    }
    int length() const { return from.back(); }
    int which(int n) const { int k = -1; while (k + 2 < int(from.size()) && from[k + 1] <= n) k++; return k; }
    bool empty(int n) const { const int k = which(n); return k < 0 || n < from[k] + EMPTY; }
    // Light through the picture at `at`, from -1 to 1 both ways.
    V light(int k, P at) const {
        const auto &p = pictures[k];
        const float x = (at.x + 1) * .5f * WIDE - .5f, y = (at.y + 1) * .5f * HIGH - .5f;
        const int i = int(floorf(x)), j = int(floorf(y));
        const auto bell = [](float t) { t = fabsf(t); return t < 1 ? 1.5f * t * t * t - 2.5f * t * t + 1 : t < 2 ? -.5f * t * t * t + 2.5f * t * t - 4 * t + 2 : 0; };
        V sum;
        for (int b = -1; b < 3; b++) for (int a = -1; a < 3; a++) {
            const auto *c = &p[3 * (size_t(std::clamp(j + b, 0, HIGH - 1)) * WIDE + std::clamp(i + a, 0, WIDE - 1))];
            sum += V{float(c[0]), float(c[1]), float(c[2])} * (bell(x - i - a) * bell(y - j - b) / 255);
        }
        return {powf(clamp(sum.x), 2.2f), powf(clamp(sum.y), 2.2f), powf(clamp(sum.z), 2.2f)};
    }
    // What lies on one picture of the film when it goes through: a speck or two, now and then a fibre, and a scratch that stays for a while. 1 is clean.
    static float dirt(int n, P at) {
        float on = 1;
        for (int q = 0; q < 3; q++) {
            const uint32_t s = hash32(uint32_t(n) * 2654435761u + q * 374761393u);
            if (rnd(s) > (q < 2 ? .42f : .05f)) continue;
            const P mid{2 * rnd(s + 1) - 1, 2 * rnd(s + 2) - 1}, d = at - mid;
            if (q < 2) { const float r = .004f + .009f * sq(rnd(s + 3)), a = atan2f(d.y, d.x); on *= 1 - .75f * ss(r * 1.3f, r * .7f, len(d) * (1 + .22f * sinf(2 * a + 9 * rnd(s + 4)) + .12f * sinf(5 * a + 7 * rnd(s + 5)))); }
            else { const float a = TAU * rnd(s + 3), x = d.x * cosf(a) + d.y * sinf(a), y = d.y * cosf(a) - d.x * sinf(a); on *= 1 - .7f * ss(.0035f, .0015f, fabsf(y - .03f * sinf(14 * x + 6 * rnd(s + 4)))) * ss(.13f, .10f, fabsf(x)); }
        }
        const int roll = n / 61; const uint32_t s = hash32(uint32_t(roll) * 747796405u);
        if (rnd(s) < .4f) on *= 1 - .22f * ss(.0022f, .0006f, fabsf(at.x - (1.8f * rnd(s + 1) - .9f) - .006f * sinf(n * .31f) - .003f * sinf(7 * at.y + n)));
        return on;
    }
    // How the claw of the projector leaves it, in the same measure: an old one of its kind stands to a few thousandths.
    static P weave(int n) { const uint32_t s = hash32(uint32_t(n) * 1597334677u); return {.0022f * (rnd(s) - .5f) + .0012f * sinf(n * .21f), .0045f * (rnd(s + 1) - .5f) + .0015f * sinf(n * .13f)}; }
    // One picture's length of the film, `shown` as in Strip. Before the first picture is black film, and after the last.
    // `sound`: how many pictures into the sound that is at hand the film begins.
    void piece(int n, int shown, int sound, unsigned char *out) const {
        const int W = Strip::wide(shown), H = Strip::high(shown); const float mm = Strip::SHOWN / shown;
        vector<V> film(size_t(W) * H);
        // The laboratory prints it so that the film shows what was before its camera: how much light makes how much is asked once.
        static const vector<float> ask = [] {
            vector<float> e(400); const auto &lab = film::Kodachrome::get();
            for (int k = 0; k < 400; k++) { const float l = -4 + k * .0125f; V d{film::Kodachrome::density(0, l + film::Kodachrome::CARD), film::Kodachrome::density(1, l + film::Kodachrome::CARD), film::Kodachrome::density(2, l + film::Kodachrome::CARD)}; e[k] = luma(film::Process::look(lab.screen, d * (1 / film::Kodachrome::MOST))); }
            return e; }();
        const auto print = [&](float v) { int k = 0; while (k < 399 && ask[k] < v) k++; return .16f * powf(10, -4 + k * .0125f); };
        static const vector<float> table = [&] { vector<float> t(1025); for (int k = 0; k <= 1024; k++) t[k] = print(.0035f + .80f * sq(k / 1024.f)); return t; }();
        const auto expose = [&](float v) { const float x = 1023.9f * sqrtf(clamp((v - .045f) / .955f)); const int k = int(x); return mix(table[k], table[k + 1], x - k); };
        const int k = which(n); const bool on = n >= 0 && n < length(), clear = on && empty(n);
        constexpr float HALF = .5f * Strip::GATE.x, TALL = HALF * RISE / REACH;
        if (on) {
            #pragma omp parallel for
            for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
                const P at{.5f * Strip::WIDTH_ + (i + .5f - .5f * W) * mm - Strip::PICTURE.x, (j + .5f - .5f * H) * mm};
                const float in = ss(.014f, -.014f, Strip::box(at, {HALF, TALL}, .2f));
                if (in <= 0) continue;
                const V p = clear ? V{1, 1, 1} : light(k, {at.x / HALF, at.y / TALL});
                film[size_t(j) * W + i] = V{expose(p.x), expose(p.y), expose(p.z)} * in;
            }
        }
        Strip::print(film, W, H, mm, n + sound, double(n) * Strip::PITCH, "SAFETY FILM");
        film::reverse(film, W, H, W * mm, uint32_t(n) * 4u + 3);
        #pragma omp parallel for
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            V &p = film[size_t(j) * W + i]; const P at{.5f * Strip::WIDTH_ + (i + .5f - .5f * W) * mm, .5f * Strip::PITCH + (j + .5f - .5f * H) * mm};
            if (on) { const P q{(at.x - Strip::PICTURE.x) / HALF, (at.y - .5f * Strip::PITCH) / TALL}; if (fabsf(q.x) < 1 && fabsf(q.y) < 1) p *= dirt(n, q); }
            const float d = Strip::hole(at); if (d <= .05f) p = mix(p * (1 - .5f * expf(-sq(d / .018f))), V{1, 1, 1}, ss(.003f, -.003f, d));
            unsigned char *o = out + 3 * (size_t(j) * W + i); o[0] = Gate::byte(p.x); o[1] = Gate::byte(p.y); o[2] = Gate::byte(p.z);
        }
    }
};
}
