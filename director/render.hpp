#pragma once
#include "world.hpp"
namespace city {
struct Camera {
    V eye, target;
    float fov, roll;
    explicit Camera(const J &a)
        : eye(vec(a.at("position"))), target(vec(a.at("target"))), fov(a.at("fov")),
          roll(a.value("roll", 0.f)) {
        require(length(eye - target) > .0001f && fov > 1 && fov < 175 && std::isfinite(roll),
                "invalid camera or coincident target");
    }
    J json() const {
        return {{"position", xyz(eye)}, {"target", xyz(target)}, {"fov", fov}, {"roll", roll}};
    }
};
struct Pixel {
    float inv = 0;
    V normal;
    Finish mat = Rock;
    int id = -1;
    V albedo{-1,0,0};
};
struct Frame {
    World &world;
    Stream &stream;
    Camera cam;
    int w, h;
    float focal, far, falloff, exposure, lod;
    bool rooms, cull, detailed;
    V fog;
    V right, up, forward;
    vector<Pixel> pixels;
    vector<unsigned char> image;
    int hidden = 0, culled = 0, clusters = 0, triangles = 0, levels[3] = {};
    static constexpr float near = .08f;
    Frame(World &world, Stream &stream, const J &scene, Camera camera)
        : world(world), stream(stream), cam(camera) {
        auto &r = scene.at("render");
        w = r.at("width");
        h = r.at("height");
        require(w >= 16 && h >= 16 && w <= 8192 && h <= 8192 && w * h <= 18000000, "invalid resolution");
        focal = h * .5f / tanf(cam.fov * PI / 360);
        far = r.at("distance");
        lod = r.at("lod");
        detailed = r.value("surfaceDetail", true);
        rooms = r.at("rooms");
        cull = r.value("occlusion", true);
        auto &l = scene.at("lighting");
        fog = vec(l.at("water"));
        falloff = l.at("density");
        exposure = l.at("exposure");
        require(far > 0 && far < 1e6 && lod > 0 && falloff >= 0 && exposure > 0,
                "bad render parameters");
        forward = norm(cam.target - cam.eye);
        V side = norm(cross(forward, abs(forward.y) > .99999f ? V{0, 0, 1} : V{0, 1, 0}));
        float a = cam.roll * PI / 180;
        right = side * cosf(a) + cross(side, forward) * sinf(a);
        up = cross(right, forward);
        pixels.resize(w * h);
        image.resize(w * h * 3);
    }
    V view(V p) const {
        V d = p - cam.eye;
        return {dot(d, right), -dot(d, up), dot(d, forward)};
    }
    V project(V p) const { return {w * .5f + p.x * focal / p.z, h * .5f + p.y * focal / p.z, 1 / p.z}; }
    V ray(int x, int y) const {
        return forward + right * ((x + .5f - w * .5f) / focal) - up * ((y + .5f - h * .5f) / focal);
    }
    // Near-plane intersections are conservatively visible. Reject only when every
    // covered sample is nearer than the closest possible point of the entire box.
    bool visible(Bounds box) {
        Bounds screen;
        int behind = 0;
        for (int i = 0; i < 8; i++) {
            V v = view(box.corner(i));
            if (v.z <= near)
                behind++;
            else
                screen.add(project(v));
        }
        if (behind == 8 || box.distance(cam.eye) > far) {
            culled++;
            return false;
        }
        if (behind)
            return true;
        int x0 = int(clamp(floorf(screen.lo.x), 0, w)), x1 = int(clamp(ceilf(screen.hi.x), 0, w));
        int y0 = int(clamp(floorf(screen.lo.y), 0, h)), y1 = int(clamp(ceilf(screen.hi.y), 0, h));
        if (x1 <= x0 || y1 <= y0) {
            culled++;
            return false;
        }
        if (!cull)
            return true;
        for (int y = y0; y < y1; y++)
            for (int x = x0; x < x1; x++)
                if (pixels[y * w + x].inv <= screen.hi.z + 1e-6f)
                    return true;
        hidden++;
        return false;
    }
    void triangle(V a, V b, V c, Pixel face, const Albedo *map, P ta, P tb, P tc) {
        int x0 = clamp(floorf(min(a.x, min(b.x, c.x))), 0, w),
            x1 = clamp(ceilf(max(a.x, max(b.x, c.x))), 0, w);
        int y0 = clamp(floorf(min(a.y, min(b.y, c.y))), 0, h),
            y1 = clamp(ceilf(max(a.y, max(b.y, c.y))), 0, h);
        if (x1 <= x0 || y1 <= y0)
            return;
        V u = b - a, v = c - a;
        float area = u.x * v.y - u.y * v.x;
        if (abs(area) < 1e-7f)
            return;
        triangles++;
        for (int y = y0; y < y1; y++)
            for (int x = x0; x < x1; x++) {
                float dx = x + .5f - a.x, dy = y + .5f - a.y;
                float j = (dx * v.y - dy * v.x) / area, k = (dy * u.x - dx * u.y) / area;
                if (j < 0 || k < 0 || j + k > 1)
                    continue;
                float iz = a.z + j * u.z + k * v.z;
                auto &p = pixels[y * w + x];
                if (iz > p.inv && iz > 1 / far) {
                    p = face;
                    p.inv = iz;
                    if (map) {
                        P uv = (ta*((1-j-k)*a.z) + tb*(j*b.z) + tc*(k*c.z))/iz;
                        p.albedo = map->sample(uv);
                    }
                }
            }
    }
    vector<V> transformed;
    void draw(const Mesh &mesh, int id, V origin = {}, V scale = white, float yaw = 0) {
        float cs = cosf(yaw), sn = sinf(yaw);
        auto rotate = [=](V p) { return V{cs * p.x + sn * p.z, p.y, cs * p.z - sn * p.x}; };
        transformed.clear();
        for (V p : mesh.points)
            transformed.push_back(view(origin + rotate(p * scale)));
        for (auto f : mesh.faces) {
            V a = transformed[f.a], b = transformed[f.b], c = transformed[f.c];
            if (max(a.z, max(b.z, c.z)) < near)
                continue;
            auto &q = mesh.points;
            V n = norm(cross((q[f.b] - q[f.a]) * scale, (q[f.c] - q[f.a]) * scale));
            n = rotate(n);
            if (dot(n, origin + rotate(q[f.a] * scale) - cam.eye) > 0)
                n = n * -1;
            V poly[4];
            P tex[4];
            const Albedo *map = detailed && f.texture >= 0 ? &mesh.textures[f.texture] : nullptr;
            P prevUV = map ? mesh.uv[f.c] : P{};
            int corner = 0, indices[] = {f.a, f.b, f.c};
            int count = 0;
            V prev = c;
            for (V cur : {a, b, c}) {
                P uv = map ? mesh.uv[indices[corner++]] : P{};
                if ((prev.z < near) != (cur.z < near)) {
                    float t = (near - prev.z) / (cur.z - prev.z);
                    tex[count] = mix(prevUV, uv, t);
                    V hit = mix(prev, cur, t);
                    hit.z = near;
                    poly[count++] = project(hit);
                }
                if (cur.z >= near) {
                    tex[count] = uv;
                    poly[count++] = project(cur);
                }
                prevUV = uv;
                prev = cur;
            }
            for (int i = 2; i < count; i++)
                triangle(poly[0], poly[i - 1], poly[i], {0, n, f.mat, id}, map, tex[0], tex[i-1], tex[i]);
        }
    }
    void geometry(bool wait) {
        vector<std::pair<float, Cell *>> ordered;
        for (auto &[key, c] : world.cells) {
            float d = c.b.distance(cam.eye);
            if (d <= far)
                ordered.emplace_back(d, &c);
        }
        std::stable_sort(ordered.begin(), ordered.end(),
                         [](auto a, auto b) { return a.first < b.first; });
        auto quality = [&](Bounds b) {
            float range = b.distance(cam.eye) / lod;
            return range < 185 ? 0 : range < 600 ? 1 : 2;
        };
        vector<string> wanted;
        for (auto [d, c] : ordered)
            for (int i : c->items) {
                auto &o = world.objects[i];
                const string &path = o.file(quality(o.bounds()));
                if (!path.empty() && o.bounds().distance(cam.eye) <= far &&
                    std::find(wanted.begin(), wanted.end(), path) == wanted.end())
                    wanted.push_back(path);
            }
        stream.update(wanted, wait);
        for (auto [d, c] : ordered) {
            if (!visible(c->b))
                continue;
            bool merged = d > lod * 860;
            if (merged && !c->proxy.faces.empty()) {
                draw(c->proxy, -2);
                clusters++;
            }
            for (int i : c->items) {
                auto &o = world.objects[i];
                if (merged && o.asset.empty())
                    continue;
                auto b = o.bounds();
                if (!visible(b))
                    continue;
                int level = quality(b);
                levels[level]++;
                auto it = stream.ready.find(o.file(level));
                auto &mesh = it != stream.ready.end() ? it->second
                             : o.style == 6           ? world.link
                                                      : world.towers[o.style][level];
                draw(mesh, i, o.base, o.scale, o.yaw);
            }
        }
        draw(world.terrain, -3);
    }
    // Only nearby geometry above the tangent plane contributes contact shadows.
    float contact(int x, int y, V p, V n, float depth) const {
        int step = int(clamp(2.5f*focal/depth, 1, 12));
        float sum = 0;
        for (int j=-1; j<=1; j++) for (int i=-1; i<=1; i++) {
            int u=x+i*step, v=y+j*step;
            if ((!i && !j) || u<0 || v<0 || u>=w || v>=h) continue;
            float iz = pixels[v*w+u].inv;
            if (iz <= 0) continue;
            V delta = ray(u,v)/iz-p;
            float dist = length(delta);
            sum += clamp((dot(n,delta)-.04f)/(dist+.01f)) * ss(10,1,dist);
        }
        return expf(-.32f*sum);
    }
    V shade(int x, int y) const {
        auto &hit = pixels[y * w + x];
        V dir = ray(x, y), unit = norm(dir);
        float distance = hit.inv ? length(dir) / hit.inv : far;
        V p = cam.eye + unit * distance;
        float haze = 1 - expf(-distance * falloff);
        float shaft = .5f + .5f * sinf(17 * unit.x + 9 * unit.z + 2 * sinf(28 * unit.z + unit.y * 5));
        V water = fog * (.48f + .72f * ss(-.7f, .5f, unit.y) + .15f * shaft);
        water *= .4f + .65f * ss(.25f, -.44f, unit.y);
        if (!hit.inv)
            return water;
        V n = hit.normal;
        float diffuse = .28f + .72f * max(0.f, dot(n, {-.48f, .76f, .44f}));
        float low = expf(-abs(p.y) * .018f);
        float patch = .6f + .4f * sinf(p.x * .026f + p.z * .013f);
        V glow = V{.03f, .53f, .43f} * (low * patch);
        V col = V{.11f, .22f, .24f} * diffuse;
        if (hit.mat == Rock)
            col = V{.035f, .092f, .081f} * (.8f + .3f * sinf(p.x * .51f) * sinf(p.z * .53f));
        if (hit.mat == Brass)
            col = V{.56f, .37f, .15f} * diffuse;
        if (hit.mat == Light)
            col = hit.id % 3 ? V{1.8f, .82f, .26f} : V{.36f, 1.5f, 1.2f};
        if (hit.mat == GreenSign)
            col = V{.28f, 1.8f, .78f};
        if (hit.mat == Metal)
            col = V{.4f, .54f, .55f} * diffuse;
        if (hit.mat == Glass && abs(n.y) < .4f) {
            float u = abs(n.x) > .5f ? p.z : p.x;
            float a = u / 3.3f, b = p.y / 4.1f;
            float lit = rnd(uint32_t(int(floorf(a))) * 7111u + uint32_t(int(floorf(b))) * 71u +
                            uint32_t(hit.id));
            float edge = min(min(fract(a), 1 - fract(a)), min(fract(b), 1 - fract(b)));
            col = col * .55f + water * (.13f + .7f * sq(1 - abs(dot(n, unit))));
            if (edge > .105f && lit > .78f) {
                float shade = .65f;
                if (rooms && distance < 150) {
                    // Intersect the sightline with a virtual back wall 2 metres behind the pane.
                    float depth = 2 / max(.04f, abs(dot(unit, n)));
                    float s = fract(a) + (abs(n.x) > .5f ? unit.z : unit.x) * depth / 3.3f,
                          t = fract(b) + unit.y * depth / 4.1f;
                    shade =
                        (s < 0 || s > 1 || t < 0 || t > 1) ? .34f : (t < .35f && s < .7f ? .14f : .92f);
                }
                col += (lit > .92f ? V{1.7f, .96f, .29f} : V{.26f, .93f, .76f}) *
                       (shade * (lit - .58f) * 4 * ss(880, 230, distance));
            }
        }
        // Directional relief and light scattered through water near the streets.
        if (hit.mat != Light && hit.mat != GreenSign)
            col *= .22f + .4f * diffuse;
        if (detailed && (hit.mat == Metal || hit.mat == Brass || hit.mat == Stone)) {
            float facing = clamp(-dot(n,unit)), edge = powf(1-facing,5);
            V mirror = unit + n*(2*facing);
            V base = hit.albedo.x >= 0 ? hit.albedo : col;
            float ao = contact(x,y,p-cam.eye,n,1/hit.inv);
            float metal = hit.mat == Stone ? 0.f : hit.mat == Brass ? .84f : .55f;
            V tint = mix(white*.04f, base, metal);
            V fresnel = mix(tint,white,edge);
            float sky = ss(-.35f,.95f,mirror.y);
            float glint = powf(clamp(dot(mirror,{-.48f,.76f,.44f})),hit.mat==Brass ? 64.f : 24.f);
            V reflected = V{.14f,.47f,.49f}*(.06f+.64f*sky) + V{1,.85f,.6f}*(2*glint);
            col = (base*(.12f+.75f*diffuse)*(1-.65f*metal) + fresnel*reflected)*ao;
        }
        float beam = powf(max(0.f, cosf(p.x * .074f + p.y * .02f + p.z * .013f)), 15);
        glow *= .65f + .62f * beam;
        if (detailed) {
            V trans{expf(-distance*falloff*1.85f),1-haze,expf(-distance*falloff*.86f)};
            V scatter = water + glow*((1-haze)*1.25f);
            return col*trans + scatter*(white-trans);
        }
        return mix(col + glow * .13f, water + glow * (1 - haze) * 3.8f, haze);
    }
    void render(bool wait) {
        geometry(wait);
        // Accumulate highlights into a small buffer for a separable glow.
        int bw = (w + 3) / 4, bh = (h + 3) / 4;
        vector<V> color(w * h), bloom(bw * bh), tmp(bw * bh);
#pragma omp parallel for if (w * h > 200000) num_threads(4)
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                color[y * w + x] = shade(x, y) * exposure;
            }
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                V c = color[y * w + x];
                bloom[(y / 4) * bw + x / 4] += c * (max(0.f, luma(c) - .14f) / 16);
            }
        for (int pass = 0; pass < 4; pass++) {
            for (int y = 0; y < bh; y++)
                for (int x = 0; x < bw; x++) {
                    V sum;
                    for (int j = -3; j <= 3; j++) {
                        int u = pass % 2 ? x : min(bw - 1, max(0, x + j)),
                            v = pass % 2 ? min(bh - 1, max(0, y + j)) : y;
                        sum += bloom[v * bw + u];
                    }
                    tmp[y * bw + x] = sum / 7;
                }
            tmp.swap(bloom);
        }
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                float xx = 2.f * x / w - 1, yy = 2.f * y / h - 1;
                V c = (color[y * w + x] + bloom[(y / 4) * bw + x / 4] * 1.7f) *
                      (1 - .24f * (xx * xx + yy * yy));
                int i = (y * w + x) * 3;
                for (float v : {c.x, c.y, c.z})
                    image[i++] = static_cast<unsigned char>(255 * sqrtf(clamp(v / (1 + v))));
            }
    }
    J stats() const {
        return {{"culled", culled},
                {"occluded", hidden},
                {"cellsMerged", clusters},
                {"instancesByLOD", {levels[0], levels[1], levels[2]}},
                {"triangles", triangles},
                {"resident", stream.ready.size()},
                {"loading", stream.jobs.size()}};
    }
    void write(std::ostream &out) const {
        out << "P6\n" << w << " " << h << "\n255\n";
        out.write(reinterpret_cast<const char *>(image.data()), image.size());
        require(bool(out), "image write failed");
    }
};
} // namespace city
