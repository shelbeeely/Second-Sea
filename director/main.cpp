#include "production.hpp"
#include "boarding.hpp"
#include "ascent.hpp"
#include "acoustics.hpp"
namespace city {
struct Shot {
    J scene;
    World world;
    Stream stream;
    Production production;
    Boarding cabin;
    Ascent ascent;
    int lead = 0;
    // The whole film opens on the wreck, the city and the storm, and the storm sea runs on into the ride
    // without a cut. This many frames of it come before the wait at the lighthouse.
    int opening() const { return lead ? cabin.cues.at("wideStart").get<int>() : 0; }
    static J settings(const fs::path &file, bool preview) {
        J config = read(file);
        if (!preview || !config.contains("production")) return config;
        auto &prod = config["production"];
        if (prod.value("mode", "") != "city") return config;
        if (const char *quality = std::getenv("SECOND_SEA_PREVIEW")) {
            string preset(quality);
            require(preset == "draft" || preset == "geometry", "expected draft or geometry");
            prod["citySamples"] = 1;
            prod["reflectionSamples"] = 0;
            prod["facadeScale"] = 0;
            prod["geometryPreview"] = preset == "geometry";
            int width = preset == "geometry" ? 160 : 320;
            config["render"]["width"] = width;
            config["render"]["height"] = width * 408 / 960;
        }
        if (const char *hide = std::getenv("SECOND_SEA_HIDE_SIGNS"))
            prod["hideSigns"] = string(hide) == "1";
        return config;
    }
    explicit Shot(fs::path file, bool preview)
        : scene(settings(file, preview)), world(scene, file.parent_path()), production(scene, file.parent_path()) {
        if (production.mode != "layout") {
            auto &r = scene.at("render");
            // Production uses the original light rig and geometry, not layout shading.
            scene["lighting"] = {{"water", {0, 0, 0}}, {"density", 0}, {"exposure", 1}};
            r["distance"] = r.value("distance", 4000.f);
            r["lod"] = 1;
            r["rooms"] = false;
        }
        if (production.riding() && production.ride.contains("boarding")) {
            cabin.cues = production.ride.at("boarding");
            if (production.ride.contains("follow")) cabin.cues["leaves"] = cabin.cues.at("duration").get<double>() + production.ride.at("follow").at("from").get<double>();
            const auto &b = cabin.cues;
            require(b.at("duration").is_number_integer() && b.at("duration")<=600 &&
                    b.at("gate")>0 && b.at("gate")<b.at("shaft") && b.at("shaft")<b.at("screen") &&
                    b.at("screen")<b.at("duration") && b.at("wideStart")>=360 &&
                    b.at("wideStart")<production.first,"invalid boarding timeline");
            lead = b.at("duration");
            if (production.ride.contains("ascent"))
                ascent.configure(production.ride.at("ascent"),scene.at("keys").back().at("time"));
        }
        auto &keys = scene.at("keys");
        require(keys.is_array() && !keys.empty(), "empty keys");
        double last = -1, prevFrame = -1;
        for (auto &k : keys) {
            if (production.mode == "film") {
                Framing crop(k);
            } else {
                Camera camera(k);
            }
            string mode = k.value("ease", "smooth");
            require(mode == "linear" || mode == "smooth" || mode == "hold", "unknown easing");
            double t = k.at("time");
            require(t >= 0 && t > last && t < 86400, "key times must increase");
            if (production.riding()) {
                double f = k.at("sourceFrame");
                require(f >= 360 && f <= 1187 && f >= prevFrame,
                        "ride sourceFrame must advance in 360..1187");
                prevFrame = f;
                float shutter = k.value("shutter", 1.f), exposure = k.value("exposure", 1.f);
                require(shutter >= 0 && shutter <= 1 && exposure >= 0 && exposure <= 10,
                        "invalid ride optics");
            }
            last = t;
        }
        if (production.riding() && production.ride.contains("exteriors")) {
            const auto &cuts = production.ride.at("exteriors");
            require(cuts.is_array(), "expected exterior cuts");
            double previous = 0;
            for (const auto &cut : cuts) {
                double start = cut.at("start"), end = cut.at("end");
                require(start >= previous && start < end && end <= last, "invalid exterior interval");
                previous = end;
                V aim = vec(cut.at("aim"));
                V a = vec(cut.at("from")), delta = vec(cut.at("to")) - a;
                float u = clamp(-dot(a, delta) / max(.00001f, dot(delta, delta)));
                require(length(a + delta * u) > 35 && length(aim) < 35, "unsafe exterior offset");
                float f = cut.at("fov");
                require(f > 1 && f < 175, "invalid exterior lens");
            }
        }
        require(keys.front().at("time") == 0, "start at zero");
        require(scene.at("fps").is_number_integer() && scene.at("fps") > 0 && scene.at("fps") <= 240,
                "bad fps");
    }
    Framing framing(double time) {
        const auto &keys = scene.at("keys");
        for (size_t i = 1; i < keys.size(); i++) {
            const auto &a = keys[i - 1];
            const auto &b = keys[i];
            double t0 = a.at("time"), t1 = b.at("time");
            if (time > t1)
                continue;
            float t = clamp((time - t0) / (t1 - t0));
            string ease = a.value("ease", "smooth");
            if (ease == "smooth")
                t = smooth(t);
            if (ease == "hold" && t < 1)
                t = 0;
            Framing x(a), y(b);
            for (auto f : {&Framing::zoom, &Framing::x, &Framing::y, &Framing::roll, &Framing::exposure})
                x.*f = mix(x.*f, y.*f, t);
            return x;
        }
        return Framing(keys.back());
    }
    // Monotone cubic Hermite segments preserve speed through ordinary
    // keys and stop at reversals without overshooting the source clock.
    double curve(double time, const char *field, double fallback, int axis = -1) const {
        if (time < 0 && lead) {
            require(time>=-lead,"before boarding");
            if (string(field)=="sourceFrame") {
                // The lens comes in at the pace of the shot before, brakes within a few seconds and
                // then sinks all but unnoticed. It has come to rest when the ride takes over.
                constexpr double BRAKE=1.25*FPS;
                const double start=cabin.cues.at("wideStart"), passed=time+lead, u=passed/lead;
                const double coast=BRAKE*(1-exp(-passed*FPS/BRAKE)), rest=production.first-start-BRAKE*(1-exp(-lead*FPS/BRAKE));
                return start+coast+rest*u*u*(3-2*u);
            }
            return curve(0,field,fallback,axis);
        }
        const auto &keys = scene.at("keys");
        auto t = [&](int i) { return keys[i].at("time").get<double>(); };
        auto v = [&](int i) {
            return axis < 0 ? keys[i].value(field, fallback) : keys[i].at(field).at(axis).get<double>();
        };
        int last = int(keys.size()) - 1;
        if (ascent.duration && time>t(last) && time<=ascent.start+ascent.duration)
            time=t(last);
        require(time >= 0 && time <= t(last), "outside ride duration");
        int i = 0;
        while (i < last && time > t(i + 1))
            i++;
        if (i == last)
            return v(i);
        auto rate = [&](int j) { return (v(j + 1) - v(j)) / (t(j + 1) - t(j)); };
        auto slope = [&](int j) {
            if (j == 0 || j == last)
                return 0.;
            double a = rate(j - 1), b = rate(j);
            return a * b <= 0 ? 0. : 2 * a * b / (a + b);
        };
        double h = t(i + 1) - t(i), u = (time - t(i)) / h;
        return v(i) + (v(i + 1) - v(i)) * u * u * (3 - 2 * u) +
               h * u * (1 - u) * ((1 - u) * slope(i) - u * slope(i + 1));
    }
    Camera sample(double time) {
        if (production.riding()) {
            if (time<0 && lead) {
                const auto &b=cabin.cues;
                const float t=time+lead;
                require(t>=0,"before boarding");
                Camera city=sample(0);
                // Follow the launch cradle until clear of the lock.
                float travel=ss(b.at("shaft"),b.at("screen"),t);
                auto launch=track().stand(mix(Track::LOCK,180.f,travel));
                float u=ss(b.at("screen").get<float>()-3,lead,t);
                V point=mix(launch.at+Dive::CITY,city.eye,u);
                point.z+=4*u*(1-u)*b.at("arc").get<float>();
                V ahead=norm(mix(launch.z,norm(city.target-city.eye),u));
                city.target=point+ahead*length(city.target-city.eye);
                city.eye=point;
                return city;
            }
            if (ascent.active(time)) {
                require(time<=ascent.start+ascent.duration,"after ascent");
                Camera pose=sample(scene.at("keys").back().at("time"));
                float u=ascent.progress(time);
                pose.eye.y+=ascent.height*u;
                pose.target.y+=ascent.height*u+13.f*u;
                return pose;
            }
            auto vectorAt = [&](const char *name) {
                return J::array(
                    {curve(time, name, 0, 0), curve(time, name, 0, 1), curve(time, name, 0, 2)});
            };
            return Camera(J{{"position", vectorAt("position")},
                            {"target", vectorAt("target")},
                            {"fov", curve(time, "fov", 60)},
                            {"roll", curve(time, "roll", 0)}});
        }
        if (production.mode == "film")
            return Camera(J{{"position", {0, 0, 0}}, {"target", {0, 0, -1}}, {"fov", 45}});

        auto &keys = scene.at("keys");
        size_t i = 1;
        while (i < keys.size() && keys[i].at("time").get<double>() < time)
            i++;
        if (i == keys.size())
            return Camera(keys.back());
        auto &a = keys[i - 1];
        auto &b = keys[i];
        double start = a.at("time"), end = b.at("time");
        float t = clamp((time - start) / (end - start));
        string ease = a.value("ease", "smooth");
        require(ease == "linear" || ease == "smooth" || ease == "hold", "unknown easing");
        if (ease == "smooth")
            t = smooth(t);
        if (ease == "hold" && t < 1)
            t = 0;
        Camera p(a), q(b);
        return Camera(J{{"position", xyz(mix(p.eye, q.eye, t))},
                        {"target", xyz(mix(p.target, q.target, t))},
                        {"fov", mix(p.fov, q.fov, t)},
                        {"roll", mix(p.roll, q.roll, t)}});
    }
    J inspect(int i) {
        auto &o = world.objects.at(i);
        auto b = o.bounds();
        return {{"id", o.id},
                {"position", xyz(o.base)},
                {"center", xyz(b.center())},
                {"bounds", {xyz(b.lo), xyz(b.hi)}},
                {"asset", o.asset},
                {"medium", o.medium},
                {"low", o.low},
                {"yaw", o.yaw * 180 / PI},
                {"prototype", o.style}};
    }
    Camera mount(Camera cam, const J &lock, double time) const {
        require(production.mode == "city" && !production.composite, "locks require isolated city mode");
        require(time >= 0 && time < FRAMES / double(FPS), "invalid lock time");
        int frame = production.first + int(std::round(time * FPS));
        require(frame >= 360 && frame < 1188, "lock outside city interval");
        auto id = lock.at("subject").get<string>();
        auto mode = lock.value("mode", "track");
        require(mode == "track" || mode == "follow" || mode == "pov", "unknown lock mode");
        V at, up{0, 1, 0}, ahead{0, 0, -1};
        float clearance = 0;
        if (id == "bathysphere") {
            Dive d(onClock(frame) / float(FPS));
            at = d.at + Dive::CITY;
            ahead = d.z;
            up = d.y;
            clearance = ::World::HULL + 7;
        } else if (id == "mother" || id == "calf") {
            Cut c(onClock(frame));
            size_t i = id == "calf";
            require(i < c.whales.size() && c.whales[i].gone < 1, "whale unavailable at this time");
            auto &a = c.whales[i];
            at = Swimmer::anchor(a);
            ahead = Swimmer::flip(Rorqual::orient(a, {-1, 0, 0}));
            up = Swimmer::flip(Rorqual::orient(a, {0, -1, 0}));
            clearance = 6;
        } else {
            require(world.places.count(id), "unknown lock subject");
            at = world.places.at(id);
        }
        V right = norm(cross(ahead, up));
        auto local = [&](V v) { return right * v.x + up * v.y + ahead * v.z; };
        if (mode != "track")
            cam.eye = at + local(vec(lock.value("offset", mode == "pov" ? J::array({0, 0, clearance})
                                                                        : J::array({0, 35, -140}))));
        cam.target = (mode == "pov" ? cam.eye + ahead * 100 : at) +
                     local(vec(lock.value("aim", J::array({0, 0, 0}))));
        if (mode == "pov" && lock.value("bank", true)) {
            V f = norm(cam.target - cam.eye);
            V side = norm(cross(f, abs(f.y) > .99999f ? V{0, 0, 1} : V{0, 1, 0}));
            cam.roll += atan2f(-dot(side, up), dot(cross(side, f), up)) * 180 / PI;
        }
        return Camera(cam.json());
    }
    // The bathysphere, the same for every camera. The keys once were the passenger's view, which stops to look at
    // things and backs away from them. No craft goes like that. So between the lock and the station it has this
    // route, looks where it is going, and he looks out over its bow.
    static constexpr int STEPS=2*FPS;                      // so many poses a second
    vector<V> way, bow;                                     // where it is, and where it is headed
    vector<V> tail;                                         // where the lens that follows it is
    void chart() {
        const J &film=production.ride.at("film");
        const double end=scene.at("keys").back().at("time"), leaves=film.at("leaves"), arrives=film.at("arrives");
        const int n=int(ceil((end+lead)*STEPS))+1, off=int((leaves+lead)*STEPS), on=int((arrives+lead)*STEPS);
        require(0<off && off<on && on<n,"invalid film route");
        way.resize(n);
        bow.resize(n);
        for (int i=0;i<n;i++) {
            const Camera c=sample(std::min(double(i)/STEPS-lead,end));
            way[i]=c.eye;
            bow[i]=norm(c.target-c.eye);
        }
        // Through the points of the route, and on both sides of it along the way it has anyway.
        vector<V> mark{way[off-STEPS],way[off]};
        for (auto &p : film.at("route")) mark.push_back(vec(p));
        mark.insert(mark.end(),{way[on],way[on+STEPS]});
        vector<V> line;
        vector<double> run;
        for (size_t k=1;k+2<mark.size();k++)
            for (int j=0;j<32;j++) {
                const V &a=mark[k-1], &b=mark[k], &c=mark[k+1], &d=mark[k+2];
                const float u=j/32.f;
                line.push_back((b*2+(c-a)*u+(a*2-b*5+c*4-d)*(u*u)+(b*3-a-c*3+d)*(u*u*u))*.5f);
                run.push_back(run.empty() ? 0 : run.back()+length(line.back()-line[line.size()-2]));
            }
        // It starts and ends at the speed it has there, and takes the same pace all the way between.
        const double first=length(way[off]-way[off-1]), last=length(way[on+1]-way[on]);
        const int m=on-off, ease=3*STEPS;
        vector<double> gone(m+1), share(m+1);
        double fixed=0, open=0;
        for (int i=1;i<=m;i++) {
            const double a=1-ss(0,ease,i), b=1-ss(0,ease,m-i);
            gone[i]=first*a+last*b;
            // Over the open water it makes haste. It slows as it turns in, when the hatch opens on the city, and takes its time from there.
            const double t=double(off+i)/STEPS-lead;
            share[i]=(1-a-b)*mix(1.f,film.at("slows").at(2).get<float>(),ss(film.at("slows").at(0),film.at("slows").at(1),t));
            fixed+=gone[i];
            open+=share[i];
        }
        const double pace=(run.back()-fixed)/open;
        double s=0;
        for (int i=1,k=1;i<m;i++) {
            s+=gone[i]+pace*share[i];
            while (k+1<int(run.size()) && run[k]<s) k++;
            way[off+i]=mix(line[k-1],line[k],float(std::clamp((s-run[k-1])/std::max(1e-9,run[k]-run[k-1]),0.,1.)));
        }
        // It looks along its way, a little ahead, and its nose dips and lifts by half as much as the way does.
        const auto told=bow;
        for (int i=0;i<n;i++) {
            const V d=way[std::min(i+STEPS,n-1)]-way[std::max(i-STEPS/2,0)];
            const float sure=ss(3,14,length(d))*ss(off-22*STEPS,off-16*STEPS,i)*ss(on+6*STEPS,on,i);
            if (sure>0) bow[i]=norm(mix(told[i],norm(V{d.x,d.y*.5f,d.z}),sure));
        }
    }
    // The lens that follows comes along the very way the craft has gone, so it goes round every tower with it.
    void trail() {
        const J &follow=production.ride.at("follow");
        const float back=follow.at("back"), above=follow.at("above");
        const int n=way.size();
        vector<V> raw(n);
        for (int i=0;i<n;i++) {
            int k=i;
            while (k>0 && length(way[k]-way[i])<back) k--;
            const float have=length(way[k]-way[i]);
            raw[i]=way[k]-bow[k]*max(0.f,back-have)+V{0,above,0};
        }
        // As a swimmer would, not as if it hung on a rod.
        tail.resize(n);
        for (int i=0;i<n;i++) {
            V sum{};
            float all=0;
            for (int k=-3*STEPS/2;k<=3*STEPS/2;k+=2) {
                const float w=sq(cosf(PI*k/(3*STEPS+4)));
                sum+=raw[std::clamp(i+k,0,n-1)]*w;
                all+=w;
            }
            tail[i]=sum/all;
        }
    }
    Camera behind(double time) {
        if (tail.empty()) { if (way.empty()) chart(); trail(); }
        // Before the ring of the port it slows down and lets the craft go in alone.
        const double rests=production.ride.at("follow").at("rests"), seen=time<rests ? time : rests+1.5*(1-exp((rests-time)/1.5));
        const double x=(seen+lead)*STEPS;
        const int i=std::clamp(int(x),0,int(tail.size())-2);
        const float u=x-i, ahead=production.ride.at("follow").at("ahead");
        Camera c=craft(time);
        c.target=mix(way[i],way[i+1],u)+norm(mix(bow[i],bow[i+1],u))*ahead;
        // It swings from one quarter to the other, for a ball looks the same from dead astern all the way.
        const V flat=norm(cross(V{0,1,0},mix(bow[i],bow[i+1],u)));
        c.eye=mix(tail[i],tail[i+1],u)+flat*(production.ride.at("follow").at("aside").get<float>()*sinf(TAU*(time+lead)/38));
        // Where the way turns back on itself the lens would run up to the craft. It keeps off.
        const V hull=mix(way[i],way[i+1],u), off=c.eye-hull;
        const float back=production.ride.at("follow").at("back"), far=length(off), least=.85f*back;
        if (far<least+20) c.eye=hull+off/max(1.f,far)*(least+20*sq(ss(least-60,least+20,far)));
        // It looks ahead of the craft, but never so far that the craft leaves the middle of the picture.
        const V to=norm(hull-c.eye), look=norm(c.target-c.eye);
        const float turned=acosf(clamp(dot(to,look))), most=.34f;
        if (turned>1e-3f) c.target=c.eye+norm(mix(to,look,most*tanhf(turned/most)/turned))*length(c.target-c.eye);
        c.fov=production.ride.at("follow").at("fov");
        c.roll=0;
        return c;
    }
    Camera craft(double time) {
        if (way.empty()) chart();
        const double end=scene.at("keys").back().at("time"), x=(time+lead)*STEPS;
        Camera c=sample(time);
        if (time>=end) return c;
        const int i=std::clamp(int(x),0,int(way.size())-2);
        const float u=x-i;
        c.eye=mix(way[i],way[i+1],u);
        c.target=c.eye+norm(mix(bow[i],bow[i+1],u))*100;
        c.roll=0;
        return c;
    }
    bool exterior(Camera &cam, double time) const {
        if (!production.riding() || !production.ride.contains("exteriors")) return false;
        for (const auto &cut : production.ride.at("exteriors")) {
            double start = cut.at("start"), end = cut.at("end");
            if (time < start || time >= end) continue;
            float u = ss(start, end, time);
            cam.target = cam.eye + vec(cut.at("aim"));
            cam.eye += mix(vec(cut.at("from")), vec(cut.at("to")), u);
            cam.fov = cut.at("fov");
            cam.roll = 0;
            return true;
        }
        return false;
    }
    // Before the bathysphere the lens is that of the opening. By the wreck all three float with Jack.
    J opening(const J &req) {
        const double t=req.value("time",0.);
        const int first=cabin.cues.at("wideStart"), frame=first+int(std::round((t+lead)*FPS));
        require(frame>=0,"before the film");
        Plate p(onClock(std::max(frame,EDIT[0].count+EDIT[1].count)),160,"build/cache");
        p.pov=production.chase() ? Plate::FOLLOW : production.filmRide() && frame>=EDIT[0].count+EDIT[1].count ? Plate::WIDE : Plate::JACK;
        const float s=p.c.t-Swim::FROM;
        auto lens=p.cam;
        if(p.pov!=Plate::WIDE){const auto e=Swim::eyes(p,s);lens.eye=e.eye-e.fwd*(p.pov==Plate::FOLLOW ? 60.f : 0.f);lens.fwd=e.fwd;}      // some six metres behind him
        Camera cam=craft(-lead);
        J info={{"position",xyz(lens.eye+Dive::CITY)},{"target",xyz(lens.eye+Dive::CITY+lens.fwd*100)},{"roll",0},{"view","opening"},
                {"exterior",true},{"vehicle",cam.json()}};
        if(req.contains("sound")) info["sound"]=acoustics(production,req,info,t);
        return info;
    }
    // ---- whose eyes ------------------------------------------------------
    // The director looks from wherever they like, at any moment: `wide`, `jack` and `follow` are the three films, and each of
    // the ten passengers has a lens of their own ("the director should be able to change the POV at any point and all its
    // doing is changing the POV", the owner, 2026-12-31). It changes nothing else: check_pov.py.
    struct Pov { string view; int who=-1; };
    static Pov whose(const string &name) {
        if (name=="wide" || name=="extended" || name=="film") return {"film"};
        if (name=="jack" || name=="passenger") return {"passenger"};
        if (name=="follow") return {"follow"};
        return {"film",Crash::passengers().named(name)};
    }
    string chosen;                                         // for the rest of a session
    // Which one the shot itself asks for then: `povs` in its ride, a list of times and names.
    string cue(double time) const {
        string name;
        if (production.riding() && production.ride.contains("povs"))
            for (const auto &c : production.ride.at("povs"))
                if (name.empty() || c.at("time").get<double>()<=time+1e-6) name=c.at("pov").get<string>();
        return name;
    }
    // For as long as this lasts the lens is theirs.
    struct Borrowed {
        Production &p; J view; int who;
        Borrowed(Production &p, const Pov &pov) : p(p), view(p.ride.at("view")), who(p.who) { p.ride["view"]=pov.view; p.who=pov.who; }
        ~Borrowed() { p.ride["view"]=view; p.who=who; }
        Borrowed(const Borrowed &)=delete;
    };
    double film(double time) const { return time+lead+opening()/double(FPS); }     // the seconds since its first frame
    void ready() {
        if (cloud.data.empty()) cloud.data=readData<V>("build/cache/sky.bin", Cloud::W*Cloud::H);
    }
    Camera sees(int who, double time) {
        ready();
        const auto &them=Crash::passengers();
        const auto l=Crash::Passengers::sight(them.called(who),float(film(time)));
        const V eye=Crash::placed(l.eye)+Dive::CITY, ahead=Crash::wayOut(l.ahead), up=Crash::wayOut(l.up);
        Camera c(J{{"position",xyz(eye)},{"target",xyz(eye+ahead*100)},{"fov",360*atan(.5*HEIGHT/Crash::LENS)/PI}});
        const V side=norm(cross(ahead,abs(ahead.y)>.99999f ? V{0,0,1} : V{0,1,0}));
        c.roll=atan2f(-dot(side,up),dot(cross(side,ahead),up))*180/PI;
        return c;
    }
    // What is drawn by the film's own plate: the story before the wait at the lighthouse. `time`: in frames of the film.
    void early(double frame, int w, float shutterScale, vector<unsigned char> &rgb) {
        ready();
        const int who=production.who;
        const double at=frame/FPS;
        auto print=[&](Plate &p){ rgb.resize(size_t(p.w)*p.h*3); p.print(rgb.data()); };
        const auto dress=[&](Plate &p){
            p.shutterScale=shutterScale; p.who=who;
            p.pov=!lead ? Plate::WIDE : who>=0 || production.chase() ? Plate::FOLLOW : production.filmRide() ? Plate::WIDE : Plate::JACK;
            if (production.riding()) production.bindOpening(p,at);
        };
        if (who<0 || frame<EDIT[0].count) {
            Plate plate(sampleClock(frame), w, "build/cache");
            dress(plate); plate.draw(); print(plate);
        } else {                                               // the cut to the surface is not theirs: they go on down
            const float clock=EDIT[0].from+EDIT[0].count-1;
            Plate plate(clock, w, "build/cache", false, -1, true, EDIT[0].from/float(FPS)+at);
            dress(plate); Crash::dive(plate,float(at)); print(plate);
        }
    }
    // From here to there the light of the fire has gone, and they are among the things of the city.
    static constexpr double DARK=11, DEEP=14;
    double dilated() const { return 1.5*production.ride.at("follow").at("exposure").get<double>(); }     // eyes that have been in the dark for a while
    J through(int who, const string &name, const J &asked, bool live) {
        const string op=asked.at("op");
        const double t=asked.value("time",0.), at=film(t);
        require(at>=0 && at<film(ascent.start+ascent.duration)+1e-6,"outside the film");
        J req=asked;
        req.erase("pov");
        req["camera"]=sees(who,t).json();
        if (op=="sample") {
            J info=t<-lead ? req["camera"] : perform(req,live);
            info["view"]=name; info["exterior"]=true; info["exposure"]=dilated(); info["shutter"]=1;
            if (t<-lead) {
                info["vehicle"]=craft(-lead).json();
                if (asked.contains("sound")) info["sound"]=acoustics(production,asked,info,t);
            }
            return info;
        }
        if (op!="preview" && op!="raw" && op!="live") return perform(req,live);
        const int w=scene.at("render").at("width"), h=scene.at("render").at("height");
        vector<unsigned char> rgb, below;
        if (at<DEEP) early(at*FPS,w,asked.value("shutterScale",1.f),rgb);
        if (at>DARK) {
            J quiet=req;
            quiet["op"]="hold";
            perform(quiet,live);
            below.swap(held);
        }
        if (rgb.empty()) rgb.swap(below);
        else if (!below.empty()) {
            const float u=ss(DARK,DEEP,at);
            for (size_t i=0;i<rgb.size();i++) rgb[i]=(unsigned char)(mix(float(rgb[i]),float(below[i]),u)+.5f);
        }
        return give(op,rgb,w,h,asked,{{"renderer","passenger"},{"pov",name}});
    }
    vector<unsigned char> held;                                // a picture that is not shown yet
    J give(const string &op, const vector<unsigned char> &rgb, int w, int h, const J &req, J stats) {
        if (op=="raw") std::cout.write(reinterpret_cast<const char*>(rgb.data()),rgb.size());
        else {
            std::ofstream file;
            if (op!="live") file.open(req.at("output").get<string>(),std::ios::binary);
            std::ostream &out=op=="live" ? std::cout : file;
            out<<"P6\n"<<w<<' '<<h<<"\n255\n";
            out.write(reinterpret_cast<const char*>(rgb.data()),rgb.size());
            out.flush();
        }
        require(bool(std::cout),"encoder closed");
        return stats;
    }
    J execute(const J &asked, bool live = false) {
        const string op=asked.at("op");
        // The passengers turn their heads to the bathysphere, whoever looks.
        if (!Crash::Passengers::craft && lead) Crash::Passengers::craft=[this](float t){
            return craft(std::clamp(double(t)-lead-opening()/double(FPS),-double(lead),scene.at("keys").back().at("time").get<double>())).eye; };
        if (op=="povs") {
            J list=J::array({"wide","jack","follow"});
            for (const auto &m : Crash::passengers().all) list.push_back(Crash::Passengers::name(m));
            return {{"povs",list},{"pov",chosen}};
        }
        if (op=="pov") {
            const string name=asked.at("pov");
            require(production.riding() && lead,"only the film has other eyes");
            whose(name);
            chosen=name;
            return {{"pov",chosen}};
        }
        if (!production.riding()) return perform(asked,live);
        J req=asked;
        if (lead) req["film"]=film(asked.value("time",0.));
        const string name=asked.contains("camera") ? "" : asked.contains("pov") ? asked.at("pov").get<string>() : !chosen.empty() ? chosen : cue(asked.value("time",0.));
        std::unique_ptr<Borrowed> eyes;
        if (!name.empty()) {
            require(lead,"only the film has other eyes");
            eyes=std::make_unique<Borrowed>(production,whose(name));
        }
        if (production.who>=0) return through(production.who,name,req,live);
        const double t=asked.value("time",0.);
        if (lead && t<-lead && !asked.contains("camera") && (op=="preview" || op=="raw" || op=="live")) {
            require(film(t)>=0,"before the film");
            vector<unsigned char> rgb;
            early(std::round(film(t)*FPS),scene.at("render").at("width"),asked.value("shutterScale",1.f),rgb);
            return give(op,rgb,scene.at("render").at("width"),scene.at("render").at("height"),asked,{{"renderer","opening"}});
        }
        return perform(req,live);
    }
    J perform(const J &req, bool live = false) {
        string op = req.at("op");
        if(op=="sample" && production.riding() && lead && !req.contains("camera") && req.value("time",0.)<-lead) return opening(req);
        Camera cam = req.contains("camera") ? Camera(req.at("camera")) : sample(req.value("time", 0.));
        // One craft for every camera. The passenger is in the one that the others see, and looks out over its bow.
        const double since = lead ? std::max(req.value("time", 0.),-double(lead)) : req.value("time", 0.);      // before that it waits
        const Camera vehicle = !production.riding() ? cam : production.ride.contains("film") ? craft(since) : sample(since);
        double seconds=req.value("time",0.);
        // An explicit camera overrides the lens only. Jack rides on the same hull.
        if (production.riding() && !req.contains("camera")) {
            const float wide=cam.fov;
            cam=vehicle;
            if (!production.filmRide() && production.ride.contains("film")) cam.fov=mix(production.ride.at("film").at("fov").get<float>(),wide,ss(56,62,seconds));
        }
        bool lift=ascent.active(seconds);
        const bool plane=lift && production.flightView(seconds);
        if(lift && (production.filmRide() || plane) && !req.contains("camera")){
            cam.eye=mix(ascent.from,ascent.to,float((seconds-ascent.start)/ascent.duration));
            cam.target=ascent.aim;
            // He is inside now. What is left of the shot belongs to the plane that brought him.
            if(const J *view=production.flightView(seconds)){
                cam=production.withJack(*view)&&!production.chase()?production.jackHimself(*view,seconds):production.jackSees(*view,seconds);
                if(production.chase()&&production.withJack(*view)){
                    const V look=norm(cam.target-cam.eye);
                    // As far back as the tunnel behind him allows.
                    const float room=min(27.f,(view->at("jack").at("back").get<float>()-cam.eye.z)/-look.z);
                    cam.eye=cam.eye-look*room+norm(cross(look,V{0,1,0}))*view->at("jack").at("aside").get<float>()+V{0,3,0};
                }
            }else if(production.chase()){
                // It went in and the lens stayed out.
                cam=behind(scene.at("keys").back().at("time").get<double>());
            }
        }
        const bool follows = production.follows(seconds) && !req.contains("camera") && !lift;
        if (follows) cam=behind(seconds);
        const bool sinks = production.chase() && lead && seconds < production.ride.at("follow").at("from").get<double>() && !req.contains("camera");      // down the shaft, behind the craft
        const bool observer = production.filmRide() && !req.contains("camera") && !lift && !follows && !sinks;
        const bool outside = !observer && production.riding() &&
            (req.contains("camera") || follows || (lift && (production.filmRide() || plane)) || exterior(cam, req.value("time", 0.)));
        J lock =
            req.value("lock", req.contains("camera") ? J(nullptr) : scene.value("lock", J(nullptr)));
        require(!production.riding() || lock.is_null(), "ride already controls the camera");
        if (!lock.is_null())
            cam = mount(cam, lock, req.value("time", 0.));
        if (production.mode == "film") {
            require(!req.contains("camera") && op != "live" && op != "compose" && op != "near",
                    "use city mode for a 3D camera");
            if (op == "sample") {
                auto f = framing(req.value("time", 0.));
                return {{"panX", f.x},
                        {"panY", f.y},
                        {"zoom", f.zoom},
                        {"roll", f.roll},
                        {"exposure", f.exposure}};
            }
        }
        if (op == "sample" && production.riding()) {
            double t = req.value("time", 0.);
            J info = cam.json();
            info["view"] = observer ? "film" : sinks ? "shaft" : outside ? "exterior" : "passenger";
            if (observer) {
                Cut cut(onClock(int(std::round(curve(t, "sourceFrame", 0)))));
                auto lens = cut.view();
                info["position"] = xyz(lens.eye + Dive::CITY);
                info["target"] = xyz(lens.eye + Dive::CITY + lens.fwd * 100);
                info["roll"] = 0;
                info["fov"] = 360 * atan(.5 * HEIGHT / lens.F) / PI;
                info["center"] = {lens.center.x, lens.center.y};
            }
            info["exterior"] = outside;
            info["vehicle"] = vehicle.json();
            info["world"] = production.state(t);
            info["sourceFrame"] = curve(t, "sourceFrame", 0);
            if(req.contains("sound")) info["sound"]=acoustics(production,req,info,t);
            info["exposure"] = curve(t, "exposure", 1);
            info["shutter"] = curve(t, "shutter", 1);
            return info;
        }
        if (op == "sample")
            return cam.json();
        if (production.mode != "layout" && op == "inspect") {
            auto name = req.at("id").get<string>();
            require(world.places.count(name), "production inspect accepts named anchors only");
            return {{"id", name}, {"anchor", xyz(world.places.at(name))}};
        }
        if (op == "list") {
            J list = J::object();
            for (auto &[id, p] : world.places)
                list[id] = xyz(p);
            if (production.mode != "layout")
                return {{"places", list}, {"mode", production.mode}};
            return {
                {"places", list}, {"cells", world.cells.size()}, {"instances", world.objects.size()}};
        }
        if (production.mode != "layout" && op == "near")
            throw std::runtime_error("near queries layout bounds only, use city pick");
        if (op == "near") {
            J rows = J::array();
            float radius = req.at("radius");
            for (size_t i = 0; i < world.objects.size(); i++)
                if (world.objects[i].bounds().distance(cam.eye) <= radius)
                    rows.push_back(inspect(i));
            return rows;
        }
        if (op == "inspect" || op == "compose") {
            for (size_t i = 0; i < world.objects.size(); i++)
                if (world.objects[i].id == req.at("id")) {
                    auto &o = world.objects[i];
                    if (op == "inspect") {
                        J info = inspect(i);
                        if (!o.asset.empty())
                            stream.update({o.asset}, true);
                        const Mesh &m = !o.asset.empty() ? stream.ready.at(o.asset)
                                        : o.style == 6   ? world.link
                                                         : world.towers[o.style][0];
                        info["vertices"] = m.points.size();
                        info["triangles"] = m.faces.size();
                        return info;
                    }
                    cam.target = o.bounds().center();
                    cam.eye = cam.target + vec(req.at("offset"));
                    return Camera(cam.json()).json();
                }
            throw std::runtime_error("unknown id");
        }
        require(op == "preview" || op == "pick" || op == "live" || op == "raw" || op == "hold", "unknown operation");
        Frame frame(world, stream, scene, cam);
        J stats;
        if (production.mode != "layout") {
            double t = req.value("time", 0.);
            if (lift && !outside) {
                require(op!="pick","station insert has no depth buffer");
                ascent.draw(t,frame.w,frame.h,frame.image);
                stats={{"renderer","ascent"}};
            } else if (lift) {
                // The lens that waits before the ring keeps its light.
                const float light=production.who>=0 ? dilated() : production.chase()&&!production.flightView(t) ? production.ride.at("follow").at("exposure").get<float>() : .31f;
                stats=production.draw(frame,1187,Framing(J::object()),req,light,1,&vehicle,false,ascent.fade(t)*(production.who>=0 ? 1.f : production.flightFade(t)));
            } else if (t<0 && lead && !observer && !outside) {
                require(op!="pick","boarding insert has no depth buffer");
                cabin.behind=production.chase();
                cabin.draw(t+lead,frame.w,frame.h,frame.image);
                stats={{"renderer","boarding"}};
            } else if (production.riding()) {
                const double source = curve(lead ? std::max(t,-double(lead)) : t, "sourceFrame", 0);
                // The shutter belongs to the film. Before the passengers and before a free lens it stays open, and the
                // light of the film's own shots only comes to a free one with the ride.
                const auto &behind = production.ride.contains("follow") ? production.ride.at("follow") : J::object();
                const bool theirs = production.who>=0, free = outside && lead;
                const double own = curve(std::max(t,0.), "exposure", 1), steady = behind.value("exposure", .42);
                const double light = follows ? steady*ss(-.05f,1.1f,t-behind.at("from").get<double>()) : theirs ? dilated()
                    : free ? mix(steady, own, double(ss(0,8,t))) : curve(t, "exposure", 1);
                stats = production.draw(frame, source, Framing(J::object()), req, light,
                                        follows || theirs || free ? 1 : curve(t, "shutter", 1), outside || observer ? &vehicle : nullptr, observer);
            } else {
                require(t >= 0 && t < FRAMES / double(FPS), "invalid film time");
                stats =
                    production.draw(frame, production.first + (req.value("native60", false) ? t*FPS : std::round(t*FPS)),
                                    production.mode == "film" ? framing(t) : Framing(J::object()), req);
            }
            if (op == "pick")
                return stats;
        } else if (op == "pick") {
            frame.geometry(true);
            int x = req.at("x"), y = req.at("y");
            require(x >= 0 && x < frame.w && y >= 0 && y < frame.h, "outside image");
            auto p = frame.pixels[y * frame.w + x];
            if (!p.inv)
                return nullptr;
            J hit = p.id >= 0 ? inspect(p.id) : J{{"id", p.id == -2 ? "cluster" : "seabed"}};
            hit["point"] = xyz(cam.eye + frame.ray(x, y) / p.inv);
            hit["normal"] = xyz(p.normal);
            return hit;
        } else {
            frame.render(!live);
            stats = frame.stats();
        }
        if (op == "hold") {
            held.swap(frame.image);
            return stats;
        }
        if (op == "raw") {
            std::cout.write(reinterpret_cast<const char *>(frame.image.data()), frame.image.size());
            require(bool(std::cout), "encoder closed");
            return stats;
        }
        if (live) {
            frame.write(std::cout);
            std::cout.flush();
        } else {
            std::ofstream out(req.at("output").get<string>(), std::ios::binary);
            frame.write(out);
        }
        return stats;
    }
};
} // namespace city
int main(int argc, char **argv) {
    using namespace city;
    try {
        if (argc < 3 || string(argv[1]) == "--help") {
            std::cout << "director SHOT.json list|inspect ID|near RADIUS [T]|compose ID DX DY DZ|sample "
                         "T|pick X Y [T]|preview OUT.ppm [T]|sequence DIR|session|live|rawvfr FIRST END WIDTH TICKS\n";
            return argc == 2 ? 0 : 1;
        }
        string cmd = argv[2];
        Shot shot(argv[1], cmd == "preview" || cmd == "live" || cmd == "session" || cmd == "pick");
        auto arg = [&](int i) {
            require(i < argc, "missing argument");
            return string(argv[i]);
        };
        auto num = [&](int i) {
            auto n = J::parse(arg(i));
            return n.get<double>();
        };
        if (cmd == "raw" || cmd == "raw60" || cmd == "rawvfr") {
            Jack::rig();
            const bool variable = cmd == "rawvfr";
            const bool native = cmd != "raw";
            const int rate = variable ? 120 : native ? 60 : FPS;
            const auto boundary = [rate](int n) { return (n*rate + FPS-1)/FPS; };
            require(shot.production.mode != "layout", "choose film or city for production");
            int first = std::stoi(arg(3)), end = std::stoi(arg(4)), w = std::stoi(arg(5));
            const auto &prod = shot.production;
            const int begin = prod.first;
            const int boards=begin-shot.lead*FPS, earliest=shot.lead ? boards-shot.opening() : 0;
            const int rideEnd =
                prod.riding()
                    ? begin + int(ceil(shot.scene.at("keys").back().at("time").get<double>() * FPS))
                    : 0;
            const int limit = shot.lead ? rideEnd+int(shot.ascent.duration*FPS) : prod.riding() ? rideEnd : FRAMES;
            require(first >= (prod.riding() ? earliest*rate/FPS : boundary(begin)) && first < end && end <= boundary(limit) && w >= 160 &&
                        w <= 7680 && w % 8 == 0,
                    "invalid frame range or width");
            shot.scene["render"]["width"] = w;
            int h = int(roundf(w * float(HEIGHT) / WIDTH));
            shot.scene["render"]["height"] = h;
            if ((prod.riding() || native) && cloud.data.empty())
                cloud.data = readData<V>("build/cache/sky.bin", Cloud::W * Cloud::H);
            // A part carries absolute 120 Hz presentation ticks. The final
            // boundary is exclusive and supplies the last exposure interval.
            vector<int> ticks;
            if (variable) {
                ticks = J::parse(arg(6)).get<vector<int>>();
                require(!ticks.empty() && ticks.front()==first && ticks.back()<end,
                        "invalid VFR endpoints");
                ticks.push_back(end);
                for (size_t i=1;i<ticks.size();++i)
                    require(ticks[i]>ticks[i-1] && ticks[i]<=end && ticks[i]-ticks[i-1]<=5,
                            "invalid VFR interval");
            }
            for (int f=first, i=0; f<end; f=variable ? ticks[++i] : f+1) {
                const float shutterScale = variable ? (ticks[i+1]-f)*FPS/120.f : 1.f;
                const double authored = double(f)*FPS/rate;
                const string name = shot.lead ? shot.cue((authored-begin)/FPS) : "";
                std::unique_ptr<Shot::Borrowed> eyes;
                if (!name.empty()) eyes=std::make_unique<Shot::Borrowed>(shot.production,Shot::whose(name));
                if (prod.who>=0) {
                    shot.execute({{"op","raw"},{"native60",native},{"shutterScale",shutterScale},{"time",(authored-begin)/FPS},{"pov",name}});
                } else if ((shot.lead && authored<boards) || (!shot.lead && prod.riding() && authored<begin)) {
                    // The story itself, before the ride has begun.
                    vector<unsigned char> pixels;
                    shot.early(shot.lead ? authored-earliest : authored, w, shutterScale, pixels);
                    std::cout.write(reinterpret_cast<const char *>(pixels.data()), pixels.size());
                    require(bool(std::cout),"encoder closed");
                } else if (shot.lead && !prod.filmRide() && authored<begin) {
                    vector<unsigned char> pixels;
                    shot.cabin.draw((authored-boards)/FPS,w,h,pixels);
                    std::cout.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
                    require(bool(std::cout),"encoder closed");
                } else {
                    double time = (authored - begin) / FPS;
                    // The last key can be rounded to microseconds. Hold its state
                    // until the edit boundary without extending the ride.
                    if (native && prod.riding() && !shot.ascent.active(time))
                        time = std::min(time, shot.scene.at("keys").back().at("time").get<double>());
                    shot.execute({{"op", "raw"}, {"native60", native}, {"shutterScale", shutterScale}, {"time", time}});
                }
            }
            return 0;
        }
        if (cmd == "key") {
            auto key = read(arg(4));
            if (shot.production.mode == "film") {
                Framing crop(key);
            } else if (shot.production.riding()) {
                Camera camera(key);
                double at = num(3);
                for (auto field : {"sourceFrame", "shutter", "exposure"})
                    if (!key.contains(field))
                        key[field] = shot.curve(at, field, 1);
            } else
                key = Camera(key).json();
            double t = num(3);
            require(t >= 0 && t < 86400, "invalid key time");
            key["time"] = t;
            auto &keys = shot.scene["keys"];
            auto it = std::find_if(keys.begin(), keys.end(),
                                   [&](const J &k) { return k.at("time").get<double>() >= t; });
            if (it != keys.end() && it->at("time") == t) {
                key["ease"] = it->value("ease", "smooth");
                *it = key;
            } else
                keys.insert(it, key);
            std::cout << shot.scene.dump(2) << std::endl;
            return 0;
        }
        if (cmd == "session" || cmd == "live") {
            string line;
            while (std::getline(std::cin, line)) {
                try {
                    auto result = shot.execute(J::parse(line), cmd == "live");
                    if (cmd == "session")
                        std::cout << result.dump() << std::endl;
                } catch (const std::exception &e) {
                    if (cmd == "live")
                        throw;
                    std::cout << J{{"error", e.what()}}.dump() << std::endl;
                }
            }
            return 0;
        }
        if (cmd == "sequence") {
            fs::path dir = arg(3);
            fs::create_directories(dir);
            int rate = shot.scene.at("fps");
            double end = shot.scene.at("keys").back().at("time");
            int count = max(1, int(ceil(end * rate)));
            for (int i = 0; i < count; i++) {
                char name[40];
                snprintf(name, sizeof(name), "%06d.ppm", i);
                shot.execute(
                    {{"op", "preview"}, {"output", (dir / name).string()}, {"time", double(i) / rate}});
            }
            std::cout << J{{"frames", count}, {"fps", rate}}.dump() << std::endl;
            return 0;
        }
        J r = {{"op", cmd}};
        if (cmd == "compose" || cmd == "inspect")
            r["id"] = arg(3);
        if (cmd == "compose")
            r["offset"] = {num(4), num(5), num(6)};
        if (cmd == "near")
            r["radius"] = num(3);
        if (cmd == "preview")
            r["output"] = arg(3);
        if (cmd == "sample")
            r["time"] = num(3);
        if (cmd == "pick") {
            r["x"] = int(num(3));
            r["y"] = int(num(4));
            if (argc > 5)
                r["time"] = num(5);
        }
        if ((cmd == "preview" || cmd == "near") && argc > 4)
            r["time"] = num(4);
        std::cout << shot.execute(r).dump() << std::endl;
    } catch (const std::exception &e) {
        std::cerr << J{{"error", e.what()}}.dump() << std::endl;
        return 1;
    }
}
