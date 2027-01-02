#pragma once
#include "render.hpp"
#include "match.hpp"
#include "facades.hpp"
#include "entrance.hpp"
#include "district.hpp"
#include "cabin.hpp"
#include "breach.h"

namespace city {
// Compose after all authored layers have been drawn, before the optical print.
// Values are in fractions of the final image so master and proofs agree.
struct Framing {
    float zoom, x, y, exposure, roll;
    explicit Framing(const J &k)
        : zoom(k.value("zoom", 1.f)), x(k.value("panX", 0.f)), y(k.value("panY", 0.f)),
          exposure(k.value("exposure", 1.f)), roll(k.value("roll", 0.f)) {
        require(zoom >= 1 && zoom <= 16 && exposure > 0 && exposure <= 64 && abs(x) < .5f &&
                    abs(y) < .5f && abs(roll) <= 3600,
                "invalid film framing");
    }
    void apply(Plate &plate) const {
        if (zoom == 1 && !x && !y && !roll) {
            if (exposure != 1)
                for (auto &p : plate.img)
                    p *= exposure;
            return;
        }
        float a = roll * PI / 180, c = cosf(a) / zoom, s = sinf(a) / zoom;
        float w = plate.w, h = plate.h;
        require(abs(x) * 2 + abs(c) + abs(s) * h / w <= 1.00001f &&
                    abs(y) * 2 + abs(c) + abs(s) * w / h <= 1.00001f,
                "framing leaves the plate, increase zoom or reduce pan/roll");
        vector<V> result(plate.img.size());
        for (int j = 0; j < plate.h; j++)
            for (int i = 0; i < plate.w; i++) {
                float u = i + .5f - w / 2, v = j + .5f - h / 2;
                float px = (.5f + x) * w + c * u - s * v, py = (.5f + y) * h + s * u + c * v;
                result[j * plate.w + i] =
                    plate.sample(px * plate.px, py * plate.px - plate.oy) * exposure;
            }
        plate.img.swap(result);
    }
};

struct Production {
    string mode;
    int first, returnFrames, reflectionSamples;
    bool composite, importedLetters=false, hideSigns=false, geometryPreview=false;
    float facadeScale, floorHeight;
    J ride;
    DockPrint artwork;
    ::Mesh bridge, frontage, rooms[2], station, poster, mounted[4];
    vector<FacadeWall> districtWalls;
    int samples;
    Crop part;                                 // only this part of each picture, as in Canvas
    bool riding() const { return !ride.is_null(); }
    // From outside, on the craft's own route: from afar, or close behind it for the part of the ride given to that lens.
    bool chase() const { return riding() && ride.value("view", "passenger") == "follow"; }
    bool filmRide() const { return chase() || (riding() && ride.value("view", "passenger") == "film"); }
    // While the craft is under way in the city. That, and not who looks, decides about its beam and its wake.
    bool afloat(double t) const { return ride.contains("follow") && t >= ride.at("follow").at("from").get<double>() && t < ride.at("follow").at("to").get<double>(); }
    bool follows(double t) const { return chase() && afloat(t); }
    std::map<std::pair<string, std::array<float, 3>>, ::Mesh> geometry;

    explicit Production(const J &scene, const fs::path &root) {
        auto p = scene.value("production", J::object());
        mode = p.value("mode", "layout");
        hideSigns = p.value("hideSigns", false);
        geometryPreview = p.value("geometryPreview", false);
        reflectionSamples = p.value("reflectionSamples", mode == "city" || mode == "match" ? 1 : 0);
        require(reflectionSamples >= 0 && reflectionSamples <= 8, "reflectionSamples must be 0..8");
        floorHeight = p.value("floorHeightMetres", 3.2f);
        require(floorHeight >= 2.4f && floorHeight <= 5.f, "floorHeightMetres must be 2.4..5");
        facadeScale = p.value("facadeScale", 1.f);
        require(facadeScale >= 0 && facadeScale <= 2, "facadeScale must be 0..2");
        samples = p.value("citySamples", 5);
        require(samples >= 1 && samples <= 16, "citySamples must be 1..16");
        ride = p.value("ride", J(nullptr));
        first = p.value("start", 0);
        returnFrames = p.value("returnFrames", 24);
        require(returnFrames >= 0 && returnFrames <= 828, "invalid returnFrames");
        composite = p.value("composite", false);
        if (p.contains("intoCityObj")) {
            require(mode == "city" && !composite, "entrance lettering requires isolated city mode");
            auto path = root / p.at("intoCityObj").get<string>();
            if (fs::exists(path))
                buildEntrance(station, path);
            else
                require(p.value("allowProceduralEntrance", false), "missing entrance OBJ " + path.string());
        }
        importedLetters = !station.face.empty();
        if (riding()) {
            require(ride.is_object() && mode == "city" && !composite && !scene.contains("lock"),
                    "ride requires an isolated city camera");
            require(filmRide() || ride.value("view", "passenger") == "passenger", "unknown ride view");
            if (!importedLetters && ride.contains("district") && ride.at("district").value("reveal",false)) {
                // CI has no private OBJ. Keep the same lock and generate the lettering.
                Builder lock(station);
                Entrance::build(lock, true, true);
                station.build();
            }
            if (!station.face.empty()) {
                buildFrontage();
                if (ride.contains("film") && ride.contains("ascent"))
                    loadRooms(vec(scene.at("keys").back().at("position")) +
                              V{0,ride.at("ascent").at("height").get<float>(),0});
                Builder panel(poster);
                // Resolve from the repository root like build/cache, including generated shots.
                const string print=p.value("dockPoster", "");
                if(!print.empty() && fs::exists(print))artwork.load(print);
                Entrance::coffeePanel(panel,!artwork.levels.empty());
                poster.build();
            }
            if (ride.contains("walkway")) {
                auto ends = ride.at("walkway");
                V a = vec(ends.at(0)), b = vec(ends.at(1));
                require(length(a - b) > 1 && length(a - b) < 2000, "invalid walkway span");
                Builder builder(bridge);
                if (ride.contains("district")) {
                    buildArcade(builder, a, b, ride.at("district").value("reveal", false));
                    builder.walls = &districtWalls;
                    buildDistrict(builder, ride.at("district"), !hideSigns, false);
                } else {
                    ::World::transit(builder, a, b, 803);
                }
                bridge.build();
            }
            if (ride.contains("signs")) {
                require(ride.at("signs").is_array() && ride.at("signs").size() == 4,
                        "expected four signs");
                if (ride.contains("signYaw")) {
                    const auto &angles = ride.at("signYaw");
                    require(angles.is_array() && angles.size()==4, "expected four sign bearings");
                    for (auto &angle : angles)
                        require(angle.is_number() && abs(angle.get<float>())<=180, "invalid sign bearing");
                }
                for (auto &v : ride.at("signs"))
                    (void)vec(v);
                if (!hideSigns && ride.contains("signBaseY")) {
                    float bases[4];
                    for (int k=0;k<4;k++) {
                        bases[k]=ride.at("signBaseY").get<float>()-vec(ride.at("signs")[k]).y;
                        require(bases[k] < -160 && bases[k] > -2000, "invalid sign foundation depth");
                    }
                    const bool theater = ride.value("theater", false);
                    Sights::neon(mounted, bases, theater);
                    if (theater) {
                        Builder oval(mounted[1]);
                        theaterMarquee(oval, bases[1]);
                    }
                    for (auto &board : mounted) board.build();
                }
            }
        }
        require(!composite || mode == "city", "composite requires city mode");
        require(mode == "layout" || mode == "film" || mode == "city" || mode == "match",
                "unknown production mode");
        if (mode == "layout")
            return;
        require(scene.at("fps") == FPS && first >= 0 && first < FRAMES,
                "production uses 24 fps and a valid start frame");
        if (mode == "film" || mode == "match")
            require(scene.value("assets", J::array()).empty(), "use city mode for imported geometry");
        else
            for (auto &a : scene.value("assets", J::array()))
                require(!a.value("replace", false),
                        "film landmarks are baked into the city mesh, use additive assets");
    }

    // One city-space transform for the entire port. Local -X points out to sea.
    void buildFrontage() {
        struct Block { Mat mat; unsigned id; float x,y,z,w,h,d,angle; };
        static const Block blocks[] = {
#include "../build/port.inc"
        };
        const V outward=Entrance::ahead(), up=Entrance::top(), right=Entrance::side();
        Builder b(frontage);
        for (auto &p : blocks) {
            b.mat=p.mat; b.id=p.id;
            const float c=cosf(p.angle), v=sinf(p.angle);
            b.O=Dive::CITY+Entrance::RIM+(outward*(735.5f-p.x)+up*(p.y+260.7f)+right*p.z)*10.f;
            b.X=outward*(-1.f); b.Y=up*c+right*v; b.Z=right*c-up*v;
            b.box(-5*p.w,5*p.w,-5*p.h,5*p.h,-5*p.d,5*p.d,0);
        }
        frontage.build();
    }

    // Joined BSP in metres relative to the raised cabin. Keep both levels
    // in the same upright frame even though the approach ring is pitched.
    void loadRooms(V lift) {
        std::ifstream input("local-assets/rooms.bin",std::ios::binary);
        if (!input) {
            std::cerr<<"Missing room geometry. Run python3 assets/unpack.py before rendering.\n";
            return;
        }
        char magic[4];
        require(input.read(magic,4) && string(magic,4)=="SSR1","invalid room packet");
        static_assert(sizeof(V)==12);
        for (auto &mesh:rooms) {
            uint32_t count=0;
            require(input.read(reinterpret_cast<char*>(&count),4) && count && count<=1000000,"invalid room count");
            Builder b(mesh);
            b.O=lift; b.k=10; b.Z=Entrance::side(); b.X=cross(b.Y,b.Z);
            for (uint32_t j=0;j<count;j++) {
                V p[3];
                require(bool(input.read(reinterpret_cast<char*>(p),sizeof p)),"truncated room packet");
                if (length(cross(p[1]-p[0],p[2]-p[0]))>1e-7f) b.tri(p[0],p[1],p[2]);
            }
            mesh.build();
        }
        require(input.peek()==EOF,"unexpected room data");
    }

    void populate(Scene &s) const {
        for (auto &mesh:rooms) if (!mesh.face.empty()) s.all.push_back(::Instance::turned(mesh));
        if (!frontage.face.empty()) s.all.push_back(::Instance::turned(frontage));
        if (!bridge.face.empty())
            s.all.push_back(::Instance::turned(bridge));
        if (hideSigns) {
            s.all.erase(std::remove_if(s.all.begin(), s.all.end(), [](const ::Instance &i) {
                for (const auto &word : sights().word)
                    if (i.mesh == &word) return true;
                return false;
            }), s.all.end());
        } else if (ride.contains("signs"))
            for (auto &i : s.all)
                for (int k = 0; k < 4; k++)
                    if (i.mesh == &sights().word[k])
                        i = ::Instance::turned(mounted[k].face.empty() ? *i.mesh : mounted[k], vec(ride.at("signs").at(k)),
                            ride.contains("signYaw") ? ride.at("signYaw").at(k).get<float>()*PI/180 : 0.f);
    }

    // The split lens is created inside Plate::draw. Bind the same station there
    // and on the opening plate before either traces its first ray.
    void bindOpening(Plate &plate) const {
        plate.bindSplit=[this](Plate &split){ bindOpening(split); };
        plate.dressCity=[this,&plate](Scene &s){
            populate(s);
            if(plate.c.shot==4 && !station.face.empty()){
                s.all.push_back(::Instance::turned(station,Dive::CITY));
                if(!poster.face.empty())s.all.push_back(::Instance::turned(poster,Dive::CITY));
            }
        };
        if (!station.face.empty()) {
            for (auto &i:plate.set.all) if (i.mesh==&sights().mouth) i.mesh=&station;
            plate.entranceOverride=&station;
            if (!poster.face.empty()) plate.set.all.push_back(::Instance::turned(poster));
            plate.posterOverride=&poster;
            if (!artwork.levels.empty()) plate.rig.print=&artwork;
        }
    }

    J state(double time) const {
        J result={{"rim",xyz(Entrance::RIM+Dive::CITY)},{"frontage",frontage.face.size()},
                  {"welcome",rooms[0].face.size()},{"medical",rooms[1].face.size()},{"district",bridge.face.size()},{"station",station.face.size()}};
        if (ride.contains("squid")) result["squidAge"]=time-squidTime();
        return result;
    }
    double squidTime() const {
        return ride.at("squid").at("time").get<double>();
    }

    // Reuse BVHs for repeated assets in the shared city.
    Scene streets(Plate &p, const World &world, Stream &stream, float far) {
        Scene extra;
        if (!composite)
            for (auto i : p.set.all) {
                if (riding() && i.mesh == &::world().pod)
                    continue;
                if (!station.face.empty() && i.mesh == &sights().mouth)
                    i.mesh = &station;
                i.at += Dive::CITY;
                extra.all.push_back(i);
            }
        vector<string> wanted;
        for (auto &o : world.objects)
            if (!o.asset.empty() && o.bounds().distance(p.c.town.eye) <= far &&
                std::find(wanted.begin(), wanted.end(), o.asset) == wanted.end())
                wanted.push_back(o.asset);
        stream.update(wanted, true);
        for (auto it = geometry.begin(); it != geometry.end();)
            if (!stream.ready.count(it->first.first))
                it = geometry.erase(it);
            else
                ++it;
        for (auto &o : world.objects) {
            if (o.asset.empty() || !stream.ready.count(o.asset) ||
                o.bounds().distance(p.c.town.eye) > far)
                continue;
            auto [it, build] = geometry.try_emplace(
                std::make_pair(o.asset, std::array<float, 3>{o.scale.x, o.scale.y, o.scale.z}));
            if (build) {
                const auto &source = stream.ready.at(o.asset);
                for (auto f : source.faces) {
                    V a = source.points[f.a] * o.scale, b = source.points[f.b] * o.scale,
                      c = source.points[f.c] * o.scale;
                    V n = norm(cross(b - a, c - a));
                    it->second.tri(a, b, c, n, n, n, BRONZE);
                }
                it->second.build();
            }
            auto i = ::Instance::turned(it->second, o.base, o.yaw);
            extra.all.push_back(i);
        }
        return extra;
    }

    // The picture of the end that belongs to the plane at this time, if any.
    const J *flightView(double t) const { return scenes(t, filmRide()); }
    // What goes on out there then does not depend on it.
    const J *scenes(double t, bool any = true) const {
        if (!riding() || !ride.contains("flight")) return nullptr;
        // Both cameras end on these. The passenger is still on his way up when the first one starts, and joins it later.
        for (const auto &view : ride.at("flight").at("views"))
            if (t >= view.value(any ? "from" : "joins", view.at("from").get<double>()) && t < view.at("to").get<double>()) return &view;
        return nullptr;
    }
    // Where Jack has eyes of his own in it, he is there himself, and the lens that follows is behind him.
    bool withJack(const J &view) const { return (!filmRide() || chase()) && view.contains("jack"); }
    Camera jackSees(const J &view, double t, bool his = false) const {
        const double a = view.at("from"), z = view.at("to");
        const float u = float((t - a) / (z - a));
        const J &from = his || withJack(view) ? view.at("jack") : view;
        const auto along = [&](const char *k) { return xyz(mix(vec(from.at(k).at(0)), vec(from.at(k).at(1)), u)); };
        return Camera(J{{"position", along("eye")}, {"target", along("aim")}, {"fov", from.at("fov")}});
    }
    // Where he stands in it: his boots stay on one place on the floor, whatever the lens does.
    struct Stands { V at, x, y, z; float t; Jack::Look look; V out(V d) const { return x * d.x + y * d.y + z * d.z; } };
    Stands stands(const J &view, double t) const {
        const Camera his = jackSees(view, t, true), mid = jackSees(view, .5 * (view.at("from").get<double>() + view.at("to").get<double>()), true);
        const V look = his.target - his.eye, ahead = mid.target - mid.eye;
        Stands s;
        s.y = {0, 1, 0}; s.z = norm(V{ahead.x, 0, ahead.z}); s.x = cross(s.y, s.z);
        s.t = float(t - ride.at("flight").at("views").at(0).at("from").get<double>());
        s.look = {{dot(look, s.x), dot(look, s.y), dot(look, s.z)}, .85f};
        s.at = mid.eye - s.out(Jack::rig().eyes(Jack::Motion::Stand, 0, s.look).at);
        return s;
    }
    // And what he sees himself, from the bone of his head.
    Camera jackHimself(const J &view, double t) const {
        const Stands s = stands(view, t);
        const auto e = Jack::gaze(Jack::rig(), Jack::Motion::Stand, s.t, s.look, .7f);
        Camera c = jackSees(view, t, true);
        const V ahead = s.out(e.ahead), up = s.out(e.up);
        c.eye = s.at + s.out(e.at);
        c.target = c.eye + ahead * 80;
        c.roll = -atan2f(dot(up, norm(cross(ahead, V{0, 1, 0}))), up.y) * 180 / PI;
        return c;
    }
    // Both pictures come out of the dark and go back to it, but for the first, which is a plain cut.
    float flightFade(double t) const {
        const J *view = flightView(t);
        if (!view) return 1;
        const float dip = view->value("dip", 0.f), in = t - view->at("from").get<double>(), left = view->at("to").get<double>() - t;
        return view->value("passed", false) ? ss(0, dip, in) : ss(0, dip, left);
    }
    // The air that was in the tunnel goes up in a column, and silt hangs about the place where it was struck.
    void air(Plate &plate, float t) const {
        const auto &f = ride.at("flight");
        const float after = t - f.at("strikes").get<float>();
        if (after <= 0 || flightView(t)->value("passed", false)) return;
        const auto &c = plate.c.town;
        auto disc = [&](V p, float rx, float ry, V ink, float much) {
            const V d = p - c.eye;
            const float z = dot(d, c.fwd);
            if (z < 20) return;
            plate.disc(c.project(p), rx * c.F / z, ry * c.F / z, ink, much, true);
        };
        for (int i = 0; i < 1500; i++) {
            const uint32_t id = hash32(i * 17 + 4000);
            const auto &gulp = Breach::GULP[std::min(5, int(6 * sq(rnd(id + 5))))];
            const float age = after - gulp.at - .25f * rnd(id + 6), size = .10f + 1.4f * sq(sq(rnd(id + 7)));
            if (age <= 0) continue;
            const V p = ::Flight::HIT + V{(rnd(id + 8) - .5f) * 12, 6, (rnd(id + 9) - .5f) * 34} + Bubble::inside(gulp.volume, 2 * size, age, id);
            // The large ones are caps, wide and flat.
            const float flat = ss(.15f, .6f, size), much = .5f * ss(0, .1f, age) * ss(9.f, 4.f, age);
            disc(p, size * (1 + .3f * flat), size * (1 - .3f * flat), V{.05f, .16f, .15f}, much);
            disc(p + V{-.3f * size, .4f * size, 0}, size * .4f, size * (.4f - .15f * flat), V{.35f, .75f, .68f}, much);
        }
    }
    // The silt it raises where it comes down, in front of the rocks and behind whatever stands nearer.
    void silt(Plate &plate, const Scene &city, float t) const {
        const float after = t - ride.at("flight").at("lands").get<float>();
        if (after <= 0) return;
        Scene all = city;
        plate.addSkyline(all);
        const auto &lens = plate.c.town;
        struct Puff { V at; float r, much; } puff[26];
        for (int i = 0; i < 26; i++) {
            auto r = [&](int k) { return rnd(hash32(i * 19 + k + 7100)); };
            // First where the torn end digs in, then along the belly as the rest comes down.
            const float along = i < 11 ? .12f * r(0) : r(0), age = max(0.f, after - 1.0f * along), grown = 1 - expf(-1.1f * age);
            const auto lies = ::Flight::resting();
            V p = lies.at + lies.x * mix(::Flight::BREAK, 60.f, along);
            p.y = max(12.f, p.y - 16);
            puff[i] = {p + V{(r(1) - .5f) * 70, 26 * r(2), (r(3) - .4f) * 60} * grown, 7 + 20 * grown * (.6f + .6f * r(4)), .60f * ss(0, .35f, age) * (.5f + .5f * r(5))};
        }
        #pragma omp parallel for schedule(dynamic, 2)
        for (int y = 0; y < plate.h; y++) for (int x = 0; x < plate.w; x++) {
            const V d = lens.ray((x + .5f) * plate.px - plate.ox, (y + .5f) * plate.px - plate.oy);
            float thick = 0;
            Hit hit;
            float far = -1;
            for (const auto &q : puff) {
                const V o = q.at - lens.eye;
                const float b = dot(o, d), off = (dot(o, o) - b * b) / (q.r * q.r);
                if (b <= 0 || off > 6 || q.much <= 0) continue;
                if (far < 0) far = all.nearest(lens.eye, d, hit) ? hit.t : 4000;
                thick += q.much * expf(-off) * ss(-q.r, q.r, far - b);
            }
            V &out = plate.img[size_t(y) * plate.w + x];
            if (thick > 0) out = mix(out, V{.27f, .50f, .38f}, .85f * (1 - expf(-thick)));
        }
    }
    // The beam of the craft in the water, its lamps and its wake, as far as something stands in front of them.
    void lamps(Plate &plate, const Scene &city) const {
        Scene all = city;
        plate.addSkyline(all);
        const auto &lens = plate.c.town;
        #pragma omp parallel for schedule(dynamic, 2)
        for (int y = 0; y < plate.h; y++) for (int x = 0; x < plate.w; x++) {
            const V d = lens.ray((x + .5f) * plate.px - plate.ox, (y + .5f) * plate.px - plate.oy);
            Hit hit;
            const float far = all.nearest(lens.eye, d, hit) ? hit.t : 4000;
            V &out = plate.img[size_t(y) * plate.w + x];
            if (far < 4000 && all.all[hit.inst].mesh == &::world().pod) {
                // The pale water above and the glow of the town behind it model the cast hull.
                const auto &on = all.all[hit.inst];
                const auto &skin = on.mesh->skin[hit.tri];
                V n = norm(on.grown(skin.n[0] * (1 - hit.u - hit.v) + skin.n[1] * hit.u + skin.n[2] * hit.v));
                V metal = skin.mat == BRASS ? V{1.5f, 1.05f, .55f} : skin.mat == IRON ? V{.35f, .37f, .38f} : V{.80f, .72f, .52f};
                float bare = 1;
                if (skin.mat == BRONZE && skin.id == 901) {                                       // its plates
                    const V q = on.in(lens.eye + d * far);
                    const float see = far * length(lens.ray((x + 1.5f) * plate.px - plate.ox, (y + .5f) * plate.px - plate.oy) - d);
                    metal = Shell::colour(q, see, bare) * 4.2f;
                    const V plates = on.out(Shell::out(q, see));
                    if (dot(plates, d) < .15f) n = plates;
                }
                const float top = sq(clamp(.5f + .5f * n.y)), edge = sq(1 - fabsf(dot(n, d)));
                const float shine = powf(clamp(dot(norm(V{.25f, 1, .1f} - d), n)), 40);
                out += metal * (V{.10f, .20f, .19f} * top + V{.10f, .24f, .22f} * edge + V{.5f, .8f, .75f} * (.5f * shine * (.25f + .75f * bare)));
            }
            out += plate.dive.light(lens.eye - Dive::CITY, d, far, ride.at("follow").at("lamp"));
        }
    }
    J draw(Frame &frame, double index, const Framing &crop, const J &req, float exposure = 1,
           float shutter = 1, const Camera *vehicle = nullptr, bool observer = false, float out = 1) {
        require(index >= 0 && index < FRAMES, "outside the film timeline");
        require(frame.w >= 160 && frame.w <= 7680 && frame.w % 8 == 0 &&
                    frame.h == int(roundf(frame.w * float(HEIGHT) / WIDTH)),
                "production needs cinema aspect, e.g. 320x136 or 960x408");
        require(mode != "city" || (index >= 360 && (composite || index < 1188)),
                "city needs frames 360..1187 or a composite film frame");
        require(mode != "match" || index < 360, "match requires film frames 0..359");
        const string cache = "build/cache";
        require(fs::exists(cache + "/solver.id") && fs::exists(cache + "/sky.bin"),
                "run make bake first");
        cloud.load(cache);
        const bool geometryOnly = geometryPreview && !observer && mode=="city" && !composite &&
                                  req.at("op") != "pick" && req.at("op") != "raw";
        // The story dwells here and there, but the sea and the sky never do: `passed` is their time. It
        // runs straight on from the shot that the wait at the lighthouse continues.
        float passed = -1;
        if (riding() && ride.contains("boarding")) {
            const auto &b = ride.at("boarding");
            passed = onClock(b.at("wideStart")) / double(FPS) + b.at("duration").get<double>() + req.value("time", 0.);
        }
        Plate plate(sampleClock(index), frame.w, cache, part, -1, !geometryOnly, passed);
        plate.shutterScale = req.value("shutterScale", 1.f);
        plate.out = out;
        plate.rig.dockArt = !station.face.empty();
        plate.rig.reflections = reflectionSamples;
        Facades detail;
        ::Mesh debris, figure, himself;                                                // of the tunnel the tail strikes
        if (riding()) {
            // Both lenses sample the very same pose. The film set uses lighthouse coordinates.
            auto &d = plate.dive;
            const Camera &pose = vehicle ? *vehicle : frame.cam;
            const double rideTime=req.value("time",0.);
            if (rideTime<0 && ride.contains("boarding")) {
                const auto &b=ride.at("boarding");
                const float elapsed=rideTime+b.at("duration").get<double>();
                const float gate=ss(b.at("gate"),b.at("shaft"),elapsed);
                plate.rig.gate=plate.c.gate=gate;
                for(auto &i:plate.set.all) {
                    if(i.mesh==&::world().doorL)i.at.x=::World::GATE.x-31*gate;
                    if(i.mesh==&::world().doorR)i.at.x=::World::GATE.x+31*gate;
                }
                d.seconds=40.5f-.5f*(1-gate);
            }
            V old = d.at;
            d.at = pose.eye - Dive::CITY;
            d.z = norm(pose.target - pose.eye);
            V right = norm(cross(abs(d.z.y) > .99999f ? V{0,0,1} : V{0,1,0}, d.z));
            float roll = pose.roll * PI / 180;
            d.x = right * cosf(roll) - cross(d.z, right) * sinf(roll);
            d.y = cross(d.z, d.x);
            d.beam = d.z;
            auto hull = d.stand(::world().pod);
            d.head = d.at + hull.out(::World::SEEK);
            for (int i = 0; i < 2; ++i) d.lamp[i] = d.at + hull.out(::World::LAMP[i]);
            // The station lights up for the craft that comes in, not for the lens that looks.
            if (!station.face.empty()) {
                const V toPort = d.at - Entrance::RIM;
                const float reach = dot(toPort, Entrance::ahead());
                plate.rig.arrival = ss(530, 440, length(toPort)) * ss(.60f, .90f, -dot(d.z, Entrance::ahead()));
                if (plate.rig.arrival) {
                    for (int k = 0; k < 4; ++k)
                        plate.rig.arch[k] = mix(.8f, ss(205, 130, reach - (k == Entrance::ARCHES - 1 ? Entrance::EXPORT_DEPTH : Entrance::AHEAD[k])), plate.rig.arrival);
                    plate.rig.arch[4] = mix(1.f, .35f + .65f * ss(370, 290, reach), plate.rig.arrival);
                }
            }
            for (auto &bubble : d.bubble) bubble += d.at - old;
            for (auto &instance : plate.set.all) {
                if (instance.mesh == &::world().pod) instance = hull;
                if (!station.face.empty() && instance.mesh == &sights().mouth) {
                    plate.entranceOverride = &station;
                    instance.mesh = &station;
                }
            }
            // The squid of the short film waits for the craft on the old route. Here it comes up ahead of
            // the passenger, looks the craft over and is off, on the clock of the ride.
            auto &set = plate.set.all;
            set.erase(std::remove_if(set.begin(), set.end(), [&](const ::Instance &i) { return i.mesh == &plate.beast; }), set.end());
            if (ride.contains("squid")) {
                const auto &squid = ride.at("squid");
                const float q = rideTime - squidTime();
                if (::Sights::prowling(q)) {
                    const V at = vec(squid.at("at")) - Dive::CITY, off = vec(squid.value("off", squid.at("at"))) - Dive::CITY;
                    plate.beast = {};
                    ::Sights::squid(plate.beast, at, off, norm(vec(squid.at("from"))), 0, false, q);
                    set.push_back(::Instance::turned(plate.beast));
                }
            }
            if (!poster.face.empty()) {
                const J controls = ride.value("district",J::object());
                float start=controls.value("posterStart",64.6f), end=controls.value("posterEnd",67.5f);
                require(start>=0 && end>start,"invalid dock poster timing");
                float lift=15.f*ss(start,end,req.value("time",0.f));
                plate.set.all.push_back(::Instance::turned(poster,Entrance::top()*lift));
                plate.posterOverride=&poster;
                if(!artwork.levels.empty())plate.rig.print=&artwork;
                plate.rig.dockTime=req.value("time",0.f);
                plate.rig.bubblePower=controls.value("dockBubbles",0.f);
                require(plate.rig.bubblePower>=0 && plate.rig.bubblePower<=3,"invalid dockBubbles");
            }
            if (ride.contains("district")) {
                const auto &district = ride.at("district");
                const float start = district.value("stationStart", 51.f);
                const float end = district.value("stationFull", 55.f);
                const float key = district.value("statueLight", 1.f);
                require(start >= 0 && end > start && key >= 0 && key <= 8,
                        "invalid station timing or statue light");
                plate.rig.stationPower = ss(start, end, req.value("time", 0.f));
                // Crossfade only the words. Keep the steel, dock and searchlight independent.
                if (district.contains("archCues")) {
                    const auto &cues = district.at("archCues");
                    require(cues.is_array() && cues.size()==Entrance::ARCHES, "expected four arch cues");
                    const float t = req.value("time", 0.f);
                    float previous = -1.f;
                    for (int k=0; k<Entrance::ARCHES; ++k) {
                        const float cue = cues.at(k);
                        require(cue >= 0 && cue > previous+.4f, "arch cues must advance by over 0.4 s");
                        const float weight = ss(cue-.2f, cue+.2f, t);
                        if (k) plate.rig.inscription[k-1] *= 1-weight;
                        plate.rig.inscription[k] = weight * (k==0 ? 1.65f : 1.f);
                        previous = cue;
                    }
                }
                plate.rig.sculptureLight = key;
                plate.rig.dockLight = district.value("dockLight",0.f);
                require(plate.rig.dockLight>=0 && plate.rig.dockLight<=20,"invalid dock light");
                plate.rig.galleryLight = district.value("galleryLight",1.f);
                require(plate.rig.galleryLight>=0 && plate.rig.galleryLight<=8,"invalid gallery light");
                plate.rig.waterDepth = district.value("depth", 1.f);
                plate.rig.beamPower = district.value("beamPower", 1.f);
                require(plate.rig.waterDepth >= 0 && plate.rig.waterDepth <= 3 &&
                        plate.rig.beamPower >= 0 && plate.rig.beamPower <= 4, "invalid district lighting");
                // Meter the searchlight against the face as it crosses the beam.
                V face = Dive::STATUE - d.head;
                float onFace = ss(.80f, .98f, dot(face, d.beam) / max(.001f, length(face))) * ss(340, 200, length(face));
                plate.rig.beamPower *= 1 - .85f * onFace * clamp(key);
            }
            plate.citySamples = samples;
            plate.rig.floorPitch = floorHeight * 10;
            plate.c.neon = 1;
            plate.dressCity = [&](Scene &s) {
                populate(s);
                if (ride.contains("flight")) {
                    const auto &f = ride.at("flight");
                    const float t = req.value("time", 0.f), sinks = f.at("sinks"), strikes = f.at("strikes");
                    const J *view = scenes(t);
                    ::flight().put(s.all, debris, t - sinks, strikes - sinks, view && view->value("passed", false), t - f.at("lands").get<float>());
                    // There he stands and looks. With his own eyes he sees all of himself but his head, and his whole shadow.
                    if (vehicle && view) {
                        const Stands his = stands(*view, t);
                        const bool own = !filmRide() && !chase() && !req.contains("camera");
                        const auto dress = [&](::Mesh &m, Jack::View part) {
                            m = {};
                            Builder b(m);
                            b.O = his.at; b.X = his.x; b.Y = his.y; b.Z = his.z;
                            Jack::rig().draw(b, Jack::Motion::Stand, his.t, part, his.look);
                            for (auto &skin : m.skin) skin.id = Jack::Rig::WORN + unsigned(skin.uv[0].x), skin.mat = IRON;
                            m.build();
                            s.all.push_back(::Instance::turned(m));
                        };
                        dress(figure, Jack::View::Body);
                        s.all.back().shade = own;
                        if (own) dress(himself, Jack::View::Own);
                    }
                }
                if (observer) detail.build(s, plate.c.town.eye, facadeScale, plate.rig.floorPitch, districtWalls);
            };
        }
        if (observer) {
            require(req.at("op") != "pick", "pick from the passenger or an explicit city camera");
            plate.draw();
        } else if (mode == "match") {
            require(req.at("op") != "pick", "match has no city depth buffer");
            match(plate, lens(frame, plate.s / plate.look.near));
        } else if (mode == "film" ||
                   (mode == "city" && (index >= 1188 || (composite && returnFrames && index == 1187)))) {
            require(req.at("op") != "pick", "film composites have no single depth buffer");
            plate.draw();
        } else {
            // Film city coordinates. Move coast instances into the same space
            // so foreground and skyline intersect the very same camera ray.
            auto &view = plate.c.town;
            const auto authored = view;
            view = lens(frame, plate.s / plate.look.near);
            if (composite && returnFrames > 0)
                view = dock(view, authored, ss(1187 - returnFrames, 1187, index));
            if (!composite)
                plate.c.line = -100;
            auto extra = streets(plate, frame.world, frame.stream, frame.far);
            plate.citySamples = samples;
            if (riding() && vehicle) {
                auto hull = plate.dive.stand(::world().pod);
                hull.at += Dive::CITY;
                extra.all.push_back(hull);
            }
            plate.rig.floorPitch = floorHeight * 10;
            detail.build(extra, view.eye, facadeScale, plate.rig.floorPitch, districtWalls);
            Pod pod;
            pod.place(plate, extra);
            // Inspect the same BVHs as picking, without the lighting or post passes.
            if (geometryOnly) {
                plate.addSkyline(extra);
                #pragma omp parallel for schedule(dynamic, 2)
                for (int y=0; y<frame.h; ++y) for (int x=0; x<frame.w; ++x) {
                    V ray = view.ray((x+.5f)*plate.px, (y+.5f)*plate.px);
                    Hit hit;
                    V color{10,24,34};
                    if (extra.nearest(view.eye, ray, hit)) {
                        const auto &obj = extra.all[hit.inst];
                        const auto &skin = obj.mesh->skin[hit.tri];
                        V normal = obj.grown(skin.n[0]*(1-hit.u-hit.v)+skin.n[1]*hit.u+skin.n[2]*hit.v);
                        float light = .24f + .76f*abs(dot(normal,V{.36f,.80f,.48f}))/max(.0001f,length(normal));
                        V base = skin.mat==NEON || skin.mat==GLOW ? V{250,190,90} : V{170,218,230};
                        color = mix(color,base*light,500.f/(500.f+hit.t));
                    }
                    size_t i = 3*(y*frame.w+x);
                    frame.image[i]=color.x; frame.image[i+1]=color.y; frame.image[i+2]=color.z;
                }
                return {{"renderer","geometry"}, {"frame",index}};
            }
            if (req.at("op") == "pick") {
                require(!composite, "pick requires an isolated city camera");
                int x = req.at("x"), y = req.at("y");
                require(x >= 0 && x < frame.w && y >= 0 && y < frame.h, "outside image");
                plate.addSkyline(extra);
                if (req.contains("around")) {
                    // How much room there is about each of these places, looking every way from it.
                    // Three numbers for each: the way to the nearest thing.
                    // What stands there, that is. All these places are asked at one moment, and the fish are elsewhere by then: tests/shoal.cpp.
                    auto &all = extra.all;
                    all.erase(std::remove_if(all.begin(), all.end(), [&](const ::Instance &one) { return one.mesh == &plate.fry || one.mesh == &plate.gels; }), all.end());
                    J room = J::array();
                    for (const auto &place : req.at("around")) {
                        const V o = vec(place);
                        V least = V{0, 0, 1} * 1e9f;
                        #pragma omp parallel for
                        for (int k = 0; k < 600; k++) {
                            const float up = 1 - (2 * k + 1) / 600.f, r = sqrtf(1 - up * up), a = k * 2.39996f;
                            const V d{r * cosf(a), up, r * sinf(a)};
                            Hit hit;
                            if (!extra.nearest(o, d, hit)) continue;
                            #pragma omp critical
                            if (hit.t < length(least)) least = d * hit.t;
                        }
                        room.push_back(xyz(least));
                    }
                    // And how far one sees from there towards another place.
                    J sight = J::array();
                    if (req.contains("toward"))
                        for (size_t k = 0; k < req.at("around").size(); k++) {
                            const V o = vec(req.at("around")[k]);
                            Hit hit;
                            sight.push_back(extra.nearest(o, norm(vec(req.at("toward").at(k)) - o), hit) ? hit.t : 1e9f);
                        }
                    return {{"room", room}, {"sight", sight}};
                }
                V ray = view.ray((x + .5f) * plate.px, (y + .5f) * plate.px);
                Hit hit;
                if (!extra.nearest(view.eye, ray, hit))
                    return nullptr;
                const auto *mesh = extra.all[hit.inst].mesh;
                string subject = vehicle && mesh == &::world().pod ? "bathysphere" : (mesh == &station || mesh == &poster) ? "entrance" : (mesh == &detail.mesh ? "facade" : pod.name(mesh));
                return {{"point", xyz(view.eye + ray * hit.t)},
                        {"distance", hit.t},
                        {"instance", hit.inst},
                        {"triangle", hit.tri},
                        {"subject", subject}};
            }
            if (composite)
                plate.split(&extra);
            else {
                if (riding() && !vehicle && req.value("port", ride.value("port", false)))
                    plate.hidden = Room::behind(frame.w, frame.h, shutter);
                plate.skyline(&extra);
                if (riding() && vehicle && afloat(req.value("time", 0.))) lamps(plate, extra);
                plate.snow(800, .75f);
                if (vehicle && scenes(req.value("time", 0.f))) {
                    air(plate, req.value("time", 0.f));
                    silt(plate, extra, req.value("time", 0.f));
                }
            }
        }
        if (riding() && !observer) {
            V tint = ride.contains("tint") ? vec(ride.at("tint")) : V{1,1,1};
            for (int y = 0; y < plate.h; y++)
                for (int x = 0; x < plate.w; x++) {
                    const float v = 2 * (y + .5f) / plate.h - 1;
                    plate.img[y * plate.w + x] = plate.img[y * plate.w + x] * tint *
                        exposure * ss(1.05f - shutter * 2.1f - .05f, 1.05f - shutter * 2.1f + .05f, v);
                }
        }
        crop.apply(plate);
        // Not before the whole sign is out of the water and hangs still. They go with the cut into the lift.
        const bool port = riding() && !vehicle && !observer && req.value("port", ride.value("port", false));
        plate.bare = port;
        require(!port || !plate.close(), "no part of the view through the port yet");
        if (part.tape && !part.tape->made) { if (Gate::open) Gate::open->F = plate.reach(); part.tape->keep(plate); return nullptr; }
        plate.print(frame.image.data());
        if (port) {
            Room::window(frame.image, frame.w, frame.h, req.value("time", 0.f), shutter, ride.value("lock", 1e9f));
            Room::take(frame.image, frame.w, frame.h, plate.nearness(), true, shutter < 1 ? 2.1f * shutter - 1.05f : 9, req.value("time", 0.));
        }
        return {{"renderer", "production"},
                {"mode", mode},
                {"frame", index},
                {"facades", detail.stats()},
                {"dockPoster", artwork.levels.empty()?"procedural":"local"},
                {"entrance", importedLetters ? "INTO_CITY" : "procedural"},
                {"shot", plate.c.name()}};
    }
};
} // namespace city
