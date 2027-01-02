#pragma once
// The inside of the bathysphere and what passes its window where the film's city does not reach: the dock, the
// shaft, the lamps of the lock and the landing. Real rooms, marched by distance, in metres. The door is at z=0,
// the cabin behind it (+z) and the world in front of it (-z). The passenger is Jack, on one knee at
// the low window: his eyes are at EYE, looking out (`board` in director/act_jack.py).
namespace city {
struct Room {
    enum Mat { BRASS, GOLD, RED, CUSHION, STONE, PLANK, LAMP, GREEK, WALL, MEDAL, PALE, PIPE, PANEL, SIGN, NUMERAL,
               STATUE, ZIGZAG, TROUGH, MARBLE, FLOOR, SLIT, DARK, COLUMN, BULB, BALUSTER, HALL, JACK };        // and after that what he is made of: Jack::Rig::Part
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
            // Upholstered: filled, so no edge of it is sharp, and piped along the front.
            const auto pad = [](float a, float b, float c, float k) { a += k; b += k; c += k; return length(V{std::max(a, 0.f), std::max(b, 0.f), std::max(c, 0.f)}) + std::min(std::max(a, std::max(b, c)), 0.f) - k; };   // its side and its front are not at right angles, hence .7
            add(pad(1.28f - r, fabsf(p.y - .47f) - .05f, side + .07f, .042f) * .7f, CUSHION);
            add(pad(1.92f - r, p.y - .85f, side, .06f) * .7f, CUSHION);
            add(std::max(hypotf(r - 1.292f, p.y - .508f) - .009f, side + .09f), CUSHION);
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
            // The portal in which the craft hangs, in a wall of the same courses, with a bronze moulding and a pier on either side.
            const float arch = p.y > .82f ? hypotf(p.x, p.y - .82f) : fabsf(p.x);
            add(std::max(fabsf(p.z - .62f - .03f * ss(0, .03f, block)) - .20f, 2.62f - arch) * .8f, WALL);
            add(hypotf(std::max(fabsf(arch - 2.74f) - .10f, 0.f), p.z - .42f) - .05f, BRASS);
            add(hypotf(arch - 2.64f, p.z - .40f) - .045f, GOLD);
            const V e{fabsf(p.x) - 3.75f, p.y, p.z - .42f};
            for (int k = 0; k < 3; k++) add(box(e - V{0, 1.6f, 0}, {.42f - .12f * k, 2.9f + .15f * k, .10f + .07f * k}, .02f), PALE);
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
        if (p.y > .40f && p.y < .90f && x < .3f) {
            // A face as the sculptors of the time cut it: brow and nose in one line, lids, a mouth, and hair in waves.
            d = melt(d, rod(q, {0, .67f, .150f}, {0, .598f, .186f}, .012f, .017f), .022f);
            d = -melt(-d, length(q - V{.044f, .640f, .172f}) - .021f, .018f) ;
            d = std::min(d, length((q - V{.043f, .636f, .148f}) * V{.75f, 1.2f, 1}) - .019f);
            d = melt(d, length((q - V{0, .562f, .150f}) * V{.62f, 1.9f, 1}) - .022f, .008f);
            d = melt(d, length(q - V{0, .522f, .118f}) - .034f, .03f);
            const float hair = std::max(length((p - V{0, .645f, .005f}) * V{1.08f, 1, 1}) - .156f - .007f * sinf(74 * (p.y + .5f * p.z) + 5 * x), p.z - .098f + .55f * std::max(0.f, .70f - p.y) + .35f * x);
            d = std::min(d, hair);
        }
        d = melt(d, rod(q, {0, .30f, 0}, {0, .50f, .02f}, .07f, .06f), .05f);
        d = melt(d, rod(q, {.10f, .28f, 0}, {.03f, -.25f, 0}, .14f, .10f), .12f);
        d = melt(d, rod(q, {.08f, .20f, .09f}, {.07f, .20f, .10f}, .08f, .07f), .06f);
        d = melt(d, rod(q, {.21f, .33f, 0}, {.27f, .78f, .02f}, .065f, .05f), .06f);
        d = melt(d, rod(q, {.27f, .78f, .02f}, {.05f, 1.22f, .06f}, .05f, .028f), .03f);
        d = melt(d, rod(V{q.x, q.y, .06f + (q.z - .06f) * .7f}, {.040f, 1.20f, .06f}, {.012f, 1.40f, .07f}, .026f, .008f), .02f);           // her hands, laid together
        // Her gown falls into a straight fluted train.
        d = melt(d, rod(V{q.x, q.y, q.z}, {0, -.25f, 0}, {0, -1.7f, 0}, .13f, .10f) + .010f * cosf(q.x * 105) * ss(.10f, -.35f, q.y), .15f);
        for (int k = 0; k < 3; k++) {
            const float at = .21f + .135f * k, top = -.30f - .24f * k + .12f;
            float flare = std::max(0.f, q.y - top + .35f);
            V w{q.x - at - .75f * flare * flare - .35f * flare, q.y - (top - .9f), q.z + .02f};
            d = std::min(d, std::min(box(w, {.052f, .98f, .05f}, .01f), box(w - V{0, 0, .035f}, {.024f, .965f, .04f}, .012f)) * .65f);         // stepped, like all of the shaft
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
        add(box(V{x, 0, p.z + 2.6f}, {.225f, 9, .07f}, .015f), COLUMN);
        add(box(V{fabsf(x) - .15f, 0, p.z + 2.46f}, {.02f, 9, .05f}), COLUMN);
        const float pitch = .33f, y = fmodf(p.y + 99, pitch) - pitch / 2;
        // Each lamp in a socket of its own, and a rivet on either side of it.
        add(length(V{x, y, p.z + 2.425f}) - .066f, BULB);
        add(std::max(fabsf(hypotf(x, y) - .088f) - .011f, fabsf(p.z + 2.455f) - .035f), GOLD);
        add(length(V{fabsf(x) - .198f, fabsf(y) - .085f, p.z + 2.53f}) - .014f, COLUMN);
        add(box(V{x, fabsf(y) - pitch / 2, p.z + 2.6f}, {.20f, .012f, .14f}, .004f), COLUMN);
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
        // The hall round it: a flat vault on pilasters, with a lamp in every bay, and the door in a stepped portal.
        if (p.z < -.5f) {
            if (p.y > -.3f) {
                const float vault = p.y < 3.3f ? 4.4f - x : 4.4f - hypotf(x, (p.y - 3.3f) * 1.75f), bay = p.z + 2.05f - 2.4f * roundf((p.z + 2.05f) / 2.4f);
                add(vault * .57f, HALL);
                add(box(V{x - 4.36f, p.y - 1.55f, bay}, {.20f, 1.75f, .26f}, .02f), MARBLE);
                add(box(V{x - 4.36f, p.y - 1.55f, bay}, {.24f, 1.70f, .07f}, .02f), GOLD);
                add(box(V{x - 4.36f, p.y - 3.24f, 0}, {.30f, .05f, 99}, .02f), GOLD);
                add(box(V{x - 4.40f, p.y - .16f, 0}, {.10f, .16f, 99}, .02f), MARBLE);
                add(std::max(fabsf(vault) - .10f, fabsf(bay) - .16f) * .57f, HALL);
                const float lamp = p.z + 3.25f - 2.4f * roundf((p.z + 3.25f) / 2.4f);
                add(rod(V{x, p.y, lamp}, {4.14f, 2.05f, 0}, {4.14f, 2.55f, 0}, .055f, .11f), BULB);
                add(rod(V{x, p.y, lamp}, {4.22f, 1.80f, 0}, {4.14f, 2.02f, 0}, .03f, .085f), GOLD);
            } else add((p.z + 3.05f) * .9f, MARBLE);
        }
        add(p.z + 11.6f, HALL);
        for (int k = 0; k < 3; k++) add(std::max(box(p - V{0, 1.75f, -11.6f}, {.62f + .22f * k, 2.0f + .22f * k, .34f - .10f * k}, .02f), -box(p - V{0, 1.7f, -11.4f}, {.44f, 1.95f, .9f})), k == 1 ? MARBLE : GOLD);
        add(box(p - V{0, 1.9f, -11.55f}, {.42f, 1.75f, .06f}), SLIT);
        // Someone waits in the light of the door: a coat, a hat, one hand on the frame.
        const V m = p - V{.17f, 0, -10.8f};
        if (length(m - V{0, .9f, 0}) < 1.3f) {
            for (int e : {-1, 1}) add(rod(m, {.09f * e, .05f, 0}, {.07f * e, .85f, 0}, .055f, .085f), DARK);
            add(rod(V{m.x, m.y, m.z * 1.5f}, {0, .72f, 0}, {0, 1.36f, 0}, .17f, .15f) * .7f, DARK);
            add(rod(m, {-.19f, 1.38f, 0}, {-.27f, 1.10f, .03f}, .06f, .05f), DARK); add(rod(m, {-.27f, 1.10f, .03f}, {-.36f, 1.33f, .05f}, .05f, .04f), DARK);
            add(rod(m, {.19f, 1.38f, 0}, {.25f, .92f, .02f}, .06f, .045f), DARK);
            add(rod(m, {0, 1.40f, 0}, {0, 1.62f, .01f}, .055f, .095f), DARK);
            add(std::max(length(V{m.x, 0, m.z}) - .165f, fabsf(m.y - 1.685f) - .012f), DARK); add(rod(m, {0, 1.69f, 0}, {0, 1.76f, 0}, .10f, .085f), DARK);
        }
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
    // ---- What the cabin is made of ------------------------------------------------------------------
    static float soft(V p) { return std::clamp(.5f + .9f * ::fbm3(p, 3), 0.f, 1.f); }
    static float tarnish(V p) { return .62f * soft(p * 3.1f + V{7, 0, 2}) + .38f * soft(p * 17.f); }
    // How far it is to the next seam of the wall, in metres. The leather is in eighteen pieces.
    static float seam(V p) { const float a = atan2f(p.x, p.z - BACK) * 9 / PI; return (.5f - fabsf(a - floorf(a) - .5f)) * PI * R / 9; }
    // The backs of the benches are sewn in upright rolls: where across one of them this is, from -.5 to .5.
    static float flute(V p) { const float a = atan2f(p.x, p.z - BACK) * R / .14f; return a - floorf(a) - .5f; }
    // How rough, how far a metal, and whether there is varnish over it.
    struct Make { float rough = 1, metal = 0, coat = 0; };
    static Make make(int mat) {
        switch (mat) {
        case BRASS: return {.42f, 1, 0};
        case GOLD: return {.27f, 1, 0};
        case STONE: return {.50f, 1, 0};
        case RED: return {.40f, 0, .7f};
        case CUSHION: return {.36f, 0, .8f};
        case PLANK: return {.17f, 0, 1};
        case MARBLE: return {.14f, 0, 1};
        case FLOOR: return {.10f, 0, 1};
        case BALUSTER: return {.34f, 1, 0};
        case HALL: return {.55f, 0, .3f};
        }
        return {};
    }
    // How far the face stands out here, in metres: leather that is filled, drawn in at its seams and creased beside them, with
    // its grain; boards with round edges; metal that has been hammered and knocked. `see` is what one sample covers.
    static float relief(int mat, V p, float see) {
        const auto fine = [&](float size) { return ss(.9f * size, .3f * size, see); };
        switch (mat) {
        case RED: case CUSHION: {
            const float e = mat == RED ? seam(p) : .2f, by = expf(-e / .07f), g = fine(.006f);
            float o = mat == RED || p.y < .53f ? 0 : .020f * sqrtf(std::max(0.f, 1 - sq(2 * flute(p))));
            o += .0032f * ::noise3(p * 13.f) + .0016f * ::noise3(p * 34.f + V{0, 5, 0});
            if (mat == RED) o += -.013f * expf(-e / .022f) + .0040f * by * ::noise3(V{p.x * 6, p.y * 38, p.z * 6});
            if (g > 0) o += .00045f * g * (1 - 2.2f * fabsf(::noise3(p * 170.f)));
            return o;
        }
        case PLANK: { const float s = p.x * 9, off = .5f - fabsf(s - floorf(s) - .5f); return -.0022f * fine(.016f) * ss(.05f, .0f, off) + .0007f * ::noise3(V{p.x * 16, 0, p.z * 1.5f}) + .0004f * hash(floorf(s), 5) * p.x; }
        case MARBLE: case FLOOR: return .00025f * ::noise3(p * 5.f);
        case HALL: return .0012f * ::noise3(p * 9.f);
        case BRASS: case STONE: case BALUSTER: return .0010f * ::noise3(p * 7.f) + .00025f * ::noise3(p * 39.f) + .00009f * fine(.010f) * ::noise3(p * 140.f);
        case GOLD: return .0005f * ::noise3(p * 15.f) + .00006f * fine(.008f) * ::noise3(p * 160.f);
        }
        return 0;
    }
    static V raised(int mat, V p, V n, float see) {
        const float e = std::max(.0012f, .5f * see);
        const V x = norm(cross(n, fabsf(n.y) < .9f ? V{0, 1, 0} : V{1, 0, 0})), y = cross(n, x);
        const float o = relief(mat, p, see);
        return norm(n - x * ((relief(mat, p + x * e, see) - o) / e) - y * ((relief(mat, p + y * e, see) - o) / e));
    }
    // Colour, and how much it shines.
    static V skin(int mat, V p, float &shine, P jackUV = {}) {
        const float grime = .55f * worn(p.x * 1.9f + p.z * 1.1f, p.y * 1.7f + p.z) + .5f * fbm(p.x * 9 + p.z * 5, p.y * 8 + p.z * 4);
        shine = .15f;
        if (mat >= JACK) { const auto k = Jack::Rig::dress(jackUV, .008f); shine = k.shine; return k.ink; }
        switch (mat) {
        // The metals: what they throw back. They were polished once, and where nobody rubs them they have gone brown.
        case BRASS: shine = .55f; return mix(V{.21f, .115f, .055f}, V{.56f, .335f, .155f}, ss(.25f, .75f, tarnish(p)));
        case GOLD: shine = .9f; return mix(V{.40f, .235f, .10f}, V{.86f, .60f, .26f}, ss(.15f, .55f, tarnish(p)));
        case STONE: shine = .3f; return mix(V{.17f, .10f, .055f}, V{.50f, .325f, .165f}, ss(.2f, .8f, tarnish(p))) * (1 - .4f * ss(.03f, .015f, fabsf(p.y - .33f)) - .4f * ss(.03f, .015f, fabsf(p.y - .25f)));
        // Leather, dyed red: darker in the folds and at the seams, paler where backs and hands have been.
        case RED: case CUSHION: {
            const float old = soft(p * 2.3f), used = ss(.50f, .80f, soft(p * 5.1f + V{3, 1, 0}));
            const V dye = mat == RED ? V{.235f, .026f, .018f} : V{.265f, .020f, .016f};
            return mix(dye * (.55f + .8f * old), V{.33f, .085f, .050f}, .35f * used) * (mat == RED ? 1 - .75f * ss(.007f, .002f, seam(p)) : p.y < .53f ? 1.f : 1 - .7f * ss(.44f, .495f, fabsf(flute(p))));
        }
        case PLANK: {
            // Boards of mahogany under old varnish, no two of one tree, with a line of brass let in.
            const float s = p.x * 9, board = floorf(s), off = .5f - fabsf(s - board - .5f), r = std::max(fabsf(p.x) - .45f, fabsf(p.z - 2.7f) - .75f), a = hash(board, 3);
            shine = .35f;
            if (fabsf(r) < .012f || fabsf(r + .1f) < .008f) return {.62f, .42f, .17f};
            const float bend = .5f * noise(p.x * 9 + 9 * a, p.z * 1.1f + 7 * a), vein = noise((p.x + .05f * bend) * 85 + 31 * a, p.z * 1.7f), pore = noise(p.x * 310, p.z * 9 + 5 * a);
            const V wood = mix(V{.085f, .024f, .013f}, V{.30f, .100f, .046f}, std::clamp(.62f * vein + .55f * bend - .12f + .35f * (a - .5f), 0.f, 1.f));
            return wood * ((1 - .30f * ss(.72f, .95f, pore)) * (1 - .85f * ss(.030f, .010f, off)));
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
        case PANEL: shine = .5f; return V{.13f, .15f, .065f} * (.10f + 1.1f * worn(p.x * 3.3f + p.y * 2.3f, p.y * 3.3f - p.x * 2.3f));
        case SIGN: shine = .5f; return V{.45f, .49f, .16f} * (.2f + 1.1f * worn(p.x * 2.5f + p.y * 1.7f, p.y * 2.5f - p.x * 1.7f));
        case NUMERAL: shine = .4f; return V{.22f, .15f, .085f} * (.6f + .7f * grime);
        case STATUE: {                                                  // bronze that the sea has turned, in runs from the top
            const float run = fbm(p.x * 16 + 3, p.y * 1.1f), green = ss(.36f, .62f, .55f * run + .45f * fbm(p.x * 7, p.y * 6 + p.z * 5));
            shine = mix(.75f, .16f, green);
            return mix(V{.135f, .105f, .070f}, V{.150f, .285f, .260f}, green) * (.55f + .75f * grime);
        }
        case ZIGZAG: shine = .6f; return V{.20f, .24f, .11f} * (.2f + grime);
        case TROUGH: return V{.15f, .17f, .10f} * (.3f + grime);
        case MARBLE: {
            // Serpentine: dark green, clouded, with fine pale veins that cross one another.
            const V q = p * 1.35f, w{::noise3(q * 1.7f), ::noise3(q * 1.7f + V{9, 3, 1}), ::noise3(q * 1.7f + V{2, 8, 5})};
            const float thin = fabsf(::noise3(q * 1.9f + w * .9f)), fine = fabsf(::noise3(q * 5.3f + w * 1.6f + V{4, 1, 7})), cloud = soft(q * 2.6f + w);
            V c = mix(V{.018f, .036f, .026f}, V{.075f, .125f, .092f}, cloud);
            c = mix(c, V{.42f, .52f, .45f}, .75f * ss(.030f, .004f, thin) * ss(.25f, .7f, soft(q * 1.1f)));
            shine = .6f;
            return mix(c, V{.26f, .36f, .31f}, .45f * ss(.040f, .006f, fine) * cloud);
        }
        case HALL: {
            // Plaster, cream once: damp from below, and streaked where water has come through the vault.
            const float damp = soft(V{p.x * 2.2f + p.z * 2.2f, p.y * .35f, p.z}), low = ss(1.9f, .1f, p.y + 1.1f * (damp - .5f));
            const float line = std::min(fabsf(p.y - 1.02f), fabsf(p.y - 1.10f));
            return mix(V{.30f, .265f, .19f} * (.45f + .7f * soft(p * 1.7f)), V{.075f, .095f, .065f}, std::clamp(.75f * low + .55f * ss(.55f, .85f, damp), 0.f, 1.f)) * (1 - .6f * ss(.012f, .006f, line));
        }
        case FLOOR: {
            // Laid in stone and always wet: a red rosette and a red way to the door, edged with brass, in slabs of black and buff.
            const float r = hypotf(p.x, (p.z + 3.6f) * .9f), x = fabsf(p.x);
            const float cloud = soft(p * 3.1f), vein = ss(.035f, .006f, fabsf(::noise3(p * 4.3f + V{0, 2, 0})));
            shine = .5f;
            const bool way = x < .62f && r > 1.85f;
            if (fabsf(r - .47f) < .022f || fabsf(r - 1.85f) < .028f || (r > 1.85f && fabsf(x - .62f) < .02f)) return V{.50f, .33f, .14f};
            if (r < .45f) return V{.030f, .030f, .030f} + V{.10f, .10f, .09f} * vein;
            if (r < 1.83f || way) {
                const float ray = way ? fabsf(fmodf(p.z + 40, .9f) - .45f) / .45f : fabsf(fmodf(atan2f(p.x, p.z + 3.6f) + 4 * PI, PI / 10) - PI / 20) * 20 / PI;
                const bool star = !way && ray < .85f * (1.42f - r) / .95f, band = !way && fabsf(r - 1.60f) < .055f;
                return (star ? V{.040f, .036f, .032f} : band ? V{.30f, .22f, .11f} : V{.150f, .030f, .022f}) * (.55f + .8f * cloud) * (1 - .5f * vein) * (way ? 1 - .7f * ss(.03f, .01f, ray) : 1);
            }
            const float a = p.x / .62f, b = p.z / .62f, gap = std::min(.5f - fabsf(a - floorf(a) - .5f), .5f - fabsf(b - floorf(b) - .5f));
            const bool dark = (int(floorf(a)) + int(floorf(b))) & 1;
            return (dark ? V{.022f, .025f, .024f} + V{.12f, .13f, .12f} * vein : V{.120f, .104f, .078f} * (.55f + .75f * cloud)) * (1 - .7f * ss(.014f, .006f, gap));
        }
        case COLUMN: shine = .5f; return mix(V{.105f, .165f, .085f}, V{.14f, .075f, .035f}, ss(.52f, .70f, tarnish(p * .8f))) * (.55f + .8f * grime);      // green paint, and the rust under it
        case BALUSTER: shine = 1.4f; return mix(V{.12f, .075f, .040f}, V{.46f, .30f, .15f}, ss(.25f, .75f, tarnish(p)));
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
        // The cabin itself, not the dock before it: its metal shows the room, its varnish and its leather the lamp.
        const Make m = (h.p.z > -.35f && h.mat < JACK) || h.mat == MARBLE || h.mat == FLOOR || h.mat == BALUSTER || h.mat == HALL ? make(h.mat) : Make{};
        const bool good = m.rough < 1;
        const V nn = good ? raised(h.mat, h.p, h.n, length(eye - h.p) * .0016f) : h.n;
        const float view = std::max(.02f, dot(nn, to)), a2 = sq(sq(std::max(m.rough, .24f)));
        const V f0 = mix(V{.04f, .04f, .04f} * m.coat, c, m.metal), back = f0 + (V{1, 1, 1} - f0) * (powf(1 - view, 5) * sq(1 - m.rough) * std::max(m.coat, m.metal));
        for (int k = 0; k < n; k++) {
            V l = lights[k].at - h.p;
            float d = length(l);
            l = l / d;
            float f = std::max(0.f, dot(nn, l)) * ss(-.05f, .08f, dot(h.n, l));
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
            const V half = norm(l + to);
            const float nh = std::max(0.f, dot(nn, half));
            if (good) gloss += e * (f * a2 / (sq(nh * nh * (a2 - 1) + 1) * 4 * sq(std::max(.2f, dot(l, half)))));
            else gloss += e * (powf(nh, 28) * shine);
        }
        if (!good) return c * sum + gloss * mix(V{.5f, .5f, .5f}, c, .6f);
        // One look at what stands opposite, the plainer the smoother the thing is.
        V room = sum * .30f;
        const float clear = ss(.60f, .12f, m.rough);
        if (std::max(m.metal, m.coat * (m.rough < .3f)) > 0) {
            V d = nn * (2 * dot(nn, to)) - to;
            if (dot(d, h.n) < .02f) d = norm(d + h.n * (.04f - dot(d, h.n)));
            const V from = h.p + h.n * .012f;
            Hit at = march(map, from, d, 6, 48);
            ::Hit on;
            on.t = at.hit ? at.t : 6;
            V seen{.01f, .012f, .012f};
            const bool his = him && him->cast<false>(from, d, on);
            if (his) seen = Jack::Rig::dress(him->skin[on.tri], on.u, on.v, .03f).ink * sum * .5f;
            else if (at.hit && at.mat == LAMP) seen = lights[0].power * 1.7f;
            else if (at.hit && at.mat == BULB) seen = V{1.6f, 1.15f, .58f};
            else if (at.hit && at.mat == SLIT) seen = V{.12f, .38f, .34f};
            else if (at.hit) {
                float none;
                V got = fill;
                for (int k = 0; k < std::min(n, 2); k++) { V l = lights[k].at - at.p; const float q = dot(l, l); got += lights[k].power * (std::max(0.f, dot(at.n, l) / sqrtf(q)) / (.25f + q)); }
                seen = skin(at.mat, at.p, none) * got;
            }
            room = mix(room, seen, clear);
        }
        const float open = hollow(map, h.p, h.n);
        return c * sum * ((1 - m.metal) * (.55f + .45f * open)) + gloss * back * (1 - .8f * clear * (m.rough < .3f)) + room * back * (.35f + .65f * open);
    }
    // Print with a toe, so that the corners of the rooms sink into black.
    static unsigned char byte(float v) {
        const float g = powf(1 - expf(-1.12f * std::max(0.f, v)), 1 / 2.2f);
        return (unsigned char)std::clamp(255.f * mix(g, g * g * (3 - 2 * g), .62f) + .5f, 0.f, 255.f);
    }

    // What a real camera makes of a finished picture, src/camera.h, or his eyes, src/eye.h. `close` is how near each pixel is, in 1/m; what the frame of the
    // window covers is as near as that. The print is undone first, for light adds up before the film and not after it.
    static bool filmed() { return Cine::on() || Gate::open; }
    static bool taken() { return filmed() || Eye::on(); }
    static void take(vector<unsigned char> &rgb, int w, int h, vector<float> close, bool framed, float hem, double seconds, float metres = 0) {
        if (!taken()) return;
        static const vector<float> light = [] { vector<float> l(256); float v = 0; for (int k = 0; k < 256; k++) { while (v < 6 && byte(v) < k) v += .0005f; l[k] = k ? v : 0; } return l; }();
        const size_t n = size_t(w) * h;
        close.resize(n, 0);
        if (framed) { const Frame &f = frame(w, h); for (size_t k = 0; k < n; k++) if (f.cover[k] > .5f) close[k] = f.close[k]; }
        const float at = metres > 0 ? metres : subject(close, w, h);
        for (int j = 0; j < h; j++) if (1 - 2 * (j + .5f) / h > hem) for (int i = 0; i < w; i++) close[size_t(j) * w + i] = 1 / .62f;          // the canvas hangs there
        vector<V> img(n);
        for (size_t k = 0; k < n; k++) img[k] = {light[rgb[3 * k]], light[rgb[3 * k + 1]], light[rgb[3 * k + 2]]};
        if (Gate::open) { Gate::open->add(img, close, w, h, w / float(WIDTH), 0, 0, HEIGHT / (2 * LENS)); return; }
        if (Cine::on()) {
            expose(img, w, h, close, HEIGHT / (2 * LENS), at, unsigned(seconds * 120));
            ::filmed(img, w, h, w / float(WIDTH), HEIGHT / (2 * LENS), unsigned(seconds * 120));
            for (size_t k = 0; k < n; k++) { rgb[3 * k] = (unsigned char)(255 * img[k].x + .5f); rgb[3 * k + 1] = (unsigned char)(255 * img[k].y + .5f); rgb[3 * k + 2] = (unsigned char)(255 * img[k].z + .5f); }
            return;
        }
        see(img, w, h, close, HEIGHT / (2 * LENS), at);
        for (size_t k = 0; k < n; k++) { rgb[3 * k] = byte(img[k].x); rgb[3 * k + 1] = byte(img[k].y); rgb[3 * k + 2] = byte(img[k].z); }
    }
    // Rising air, on sheets that slide past one another as fast as such bubbles rise in the water they carry up with them:
    // a mist of small ones and few large, in gulps. One sees through a bubble. What shows is its rim, brighter above, and a
    // glint; the large ones are flat and wobble. `past` is how far the window has gone down beside them, all in metres.
    static float bubbles(float x, float y, float time, float past, float width, float amount) {
        float sum = 0, size = .011f;
        if (amount <= 0) return 0;
        for (int k = 0; k < 6; k++, size *= 1.62f) {
            const float gx = x + .35f * size * sinf(y * 9 + time * 5 + k), gy = y - time * (.30f + .1f * Bubble::speed(8 * size)) - past + 3 * k;
            // The cells of each sheet lie askew, each its own way, or they would show as rows.
            const float co = cosf(.5f + .9f * k), si = sinf(.5f + .9f * k), gu = gx * co + gy * si, gv = gy * co - gx * si;
            const float i = floorf(gu / size), j = floorf(gv / size), a = hash(i + 31 * k, j), b = hash(j, i + 17 * k);
            const float cx = ((i + .5f) * co - (j + .5f) * si) * size, cy = ((i + .5f) * si + (j + .5f) * co) * size, gulp = ss(.30f, .62f, fbm(cx * 3.1f + 5 * k, cy * 1.7f + 9));
            if (a > amount * (k < 2 ? .52f : .95f - .13f * k) * gulp * expf(-sq(cx / width) * (1.2f + .15f * k))) continue;
            const float r = k < 2 ? .10f + .20f * b * b : .16f + .26f * b, flat = 1 + .7f * ss(.018f, .05f, r * size), c = hash(i + 7, j + 13 * k), off = 1 - 2 * r;
            const float du = gu / size - i - .5f - off * (c - .5f), dv = gv / size - j - .5f - off * (hash(j + 5, i + 3 * k) - .5f), u = (du * co - dv * si) / (r * flat), v = (du * si + dv * co) / r;
            const float turn = atan2f(v, u), far = hypotf(u, v) * (1 + .09f * (flat - 1) * sinf(3 * turn + 11 * time + 40 * b)), in = ss(1, .86f, far);
            if (in <= 0) continue;
            const float light = .35f + .8f * hash(j + 3, i + k);
            sum += light * (k < 2 ? in * (.22f + .5f * ss(-.2f, .8f, v))
                                  : .05f * in + .75f * in * ss(.62f, .93f, far) * (.18f + .82f * ss(-.5f, .8f, v)) + 1.1f * expf(-26 * (sq(u + .30f) + sq(v - .42f))));
        }
        return sum;
    }

    // ---- The way out as the passenger sees it, made once for each size -------------------------------
    struct Frame { int w = 0, h = 0; vector<float> cover, close; vector<V> warm, cool; };     // close: how near it is, in 1/m
    static const Frame &frame(int w, int h) {
        static Frame f;
        if (f.w == w && f.h == h) return f;
        f.w = w; f.h = h;
        f.cover.assign(size_t(w) * h, 0);
        f.close = f.cover;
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
                f.cover[at] += .25f; f.close[at] = 1 / std::max(.25f, hit.t * -d.z);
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
    // The canvas that rolls down over the window: olive brown, worn, hanging in folds from its roller, with a seam across.
    static float drape(float x, float y) {
        const float a = x + .16f * (fbm(x * .7f + 3, y * .45f) - .5f);
        return .030f * sinf(a * 4.6f + 3.f * fbm(x * .5f + 8, y * .3f)) + .010f * sinf(a * 12.5f + 5.f * fbm(x * .9f, y * .6f + 5)) + .020f * fbm(x * 3.1f + 1.7f * y, y * 1.5f - .8f * x);
    }
    struct Cloth { V n; float thread, stain; };
    static Cloth cloth(float x, float y, float see) {
        constexpr float E = .008f;
        const float o = drape(x, y);
        Cloth c;
        c.n = norm(V{(o - drape(x + E, y)) / E, (o - drape(x, y + E)) / E, 1});
        // Warp over weft, a thread a few tenths of a millimetre too thick, left out where the picture cannot show it.
        constexpr float FINE = .0105f;
        const float u = x / FINE, v = y / FINE, over = (int(floorf(u)) + int(floorf(v))) & 1 ? cosf(PI * (u - floorf(u) - .5f)) : cosf(PI * (v - floorf(v) - .5f));
        c.thread = mix(1.f, .72f + .42f * over, ss(FINE * .7f, FINE * .22f, see)) * (.90f + .20f * fbm(x * 95, y * 9)) * (.92f + .16f * fbm(x * 8, y * 90));
        const float seam = fabsf(y + .80f + .004f * sinf(x * 7)), stitch = x / .026f - floorf(x / .026f);
        c.thread *= 1 - .45f * ss(.006f + see, .001f, seam);
        if (fabsf(seam - .013f) < .003f + .3f * see && stitch < .6f) c.thread *= 1.30f;
        c.stain = .74f + .40f * fbm(x * 1.6f + 4, y * 1.6f) + .16f * fbm(x * 9, y * 5) - .30f * ss(.60f, .85f, fbm(x * .8f + 9, y * .5f));
        return c;
    }
    static V canvas(float x, float y, float see = .003f) {
        const Cloth c = cloth(x, y, see);
        const V to = norm(V{-.15f - x, 1.05f - y, .62f});              // the lamp in the roof
        return V{.036f, .0275f, .0118f} * (c.thread * c.stain * (.16f + 1.25f * std::max(0.f, dot(c.n, to)) * (.35f + .9f * expf(-1.1f * (sq(x + .15f) + sq(y - .75f))))));
    }
    // The canvas hangs in front of everything, down to `hem`.
    static void roll(vector<unsigned char> &rgb, int w, int h, float hem) {
        #pragma omp parallel for
        for (int j = 0; j < h; j++) {
            const float y = 1 - 2 * (j + .5f) / h;
            if (y > hem) for (int i = 0; i < w; i++) {
                const V c = canvas((2 * (i + .5f) - w) / h, y, 2.f / h) * (.6f + .4f * ss(hem, hem + .06f, y));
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
                    const auto burns = [](float n) { return int(n) % 5 < 3; };
                    if (hit.hit && hit.mat == BULB) {
                        const float face = std::max(0.f, -dot(hit.n, d)), edge = powf(1 - face, 4);
                        if (burns(floorf((hit.p.y + deep + 99) / .33f))) c += V{1.9f, 1.75f, 1.05f} * (.22f + 1.5f * powf(face, 2.4f));
                        else c += V{.022f, .026f, .018f} + V{.16f, .26f, .15f} * edge + V{1.2f, 1.3f, .8f} * powf(std::max(0.f, dot(hit.n, norm(V{.3f, .75f, .8f}))), 60);        // out: dark glass, and the others in it
                    } else if (hit.hit) c += lit(map, hit, EYE, lights, 2, V{.02f, .05f, .03f});
                    // What the lamps near by give the metal, and the water before it.
                    for (float side : {-.98f, .98f}) {
                        const V a = d * ((-2.36f - EYE.z) / d.z) + EYE;
                        const float n = floorf((a.y + deep + 99) / .33f);
                        for (int k = -2; k <= 2; k++) if (burns(n + k)) {
                            const V on{side, (n + k + .5f) * .33f - 99 - deep, -2.36f};
                            const float r = hypotf(a.x - on.x, a.y - on.y);
                            c += V{.55f, .60f, .30f} * (.10f * expf(-r / .055f) + .030f * expf(-r / .20f));
                            if (hit.hit && hit.mat != BULB) {
                                float shine;
                                const V l = on - hit.p, own = skin(hit.mat, V{hit.p.x, hit.p.y + deep, hit.p.z}, shine);
                                const float q = dot(l, l);
                                c += own * V{1.5f, 1.45f, .85f} * (.085f * (.25f + .75f * std::max(0.f, dot(hit.n, l) / sqrtf(q))) / (q + .012f));
                            }
                        }
                    }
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
