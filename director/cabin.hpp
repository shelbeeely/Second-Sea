#pragma once
// The inside of the bathysphere and what passes its window where the film's city does not reach: the dock, the
// shaft, the lamps of the lock and the landing. Real rooms, marched by distance, in metres. The door is at z=0,
// the cabin behind it (+z) and the world in front of it (-z). The passenger is Jack, on one knee at
// the low window: his eyes are at EYE, looking out (`board` in director/act_jack.py).
namespace city {
struct Room {
    enum Mat { BRASS, GOLD, RED, CUSHION, STONE, PLANK, LAMP, GREEK, WALL, MEDAL, PALE, PIPE, PANEL, SIGN, NUMERAL,
               STATUE, ZIGZAG, TROUGH, MARBLE, FLOOR, SLIT, DARK, COLUMN, BULB, BALUSTER, JACK };        // and after that what he is made of: Jack::Rig::Part
    struct Surf { float d; int mat; };
    struct Light { V at, power; };
    static constexpr V EYE{0, 1.15f, 1.25f};
    static constexpr float LENS = .46f, BACK = 1.9f, R = 2.1f, SILL = .59f;
    // The window is this much wider to either side than the one of the game, or it cuts off the neon signs.
    static constexpr float WIDER = .30f;
    static constexpr float SHAFT = -2.6f, SPEED = 1.45f;

    static V absv(V p) { return {fabsf(p.x), fabsf(p.y), fabsf(p.z)}; }
    static float box(V p, V b, float r = 0) {
        V q = absv(p) - b + V{r, r, r};
        return length(V{std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f)}) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f) - r;
    }
    static float rod(V p, V a, V b, float r, float s) {
        V pa = p - a, ba = b - a;
        float h = std::clamp(dot(pa, ba) / dot(ba, ba), 0.f, 1.f);
        return length(pa - ba * h) - mix(r, s, h);
    }
    static float melt(float a, float b, float k) {
        float h = std::max(k - fabsf(a - b), 0.f) / k;
        return std::min(a, b) - h * h * k * .25f;
    }
    static float hash(float x, float y) { float s = sinf(x * 127.1f + y * 311.7f) * 43758.55f; return s - floorf(s); }
    static float noise(float x, float y) {
        float i = floorf(x), j = floorf(y), u = x - i, v = y - j;
        u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
        return mix(mix(hash(i, j), hash(i + 1, j), u), mix(hash(i, j + 1), hash(i + 1, j + 1), u), v);
    }
    static float fbm(float x, float y) { return .55f * noise(x, y) + .28f * noise(2.1f * x + 7, 2.1f * y) + .17f * noise(4.3f * x, 4.3f * y + 3); }
    static float worn(float x, float y) { return ss(.22f, .80f, .5f * fbm(x, y) + .3f * noise(x * 7, y * 7) + .2f * noise(x * 19, y * 23)); }
    static float polygon(float x, float y, const P *p, int n) {
        float d = 1e9f, s = 1;
        for (int i = 0, j = n - 1; i < n; j = i++) {
            float ex = p[j].x - p[i].x, ey = p[j].y - p[i].y, wx = x - p[i].x, wy = y - p[i].y;
            float h = std::clamp((wx * ex + wy * ey) / (ex * ex + ey * ey), 0.f, 1.f);
            float bx = wx - ex * h, by = wy - ey * h;
            d = std::min(d, bx * bx + by * by);
            bool a = y >= p[i].y, b = y < p[j].y, c = ex * wy > ey * wx;
            if ((a && b && c) || (!a && !b && !c)) s = -s;
        }
        return s * sqrtf(d);
    }
    // The way out: stepped shoulders, sides that lean in a little, cut corners. Positive in the metal.
    static float opening(float x, float y, float sill) {
        const P p[] = {{-2, 1.80f}, {.52f, 1.80f}, {.62f, 1.70f}, {.70f, 1.58f}, {.875f, 1.51f}, {.85f, sill + .17f},
                       {.73f, sill + .05f}, {.66f, sill}, {-2, sill}};
        return polygon(fabsf(x) - WIDER, y, p, 9);
    }

    // Jack in this room, on the bones he has everywhere, and the lens on the bone of his head.
    static constexpr V MIDDLE{0, 0, .5f};
    static ::Mesh jack(float t, Jack::View part) {
        ::Mesh m;
        Builder b(m);
        b.O = MIDDLE; b.X = {.1f, 0, 0}; b.Y = {0, .1f, 0}; b.Z = {0, 0, .1f};
        Jack::rig().draw(b, Jack::Motion::Board, t, part);
        m.build();
        return m;
    }
    static Jack::Rig::Eyes eyes(float t) {
        auto e = Jack::gaze(Jack::rig(), Jack::Motion::Board, t, {{0, 0, 1}}, 0);
        e.at = e.at * .1f + MIDDLE;
        return e;
    }

    // ---- The cabin ---------------------------------------------------------------------------------
    // He pulls the lever towards him, and it stays there.
    static float lever(float t) { return .10f + .42f * ss(3.10f, 3.52f, t); }
    static Surf cabin(V p, float sill, bool furniture, float pulled = .10f) {
        Surf s{1e9f, BRASS};
        auto add = [&](float d, int m) { if (d < s.d) s = {d, m}; };
        const float o = opening(p.x, p.y, sill);
        // Ribs run round the opening, each a step further into the room.
        float deep = .05f + .10f * ss(.05f, .09f, o) + .09f * ss(.17f, .21f, o) - .05f * ss(.26f, .28f, o) + .13f * ss(.33f, .37f, o);
        const float hull = length(V{p.x, p.y - 1.1f, p.z - BACK}) - 2.6f;
        add(std::max(hull, std::max(-o, fabsf(p.z + .05f) - .1f - deep)) * .7f, BRASS);
        // The hinge and the latch of the hatch, always in the corner of the eye.
        add(box(p - V{.93f + WIDER, 1.17f, .02f}, {.13f, .2f, .16f}, .025f), BRASS);
        add(box(p - V{.98f + WIDER, .82f, .0f}, {.08f, .13f, .12f}, .02f), BRASS);
        add(rod(p, {.80f + WIDER, 1.10f, .06f}, {.815f + WIDER, 1.26f, .10f}, .012f, .018f), BRASS);
        if (p.z < -.4f) return s;
        const float r = hypotf(p.x, p.z - BACK);
        const float a = atan2f(p.x, p.z - BACK);
        if (furniture) {
            const float way = -std::max(o - .12f, p.z - 1);      // cut through the shell of the hull, out of sight behind the metal
            add(std::max(std::max(R - r, r - R - .14f), std::max(p.y - 2, way)), RED);
            add(std::max(p.y, r - R - .1f), PLANK);
            V up = p - V{0, .75f, BACK};
            float rib = fabsf(fmodf(a + 20 * PI + PI / 14, PI / 7) - PI / 14) * r;
            const float dome = length(up);
            add(std::max(std::max(2.45f - dome - .05f * ss(.05f, .03f, rib), dome - 2.6f), std::max(1.9f - p.y, way)), BRASS);
            add(std::max(hypotf(std::max(fabsf(r - R) - .07f, 0.f), std::max(fabsf(p.y - 1.92f) - .12f, 0.f)) - .01f, way), GOLD);
            float step = PI / 24, near = fmodf(a + 20 * PI, step) - step / 2;
            add(length(V{near * r, p.y - 1.92f, r - R + .08f}) - .024f, GOLD);
            add(std::max(hypotf(r - R + .04f, p.y - 1.62f) - .02f, way), GOLD);
            add(std::max(p.y - 2.93f, std::max(2.86f - p.y, hypotf(p.x, p.z - BACK) - .36f)), LAMP);
            // Benches on both sides, with the aisle between.
            float side = std::max(std::max(.92f + .08f * sinf(p.z) - fabsf(p.x), .75f - p.z), r - R - .05f);
            add(std::max(std::max(1.2f - r, p.y - .44f), side), STONE);
            add(std::max(std::max(1.28f - r, fabsf(p.y - .47f) - .05f), side + .07f), CUSHION);
            add(std::max(std::max(1.92f - r, p.y - .85f), side), CUSHION);
            // The lever on its pedestal, before a round boss.
            V q = p - V{0, 0, 3.35f};
            add(box(q - V{0, .5f, 0}, {.10f + .06f * (1 - p.y), .5f, .13f}, .03f) * .8f, STONE);
            add(box(q - V{0, 1.12f, -.02f}, {.15f, .16f, .16f}, .05f), STONE);
            add(std::max(hypotf(q.x, p.y - 1.17f) - .34f, fabsf(p.z - 3.86f) - .06f), GOLD);
            add(hypotf(hypotf(q.x, p.y - 1.17f) - .30f, p.z - 3.78f) - .025f, GOLD);
            const V stem{0, cosf(pulled), -sinf(pulled)}, foot{.11f, 1.15f, 3.25f};
            add(rod(p, foot, foot + stem * .473f + V{.01f, 0, 0}, .014f, .012f), GOLD);
            add(length(p - foot - stem * .493f - V{.01f, 0, 0}) - .035f, PIPE);
        }
        return s;
    }

    // ---- The dock. `y` is measured from the deck, so it climbs as the craft goes down ----------------
    static Surf dock(V p) {
        p.y -= .28f;
        Surf s{1e9f, WALL};
        auto add = [&](float d, int m) { if (d < s.d) s = {d, m}; };
        if (p.y > -.5f) {
            float block = std::min(fabsf(fmodf(p.y + 20.f, .62f) - .31f), fabsf(fmodf(p.x + 40 + .5f * floorf((p.y + 20) / .62f), 1.1f) - .55f));
            add((p.z + 6.2f - .03f * ss(0, .03f, block)) * .8f, WALL);
            V m = p - V{0, 1.95f, -6.1f};
            float r = hypotf(m.x, m.y);
            add(std::max(r - .50f, fabsf(m.z) - .07f), MEDAL);
            add(hypotf(std::max(fabsf(r - .68f) - .05f, 0.f), m.z) - .06f, GOLD);
            V c{fabsf(p.x) - 2.15f, p.y, p.z + 6.1f};
            for (int k = 0; k < 3; k++) add(box(c - V{0, 1.1f, 0}, {.32f - .1f * k, 2.f + .15f * k, .08f + .07f * k}, .02f), PALE);
            add(std::max(hypotf(p.x, (p.z + 4.4f)) - 2.7f, fabsf(p.y + .1f) - .08f), PALE);
        }
        // The gangway, with its rolled ends.
        add(box(p - V{0, -.07f, -1.5f}, {.95f, .06f, .95f}, .02f), GREEK);
        for (int k = 0; k < 3; k++) add(rod(p, {-1.f, -.03f - .07f * k, -.55f}, {1.f, -.03f - .07f * k, -.55f}, .035f, .035f), GOLD);
        if (p.y < 0) {
            float x = fmodf(p.x + 9.9f, .36f) - .18f, n = floorf((p.x + 9.9f) / .36f);
            float cut = -4.4f - 1.2f * hash(n, 3);
            float pipe = hypotf(x, p.z + 1.75f - .12f * hash(n, 1)) - .06f - .07f * hash(n, 5);
            add(std::max(std::max(pipe, p.y + .2f), cut - p.y), PIPE);
            add(std::max(std::max(p.y + .3f, -4.2f - p.y), p.z + 2.05f), DARK);
        }
        return s;
    }

    // ---- The shaft: a wall in relief ----------------------------------------------------------------
    static constexpr float TEN = 13.25f, MAIDEN = 15.7f, EIGHTEEN = 21.25f, FOOT = 24.75f;
    static float ring2(float x, float y, float a, float b, float w) { return (fabsf(hypotf(x / a, y / b) - 1) * std::min(a, b)) - w; }
    static float numeral(float x, float y, bool ten) {
        float one = std::min(std::max(fabsf(x + .36f) - .085f, fabsf(y) - .40f), std::max(fabsf(x + .45f) - .08f, fabsf(y - .31f) - .05f));
        float other = ten ? ring2(x - .16f, y, .25f, .34f, .075f)
                          : std::min(ring2(x - .16f, y - .19f, .17f, .16f, .055f), ring2(x - .16f, y + .19f, .22f, .20f, .065f));
        return std::min(one, other);
    }
    static float relief(float x, float y, int &mat) {
        mat = PANEL;
        const float a = fabsf(x);
        float h = 0;
        for (float at : {TEN, EIGHTEEN}) {
            const float v = y + at;
            if (fabsf(v) > .95f) continue;
            // Courses of plain stone carry the sign.
            mat = TROUGH;
            h = .10f + .10f * ss(-.32f, -.30f, v) + .08f * ss(.28f, .30f, v) - .12f * ss(.86f, .95f, fabsf(v));
            float lean = .20f * (v + .5f);
            for (int k = 0; k < 3; k++) {
                float edge = std::max(a - .98f + .17f * k - lean, fabsf(v - .03f + .03f * k) - .40f - .09f * k);
                if (edge < 0) { h = .26f + .06f * k + .015f * ss(0, -.03f, edge); mat = SIGN; }
            }
            if (mat == SIGN && a < .62f) {
                float n = numeral(x, v + .02f, at == TEN);
                if (n < 0) mat = NUMERAL;
                h += .09f * ss(.012f, -.012f, n);
            }
            return h;
        }
        for (float at : {TEN + 1.25f, EIGHTEEN + 1.3f, FOOT - .4f}) {
            const float v = y + at;
            if (fabsf(v) > .34f) continue;
            float z = fabsf(fmodf(x + 30.f, .3f) - .15f);
            float w = fmodf(v + z * .8f + 9.f, .18f) / .18f;
            if (fabsf(v + z * .8f - .06f) < .27f) { mat = ZIGZAG; return .06f + .13f * w; }
        }
        if (y < -FOOT - .05f) {
            // The crown of the gate at the foot of the shaft.
            float r = hypotf(x, y + FOOT + 3.3f);
            mat = r < 3.1f && r > 2.72f ? ZIGZAG : TROUGH;
            if (r < 3.1f) return .25f + .16f * ss(2.95f, 2.92f, r) - .18f * ss(2.72f, 2.70f, r) + .22f * ss(2.45f, 2.42f, r);
            return .05f;
        }
        if (a < .2f) {
            mat = PIPE;
            float clamp = fabsf(fmodf(y + 60.f, 1.1f) - .55f);
            return .06f + .10f * sqrtf(std::max(0.f, 1 - sq(a / .2f))) + .03f * ss(.05f, .04f, clamp);
        }
        // Tiles in frames, a lozenge and a keyhole by turns.
        const float cell = .46f, u = (a - .24f) / cell, v = (y + 80) / cell;
        const float i = floorf(u), j = floorf(v), s = fabsf(u - i - .5f), t = v - j - .5f, b = fabsf(t);
        float edge = std::max(s, b);
        h = .05f * ss(.49f, .46f, edge) - .05f * ss(.39f, .37f, edge);
        if (int(i + j) & 1) h += .06f * ss(.29f, .24f, s + b);
        else h += .05f * ss(.27f, .25f, std::max(s * 1.5f, b)) - .06f * ss(.02f, 0, std::min(hypotf(s, t - .07f) - .07f, std::max(s - .035f, fabsf(t + .07f) - .1f)));
        return h;
    }
    static float maiden(V p) {
        const float x = fabsf(p.x);
        V q{x, p.y, p.z};
        float d = length((p - V{0, .62f, .04f}) * V{1.25f, 1, 1}) - .135f;
        d = melt(d, rod(q, {0, .30f, 0}, {0, .50f, .02f}, .07f, .06f), .05f);
        d = melt(d, rod(q, {.10f, .28f, 0}, {.03f, -.25f, 0}, .14f, .10f), .12f);
        d = melt(d, rod(q, {.08f, .20f, .09f}, {.07f, .20f, .10f}, .08f, .07f), .06f);
        d = melt(d, rod(q, {.21f, .33f, 0}, {.27f, .78f, .02f}, .065f, .05f), .06f);
        d = melt(d, rod(q, {.27f, .78f, .02f}, {.05f, 1.22f, .06f}, .05f, .03f), .03f);
        // Her gown falls into a straight fluted train.
        d = melt(d, rod(V{q.x + .012f * sinf(q.x * 90), q.y, q.z}, {0, -.25f, 0}, {0, -1.7f, 0}, .13f, .10f), .15f);
        for (int k = 0; k < 3; k++) {
            const float at = .21f + .135f * k, top = -.30f - .24f * k + .12f;
            float flare = std::max(0.f, q.y - top + .35f);
            V w{q.x - at - .75f * flare * flare - .35f * flare, q.y - (top - .9f), q.z + .02f};
            d = std::min(d, box(w, {.052f, .98f, .05f}, .01f) * .65f);
        }
        return d;
    }
    static Surf shaft(V p) {
        int mat;
        float h = relief(p.x, p.y, mat);
        Surf s{(p.z - SHAFT - h) * .55f, mat};
        if (fabsf(p.y + MAIDEN + .2f) < 2.f) {
            float d = maiden(p + V{0, MAIDEN, -(SHAFT + .32f)});
            if (d < s.d) s = {d, STATUE};
        }
        return s;
    }

    // ---- The lock above the dock poster: two columns of lamps ----------------------------------------
    static Surf lock(V p) {
        Surf s{p.z + 4.6f, DARK};
        auto add = [&](float d, int m) { if (d < s.d) s = {d, m}; };
        const float x = fabsf(p.x) - .98f;
        add(box(V{x, 0, p.z + 2.6f}, {.17f, 9, .12f}, .02f), COLUMN);
        add(box(V{fabsf(x) - .15f, 0, p.z + 2.46f}, {.02f, 9, .05f}), COLUMN);
        const float pitch = .33f, y = fmodf(p.y + 99, pitch) - pitch / 2;
        add(length(V{x, y, (p.z + 2.46f) * 1.5f}) - .085f, BULB);
        for (float at : {-1.2f, 5.f}) add(std::max(fabsf(p.y - at) - .22f, fabsf(p.z + 4.5f) - .35f), COLUMN);
        return s;
    }

    // ---- The landing of the Welcome Center. `y` from its floor ---------------------------------------
    static Surf landing(V p) {
        Surf s{1e9f, MARBLE};
        auto add = [&](float d, int m) { if (d < s.d) s = {d, m}; };
        // The face of the platform with its twin lamps, and the floor behind it.
        add(box(p - V{-.12f, -1.5f, -2.2f}, {1.42f, .85f, .75f}, .10f), MARBLE);
        add(box(p - V{1.25f, -1.3f, -2.4f}, {.5f, .75f, .75f}, .06f), MARBLE);
        add(box(p - V{0, -.42f, -3.4f}, {2.6f, .16f, 1.55f}, .02f), DARK);
        for (float x : {-.42f, .42f}) add(length(V{p.x - x, p.y + 1.02f, (p.z + 1.43f) * 1.4f}) - .21f, BULB);
        add(rod(p, {-.75f, -1.03f, -1.22f}, {.8f, -.98f, -1.22f}, .018f, .018f), DARK);
        add(std::max(fabsf(p.y + .1f) - .1f, std::max(p.z + 1.9f, -12.f - p.z)), FLOOR);
        // Bronze waves on either hand, sheaf behind sheaf.
        const float x = fabsf(p.x);
        for (int k = 0; k < 4; k++) {
            V q{x - 1.50f - .28f * k, p.y, p.z + 4.5f + .22f * k};
            float top = 1.42f - .22f * k;
            add(std::max(std::max(length(V{q.x, (q.y - top + .4f) * .8f, q.z}) - .36f, -q.y), 0.f) * .8f, BALUSTER);
            add(rod(q, {0, 0, 0}, {0, top - .4f, 0}, .34f, .34f) + .015f * cosf(26 * atan2f(q.x, q.z)), BALUSTER);
        }
        add(rod(V{x, p.y, p.z}, {.95f, 0, -8}, {.95f, .85f, -8}, .05f, .04f), BALUSTER);
        add(p.z + 11.6f, DARK);
        add(box(p - V{0, 1.9f, -11.55f}, {.42f, 1.75f, .06f}), SLIT);
        // Someone waits in the light of the door.
        add(rod(p, {.16f, .35f, -10.8f}, {.17f, 1.3f, -10.8f}, .10f, .15f), DARK);
        add(length(p - V{.17f, 1.58f, -10.8f}) - .11f, DARK);
        return s;
    }

    // ---- Light --------------------------------------------------------------------------------------
    struct Hit { bool hit = false; float t = 0; V p{}, n{}; int mat = 0; P jackUV{}; };
    template <class Map> static Hit march(const Map &map, V o, V d, float far, int steps = 110) {
        Hit h;
        for (int k = 0; k < steps && h.t < far; k++) {
            Surf s = map(o + d * h.t);
            if (s.d < .0008f + .0006f * h.t) { h.hit = true; h.mat = s.mat; break; }
            h.t += s.d;
        }
        h.p = o + d * h.t;
        if (h.hit) {
            const float e = .0012f + .0005f * h.t;
            const V k[] = {{1, -1, -1}, {-1, -1, 1}, {-1, 1, -1}, {1, 1, 1}};
            for (V v : k) h.n = h.n + v * map(h.p + v * e).d;
            h.n = norm(h.n);
        }
        return h;
    }
    template <class Map> static float hollow(const Map &map, V p, V n) {
        float o = 0, w = 1;
        for (float e : {.03f, .09f, .2f, .42f}) { o += w * std::max(0.f, e - map(p + n * e).d); w *= .55f; }
        return std::clamp(1 - 2.1f * o, 0.f, 1.f);
    }
    // Colour, and how much it shines.
    static V skin(int mat, V p, float &shine, P jackUV = {}) {
        const float grime = .55f * worn(p.x * 1.9f + p.z * 1.1f, p.y * 1.7f + p.z) + .5f * fbm(p.x * 9 + p.z * 5, p.y * 8 + p.z * 4);
        shine = .15f;
        if (mat >= JACK) { shine = mat == JACK + Jack::Rig::WOOL ? .02f : .10f; return Jack::Rig::paint(jackUV); }
        switch (mat) {
        case BRASS: shine = .55f; return V{.33f, .185f, .075f} * (.45f + .9f * grime);
        case GOLD: shine = .9f; return V{.62f, .37f, .10f} * (.6f + .7f * grime);
        case RED: {
            float a = atan2f(p.x, p.z - BACK) * 9 / PI, seam = fabsf(a - floorf(a) - .5f);
            return V{.42f, .075f, .035f} * ((.5f + .8f * grime) * (1 - .6f * ss(.485f, .497f, seam)));
        }
        case CUSHION: return V{.50f, .035f, .025f} * (.55f + .7f * grime);
        case STONE: shine = .3f; return V{.46f, .31f, .15f} * (.55f + .7f * grime) * (1 - .4f * ss(.03f, .015f, fabsf(p.y - .33f)) - .4f * ss(.03f, .015f, fabsf(p.y - .25f)));
        case PLANK: {
            float s = p.x * 9, seam = fabsf(s - floorf(s) - .5f), r = std::max(fabsf(p.x) - .45f, fabsf(p.z - 2.7f) - .75f);
            shine = .35f;
            if (fabsf(r) < .012f || fabsf(r + .1f) < .008f) return {.55f, .33f, .10f};
            return V{.38f, .065f, .028f} * ((.55f + .7f * fbm(p.x * 9, p.z * 1.3f)) * (1 - .55f * ss(.44f, .49f, seam)));
        }
        case GREEK: {
            // A key pattern of nested squares, split by a rib down the middle.
            float x = fabsf(p.x), z = p.z + 1.5f;
            shine = .5f;
            if (x < .06f || x > .87f || fabsf(z) > .8f) return {.40f, .31f, .13f};
            float a = fabsf(x - .465f), b = fabsf(z) * .52f, r = std::max(a, b) * 13;
            bool line = r - floorf(r) < .52f;
            if (fabsf(a - b) < .035f) line = !line;
            return line ? V{.40f, .36f, .15f} : V{.05f, .06f, .035f};
        }
        case WALL: {
            float ivy = ss(.50f, .66f, worn(p.x * 1.7f + 5, p.y * 1.7f) + .34f * ss(1.8f, .1f, p.y) + .26f * ss(.2f, -2.2f, p.x) - .34f);
            return mix(V{.17f, .15f, .10f} * (.5f + grime), V{.55f, .33f, .07f} * (.25f + 1.3f * noise(p.x * 24, p.y * 24)), ivy);
        }
        case MEDAL: shine = .4f; return V{.66f, .40f, .12f} * (.35f + .9f * fbm(p.x * 7 + 3, p.y * 7));
        case PALE: shine = .5f; return V{.42f, .43f, .36f} * (.55f + .6f * grime);
        case PIPE: shine = .5f; return V{.075f, .095f, .10f} * (.6f + .7f * grime);
        case PANEL: shine = .5f; return V{.13f, .15f, .065f} * (.10f + 1.1f * worn(p.x * 4, p.y * 4));
        case SIGN: shine = .5f; return V{.45f, .49f, .16f} * (.2f + 1.1f * worn(p.x * 3, p.y * 3));
        case NUMERAL: shine = .4f; return V{.22f, .15f, .085f} * (.6f + .7f * grime);
        case STATUE: shine = .9f; return V{.16f, .24f, .28f} * (.6f + .5f * grime);
        case ZIGZAG: shine = .6f; return V{.20f, .24f, .11f} * (.2f + grime);
        case TROUGH: return V{.15f, .17f, .10f} * (.3f + grime);
        case MARBLE: {
            float w = fbm(p.x * 1.7f + 11, p.y * 1.7f + p.z), vein = fabsf(fbm(p.x * 2.2f + 2.4f * w, p.y * 2.2f + 2 * w) - .5f);
            shine = .6f;
            return mix(V{.065f, .095f, .055f} * (.4f + 1.2f * fbm(p.x * 8, p.y * 8)), V{.20f, .47f, .44f}, ss(.030f, .004f, vein) * ss(.35f, .6f, w));
        }
        case FLOOR: {
            float r = hypotf(p.x, (p.z + 3.6f) * .9f);
            shine = .5f;
            if (r < .40f) return V{.10f, .085f, .07f};
            if (fabsf(r - .47f) < .025f || fabsf(r - 1.85f) < .03f) return V{.24f, .15f, .065f};
            float bare = ss(.42f, .58f, fbm(p.x * 2.2f + 3, p.z * 1.9f));
            if (r < 1.83f || fabsf(p.x) < .62f) return mix(V{.17f, .065f, .035f}, V{.23f, .14f, .08f}, bare) * (.4f + grime);
            return V{.05f, .06f, .055f};
        }
        case COLUMN: shine = .5f; return V{.20f, .36f, .13f} * (.6f + .7f * grime);
        case BALUSTER: shine = 1.4f; return V{.045f, .042f, .032f} * (.4f + grime);
        case DARK: return {.018f, .024f, .024f};
        }
        return {.05f, .05f, .05f};
    }
    // How much of a lamp of this size, or of the room around, his body leaves free.
    static float past(const ::Mesh &him, V p, V n, V l, float far, float wide) {
        uint32_t k[3];
        memcpy(k, &p, sizeof k);
        const float spin = 2 * PI * (hash32(k[0] * 73856093u ^ k[1] * 19349663u ^ k[2] * 83492791u) >> 8) / float(1 << 24);
        const V x = norm(cross(l, fabsf(l.y) < .9f ? V{0, 1, 0} : V{1, 0, 0})), y = cross(l, x);
        int open = 0;
        for (int i = 0; i < 4; i++) {
            const float a = spin + i * PI / 2, r = wide * sqrtf((i + .5f) / 4);
            const V d = norm(l + x * (r * cosf(a)) + y * (r * sinf(a)));
            ::Hit at;
            at.t = far;
            open += dot(d, n) <= 0 || !him.cast<true>(p + n * .006f, d, at);
        }
        return open * .25f;
    }
    template <class Map> static V lit(const Map &map, const Hit &h, V eye, const Light *lights, int n, V fill, const ::Mesh *him = nullptr) {
        float shine;
        V c = skin(h.mat, h.p, shine, h.jackUV), to = norm(eye - h.p), sum = fill * hollow(map, h.p, h.n), gloss{};
        if (him) sum = sum * (.25f + .75f * past(*him, h.p, h.n, h.n, .5f, 1.4f));
        for (int k = 0; k < n; k++) {
            V l = lights[k].at - h.p;
            float d = length(l);
            l = l / d;
            float f = std::max(0.f, dot(h.n, l));
            // The lamps of the dock hardly reach into the cabin, and what cannot be seen needs no shadow.
            if (f <= 0 || (lights[k].at.z < -.3f && h.p.z > .5f) || f * luma(lights[k].power) < .004f * (.25f + d * d)) continue;
            float t = .03f, open = 1;
            for (int i = 0; i < 22 && t < d - .12f; i++) {
                float s = map(h.p + h.n * .012f + l * t).d;
                open = std::min(open, 9 * s / t);
                if (open < .02f) { open = 0; break; }
                t += std::clamp(s, .025f, .5f);
            }
            if (him) open *= past(*him, h.p, h.n, l, d - .1f, .07f / d);
            const V e = lights[k].power * (open / (.25f + d * d));
            sum += e * f;
            gloss += e * (powf(std::max(0.f, dot(h.n, norm(l + to))), 28) * shine);
        }
        return c * sum + gloss * mix(V{.5f, .5f, .5f}, c, .6f);
    }
    // Print with a toe, so that the corners of the rooms sink into black.
    static unsigned char byte(float v) {
        const float g = powf(1 - expf(-1.12f * std::max(0.f, v)), 1 / 2.2f);
        return (unsigned char)std::clamp(255.f * mix(g, g * g * (3 - 2 * g), .62f) + .5f, 0.f, 255.f);
    }

    // Rising air. Domes with a bright upper lip, on sheets that slide past one another as fast as such bubbles rise in
    // the water they carry up with them. `past` is how far the window has gone down beside them, all in metres.
    static float bubbles(float x, float y, float time, float past, float width, float amount) {
        float sum = 0;
        if (amount <= 0) return 0;
        for (int k = 0; k < 4; k++) {
            const float size = .048f + .017f * k, gx = x + .012f * sinf(y * 9 + time * 5 + k), gy = y - time * (.30f + .1f * Bubble::speed(8 * size)) - past + 3 * k;
            const float i = floorf(gx / size), j = floorf(gy / size), a = hash(i + 31 * k, j), b = hash(j, i + 17 * k);
            const float cx = (i + .5f) * size;
            if (a > amount * expf(-sq(cx / width) * 1.6f)) continue;
            const float u = (gx / size - i - .5f - .3f * (b - .5f)) * 2.5f, v = (gy / size - j - .5f - .3f * (a - .5f)) * 2.9f;
            const float r = hypotf(u, v), dome = ss(1, .82f, r) * ss(-.50f, .05f, v);
            sum += dome * (.16f + .95f * ss(.50f, .95f, r) * ss(-.1f, .7f, v)) * (.4f + .7f * b);
        }
        return sum;
    }

    // ---- The way out as the passenger sees it, made once for each size -------------------------------
    struct Frame { int w = 0, h = 0; vector<float> cover; vector<V> warm, cool; };
    static const Frame &frame(int w, int h) {
        static Frame f;
        if (f.w == w && f.h == h) return f;
        f.w = w; f.h = h;
        f.cover.assign(size_t(w) * h, 0);
        f.warm.assign(size_t(w) * h, V{});
        f.cool = f.warm;
        auto map = [](V p) { return cabin(p, SILL, false); };
        const Light warm[] = {{{0, 2.6f, 1.9f}, V{2.6f, 1.5f, .6f}}}, cool[] = {{{0, 1.2f, -.9f}, V{1, 1, 1}}, {{.3f, 1.9f, .1f}, V{.10f, .10f, .10f}}};
        #pragma omp parallel for schedule(dynamic, 4)
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            size_t at = size_t(j) * w + i;
            for (int s = 0; s < 4; s++) {
                float x = (2 * (i + .25f + .5f * (s & 1)) - w) / h, y = 1 - 2 * (j + .25f + .5f * (s >> 1)) / h;
                V d = norm(V{x * LENS, y * LENS, -1});
                Hit hit = march(map, EYE, d, 6);
                if (!hit.hit || hit.p.z < -.35f) continue;
                f.cover[at] += .25f;
                f.warm[at] += lit(map, hit, EYE, warm, 1, V{.16f, .09f, .035f}) * .25f;
                f.cool[at] += lit(map, hit, EYE, cool, 2, V{.03f, .03f, .03f}) * .25f;
            }
        }
        return f;
    }
    // What need not be drawn: all that lies well behind the metal or the canvas. Blooms reach a little way past the edge.
    static vector<char> behind(int w, int h, float shutter) {
        const Frame &f = frame(w, h);
        const int m = std::max(2, w / 80);
        vector<char> hidden(size_t(w) * h);
        auto covered = [&](int i, int j) { return f.cover[size_t(std::clamp(j, 0, h - 1)) * w + std::clamp(i, 0, w - 1)] >= 1; };
        #pragma omp parallel for
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++)
            hidden[size_t(j) * w + i] = (shutter < 1 && 1 - 2 * (j + m) / float(h) > 2.1f * shutter - 1.05f) ||
                (covered(i, j) && covered(i - m, j) && covered(i + m, j) && covered(i, j - m) && covered(i, j + m) &&
                 covered(i - m, j - m) && covered(i + m, j - m) && covered(i - m, j + m) && covered(i + m, j + m));
        return hidden;
    }
    // Lay the cabin over what is seen through the window. The room is lit by the lamp and by the view itself.
    static void surround(vector<unsigned char> &rgb, int w, int h, float lamp) {
        const Frame &f = frame(w, h);
        double r = 0, g = 0, b = 0, n = 0;
        for (size_t k = 0; k < f.cover.size(); k += 7) if (f.cover[k] == 0) {
            r += sq(rgb[3 * k] / 255.); g += sq(rgb[3 * k + 1] / 255.); b += sq(rgb[3 * k + 2] / 255.); n++;
        }
        const V view = V{float(r), float(g), float(b)} * float(1.1 / std::max(1., n));
        #pragma omp parallel for
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            const size_t k = size_t(j) * w + i;
            if (!f.cover[k]) continue;
            const V c = f.warm[k] * lamp + f.cool[k] * view;
            const float over = f.cover[k];
            for (int q = 0; q < 3; q++) {
                const float now = rgb[3 * k + q], mine = byte((q == 0 ? c.x : q == 1 ? c.y : c.z) / over);
                rgb[3 * k + q] = (unsigned char)(now * (1 - over) + mine * over + .5f);
            }
        }
    }
    // The canvas that rolls down over the window: olive brown, worn, a little brighter where the lamp falls.
    static V canvas(float x, float y) {
        const float old = fbm(x * 1.6f + 4, y * 1.6f) * .7f + fbm(x * 9, y * 5) * .3f;
        const float fold = ss(.35f, .8f, fbm(x * .8f + 9, y * .5f));
        return V{.043f, .032f, .012f} * ((.35f + 1.1f * old) * (1 - .3f * fold) * (.55f + .8f * expf(-1.3f * (sq(x + .15f) + sq(y - .75f)))));
    }
    // The canvas hangs in front of everything, down to `hem`.
    static void roll(vector<unsigned char> &rgb, int w, int h, float hem) {
        #pragma omp parallel for
        for (int j = 0; j < h; j++) {
            const float y = 1 - 2 * (j + .5f) / h;
            if (y > hem) for (int i = 0; i < w; i++) {
                const V c = canvas((2 * (i + .5f) - w) / h, y) * (.6f + .4f * ss(hem, hem + .06f, y));
                auto p = &rgb[3 * (size_t(j) * w + i)];
                p[0] = byte(c.x); p[1] = byte(c.y); p[2] = byte(c.z);
            }
        }
    }
    // The ride through the window. At the end the craft climbs out of the light of the dock, between the lamps of
    // the lock, until they are lost in the dark. Then the canvas is what is still down at the start.
    static void window(vector<unsigned char> &rgb, int w, int h, float t, float shutter, float lift) {
        const Frame &f = frame(w, h);
        const float ledge = 1.15f - 1.75f * (t - lift), deep = 3.2f * std::max(0.f, t - lift) - 2.f;
        const float dim = ss(lift + 1.9f, lift + .7f, t);
        auto map = [&](V p) { p.y += deep; return lock(p); };
        const Light lights[] = {{{0, -2.4f, -1.4f}, V{2.6f, 1.7f, .5f}}, {{0, 2.9f, -1.6f}, V{.5f, 1.9f, .8f}}};
        // The far towers stand dark against the water, as they do through thick glass.
        unsigned char toe[256];
        for (int k = 0; k < 256; k++) { const float g = std::min(1.f, 1.08f * k / 255.f); toe[k] = (unsigned char)(255 * mix(g, g * g * (3 - 2 * g), .55f) + .5f); }
        #pragma omp parallel for
        for (int k = 0; k < w * h; k++) {
            // Silt takes the colour out of the blue, and leaves the lamps and the signs theirs.
            auto p = &rgb[3 * k];
            const float grey = .3f * p[0] + .6f * p[1] + .1f * p[2], dull = .30f * ss(210.f, 90.f, grey) * ss(0.f, 40.f, float(p[2]) - p[0]);
            for (int q = 0; q < 3; q++) p[q] = toe[int(mix(float(p[q]), grey * (q ? 1.06f : .80f), dull))];
        }
        if (t > lift) {
            #pragma omp parallel for schedule(dynamic, 2)
            for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
                const size_t at = size_t(j) * w + i;
                if (f.cover[at] >= 1) continue;
                const float y = 1 - 2 * (j + .5f) / h, over = ss(ledge - .01f, ledge + .01f, y);
                if (over <= 0) continue;
                V c{};
                for (int s = 0; s < 4; s++) {
                    const float u = (2 * (i + .25f + .5f * (s & 1)) - w) / h, v = 1 - 2 * (j + .25f + .5f * (s >> 1)) / h;
                    const V d = norm(V{u * LENS, v * LENS, -1});
                    const auto hit = march(map, EYE, d, 9, 90);
                    // Two dark, three lit: the lamps run past in groups.
                    if (hit.hit && hit.mat == BULB) c += int(floorf((hit.p.y + deep + 99) / .33f)) % 5 < 3 ? V{1.9f, 1.8f, 1.1f} : V{.05f, .06f, .025f};
                    else if (hit.hit) c += lit(map, hit, EYE, lights, 2, V{.02f, .05f, .03f});
                    c += V{.10f, .13f, .13f} * (bubbles(u, v, t, -.75f * (deep + 2), .5f, .10f) * dim);
                }
                c = c * (.25f * mix(.35f, 1.f, dim) * expf(-.5f * std::max(0.f, t - lift - 1.6f)) * ss(lift + 2.85f, lift + 2.f, t));
                // The sill of the dock's arch goes down past the window.
                c = c * mix(.10f, 1.f, ss(ledge + .10f, ledge + .13f, y));
                const float v[] = {c.x, c.y, c.z};
                for (int q = 0; q < 3; q++) rgb[3 * at + q] = (unsigned char)(rgb[3 * at + q] * (1 - over) + byte(v[q]) * over + .5f);
            }
        }
        surround(rgb, w, h, .007f);
        if (shutter < 1) roll(rgb, w, h, 2.1f * shutter - 1.05f);
    }
};
}
