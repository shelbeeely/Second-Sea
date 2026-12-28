#pragma once
#include "rapture.h"
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <map>
#include <nlohmann/json.hpp>
#include <sstream>
#include <thread>
namespace city {
using J = nlohmann::json;
namespace fs = std::filesystem;
using std::string;
void require(bool ok, string why) {
    if (!ok)
        throw std::runtime_error(why);
}
J xyz(V v) { return {v.x, v.y, v.z}; }
V vec(const J &a) {
    require(a.is_array() && a.size() == 3, "expected [x,y,z]");
    V v{a.at(0), a.at(1), a.at(2)};
    require(dot(v, v) < 1e16f, "coordinate out of range");
    return v;
}
J read(const fs::path &path) {
    std::ifstream in(path);
    require(bool(in), "cannot open " + path.string());
    return J::parse(in);
}
float length(V a) { return sqrtf(dot(a, a)); }
struct Bounds {
    V lo{1e9, 1e9, 1e9}, hi{-1e9, -1e9, -1e9};
    void add(V p) {
        lo = {min(lo.x, p.x), min(lo.y, p.y), min(lo.z, p.z)};
        hi = {max(hi.x, p.x), max(hi.y, p.y), max(hi.z, p.z)};
    }
    V center() const { return (lo + hi) * .5f; }
    V size() const { return hi - lo; }
    V corner(int i) const { return {i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z}; }
    float distance(V p) const {
        return length({max(0.f, max(lo.x - p.x, p.x - hi.x)), max(0.f, max(lo.y - p.y, p.y - hi.y)),
                       max(0.f, max(lo.z - p.z, p.z - hi.z))});
    }
};
enum Finish { Stone, Glass, Brass, Light, Rock, Metal, GreenSign };
struct Face {
    int a, b, c;
    Finish mat;
    int texture = -1;
};
// Private Lighthouse OBJ extensions use the same index for UVs and positions.
struct Albedo {
    int w, h;
    vector<V> texels;
    explicit Albedo(std::istream &row) {
        string hex;
        require(bool(row >> w >> h >> hex) && w >= 4 && h >= 4 && w <= 256 && h <= 256 &&
                hex.size() == size_t(6*w*h), "bad BSM texture dimensions");
        auto digit = [](char c) {
            if (c >= '0' && c <= '9') return c-'0';
            require(c >= 'a' && c <= 'f', "bad BSM texture data");
            return c-'a'+10;
        };
        auto channel = [&](int i) { return sq((16*digit(hex[i])+digit(hex[i+1]))/255.f); };
        for (int i=0; i<6*w*h; i+=6)
            texels.push_back({channel(i),channel(i+2),channel(i+4)});
    }
    V sample(P uv) const {
        float x = w*fract(uv.x)-.5f, y = h*fract(1-uv.y)-.5f;
        int a = int(floorf(x)), b = int(floorf(y));
        auto at = [&](int i,int j) { return texels[((b+j+h)%h)*w+(a+i+w)%w]; };
        return mix(mix(at(0,0),at(1,0),x-a),mix(at(0,1),at(1,1),x-a),y-b);
    }
};
struct Mesh {
    vector<P> uv;
    vector<Albedo> textures;
    vector<V> points;
    vector<Face> faces;
    void box(V center, V size, Finish m) {
        int k = points.size();
        Bounds b{center - size * .5f, center + size * .5f};
        for (int i = 0; i < 8; i++)
            points.push_back(b.corner(i));
        for (auto q : {std::array<int, 4>{0, 1, 3, 2},
                       {4, 6, 7, 5},
                       {0, 2, 6, 4},
                       {1, 5, 7, 3},
                       {0, 4, 5, 1},
                       {2, 3, 7, 6}}) {
            faces.push_back({k + q[0], k + q[1], k + q[2], m});
            faces.push_back({k + q[0], k + q[2], k + q[3], m});
        }
    }
};
// Local origin at the base. All prototypes fit a unit cube.
Mesh tower(int style, int lod) {
    Mesh m;
    int levels = lod == 2 ? 1 : 3 + style % 3;
    for (int i = 0; i < levels; i++) {
        float w = .94f - .54f * i / levels, y = i ? .62f + .31f * (i - 1) / (levels - 1) : 0;
        float top = i + 1 == levels ? (lod == 2 ? 1.f : .93f) : .62f + .31f * i / (levels - 1);
        m.box({0, (y + top) / 2, 0}, {w, top - y, w}, Glass);
        if (lod == 2)
            continue;
        m.box({0, top - .009f, 0}, {w + .04f, .018f, w + .04f}, Brass);
        if (lod == 0 || (i == 0 && style % 2))
            for (int j = -2; j <= 2; j++)
                for (int side : {-1, 1}) {
                    float f = w * .22f * j, h = top - y;
                    m.box({f, y + h / 2, side * w / 2}, {.025f, h, .045f}, j ? Stone : Brass);
                    m.box({side * w / 2, y + h / 2, f}, {.045f, h, .025f}, j ? Stone : Brass);
                }
    }
    if (lod < 2) {
        if (style == 1 || style == 4) {
            for (int side : {-1, 1}) {
                m.box({side * .32f, .41f, 0}, {.18f, .82f, .49f}, Glass);
                m.box({side * .32f, .82f, 0}, {.19f, .022f, .51f}, Brass);
                m.box({side * .32f, .836f, 0}, {.12f, .012f, .35f}, Light);
            }
        }
        if (style >= 3) {
            for (int i = -1; i <= 1; i++)
                m.box({.14f * i, .956f, 0}, {.031f, .088f - .042f * abs(i), .04f}, Brass);
        }
        if (style == 0 || style == 3) {
            for (int j = 0; j < 4; j++)
                m.box({0, .936f + .012f * j, 0}, {.36f - .065f * j, .012f, .36f - .065f * j},
                      j % 2 ? Light : Brass);
        } else
            m.box({0, .946f, 0}, {.28f, .032f, .28f}, style == 5 ? Brass : Light);
        m.box({0, .981f, 0}, {.055f, .038f, .055f}, Brass);
    }
    return m;
}
// OBJ positions and polygon fans. Normalize to the declared instance bounds.
Mesh readObj(fs::path path, bool normalize) {
    std::ifstream in(path);
    require(bool(in), "cannot stream " + path.string());
    Mesh m;
    Bounds b;
    int texture = -1;
    Finish finish = Metal;
    string line;
    while (std::getline(in, line)) {
        std::istringstream row(line);
        string tag;
        row >> tag;
        if (tag == "vt") {
            P uv;
            if (row >> uv.x >> uv.y && dot(uv,uv) < 1e12f) m.uv.push_back(uv);
        }
        if (tag == "#bsm_rgb") {
            texture = int(m.textures.size());
            m.textures.emplace_back(row);
        }
        if (tag == "usemtl") {
            texture = -1;
            string material;
            row >> material;
            finish = Metal;
            if (material.rfind("bsm_", 0) == 0) {
                string kind = material.substr(material.rfind('_') + 1);
                if (kind == "brass") finish = Brass;
                if (kind == "light") finish = Light;
                if (kind == "green") finish = GreenSign;
                if (kind == "stone") finish = Stone;
            }
        }
        if (tag == "v") {
            V v;
            require(bool(row >> v.x >> v.y >> v.z) && dot(v, v) < 1e16f, "bad OBJ vertex");
            m.points.push_back(v);
            b.add(v);
        }
        if (tag == "f") {
            string item;
            vector<int> ids;
            while (row >> item && item[0] != '#') {
                int i = std::stoi(item.substr(0, item.find('/')));
                int n = m.points.size();
                i = i < 0 ? n + i : i - 1;
                require(i >= 0 && i < n, "bad OBJ index");
                ids.push_back(i);
            }
            if (texture >= 0) require(m.uv.size() == m.points.size(), "BSM requires per-vertex UVs");
            require(ids.size() >= 3, "bad OBJ face");
            for (size_t i = 2; i < ids.size(); i++)
                m.faces.push_back({ids[0], ids[i - 1], ids[i], finish, texture});
        }
    }
    require(!m.faces.empty(), "empty OBJ " + path.string());
    if (!normalize) return m;
    V s = b.size();
    for (auto &p : m.points) {
        p = p - b.lo;
        p = {s.x ? p.x / s.x - .5f : 0, s.y ? p.y / s.y : 0, s.z ? p.z / s.z - .5f : 0};
    }
    return m;
}
Mesh loadObj(fs::path path) { return readObj(path, true); }
struct Instance {
    string id;
    V base, scale;
    int style;
    string asset;
    string medium = {}, low = {};
    float yaw = 0;
    const string &file(int level) const {
        if (level == 2 && !low.empty())
            return low;
        if (level > 0 && !medium.empty())
            return medium;
        return asset;
    }
    Bounds bounds() const {
        V r{scale.x * .5f, 0, scale.z * .5f};
        float a = abs(cosf(yaw)), b = abs(sinf(yaw));
        r = {r.x * a + r.z * b, 0, r.z * a + r.x * b};
        return {base - r, base + V{r.x, scale.y, r.z}};
    }
};
struct Cell {
    Bounds b;
    vector<int> items;
    Mesh proxy;
};
struct World {
    vector<Instance> objects;
    std::map<std::pair<int, int>, Cell> cells;
    std::map<string, V> places;
    Mesh towers[6][3], link, terrain;
    void add(Instance o) {
        auto &c = cells[{int(floorf(o.base.x / 256)), int(floorf(o.base.z / 256))}];
        auto b = o.bounds();
        c.b.add(b.lo);
        c.b.add(b.hi);
        c.items.push_back(objects.size());
        objects.push_back(o);
    }
    explicit World(const J &scene, const fs::path &root) {
        for (int i = 0; i < 6; i++)
            for (int l = 0; l < 3; l++)
                towers[i][l] = tower(i, l);
        link.box({0, .5f, 0}, {1, .84f, .9f}, Glass);
        for (int i = -4; i <= 4; i++)
            link.box({i * .12f, .5f, 0}, {.012f, 1, 1}, Brass);
        using R = Rapture;
        bool assetsOnly = scene.value("assetsOnly", false);
        for (int i = 0; !assetsOnly && i < R::PLACES; i++) {
            auto n = R::Name(i);
            P p = R::at(n == R::PERSEPHONE ? R::FONTAINE_FUTURISTICS : n);
            places[R::PLACE[i].name] = {p.x, n == R::PERSEPHONE ? -150.f : 0.f, p.y};
        }
        auto unplaced = places;
        for (auto &a : scene.value("assets", J::array())) {
            V s = vec(a.at("size"));
            require(min(s.x, min(s.y, s.z)) > 0, "asset size must be positive");
            bool replace = a.value("replace", false);
            string id = a.at("id");
            if (replace)
                require(unplaced.erase(id) == 1, "replacement must name an existing landmark");
            require(!id.empty() && id.rfind("tower-", 0) != 0 && id.rfind("span-", 0) != 0 &&
                        (replace || !places.count(id)),
                    "duplicate asset or place");
            V p = replace && !a.contains("position") ? places.at(id) : vec(a.at("position"));
            places[id] = p;
            auto file = [&](string key) {
                if (!a.contains(key))
                    return string{};
                auto path = root / a.at(key).get<string>();
                require(path.extension() == ".obj", "expected .obj asset");
                return path.lexically_normal().string();
            };
            require(a.contains("file"), "missing asset file");
            float yaw = a.value("yaw", 0.f) * PI / 180;
            require(std::isfinite(yaw), "bad yaw");
            add({id, p, s, 0, file("file"), file("medium"), file("low"), yaw});
        }
        if (assetsOnly) return;
        for (int i = 0; i < R::PLACES; i++) {
            string id = R::PLACE[i].name;
            if (!unplaced.count(id))
                continue;
            V p = places.at(id);
            add({id,
                 p,
                 i == R::PERSEPHONE ? V{64, 92, 64} : V{53, 155 + 100 * rnd(i + 39), 53},
                 i % 6,
                 {}});
        }
        // Reserve sight lines around named buildings and local replacements.
        uint32_t seed = scene.value("seed", 42u);
        std::map<std::pair<int, int>, V> grid;
        for (int z = -41; z <= 0; z++)
            for (int x = -21; x <= 19; x++) {
                uint32_t k = seed + uint32_t((z + 41) * 41 + x + 21) * 13;
                V p{x * 64 + 20 * rnd(k) - 10, 0, z * 64 + 20 * rnd(k + 1) - 10};
                if (rnd(k + 2) < .17f || R::crevice({p.x, p.z}) < 85)
                    continue;
                bool skip = false;
                for (auto &[name, q] : places)
                    if (length(p - q) < 70)
                        skip = true;
                for (const auto &o : objects) {
                    if (o.asset.empty())
                        break;
                    if (o.bounds().distance(p) < 34)
                        skip = true;
                }
                if (skip)
                    continue;
                float w = 22 + 24 * rnd(k + 3), h = 32 + 184 * sq(rnd(k + 4));
                add({"tower-" + std::to_string(k), p, {w, h, w}, int(k % 6), {}});
                grid[{x, z}] = p;
                auto prev = grid.find({x - 1, z});
                if (prev != grid.end() && rnd(k + 5) < .45f && abs(prev->second.z - p.z) < 9) {
                    V mid = (prev->second + p) * .5f;
                    add({"span-" + std::to_string(k),
                         mid + V{0, 21, 0},
                         {p.x - prev->second.x, 7, 7},
                         6,
                         {}});
                }
            }
        // One merged three-mass skyline per distant cell. Keep authored meshes independent.
        for (auto &[key, c] : cells) {
            for (int band = 0; band < 3; band++) {
                Bounds b;
                bool any = false;
                for (int i : c.items) {
                    auto &o = objects[i];
                    if (!o.asset.empty() || o.style == 6 ||
                        int((o.base.x - key.first * 256) * 3 / 256) != band)
                        continue;
                    auto extent = o.bounds();
                    b.add(extent.lo);
                    b.add(extent.hi);
                    any = true;
                }
                if (any)
                    c.proxy.box(b.center(), b.size() * V{.84f, 1, .78f}, Glass);
            }
        }
        // A coarse seafloor with a break along the eastern trench.
        for (int z = -48; z <= 8; z++)
            for (int x = -27; x <= 27; x++) {
                P p{x * 64.f, z * 64.f};
                float y = 1.5f * rnd(terrain.points.size()) - 320 * ss(112, 38, R::crevice(p));
                int i = terrain.points.size();
                terrain.points.push_back({p.x, y, p.y});
                if (z > -48 && x > -27) {
                    terrain.faces.push_back({i, i - 1, i - 56, Rock});
                    terrain.faces.push_back({i, i - 56, i - 55, Rock});
                }
            }
    }
};
// One outstanding read per mesh, four concurrent reads at most.
// Only the render thread touches the cache. Futures own all worker data.
struct Stream {
    std::map<string, std::future<Mesh>> jobs;
    std::map<string, Mesh> ready;
    void update(const vector<string> &wanted, bool wait) {
        for (auto it = ready.begin(); it != ready.end();)
            if (std::find(wanted.begin(), wanted.end(), it->first) == wanted.end())
                it = ready.erase(it);
            else
                ++it;
        do {
            for (auto &path : wanted)
                if (!ready.count(path) && !jobs.count(path) && jobs.size() < 4)
                    jobs.emplace(path, std::async(std::launch::async, loadObj, path));
            for (auto it = jobs.begin(); it != jobs.end();) {
                if (wait || it->second.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
                    auto task = std::move(it->second);
                    auto name = it->first;
                    it = jobs.erase(it);
                    auto m = task.get();
                    if (std::find(wanted.begin(), wanted.end(), name) != wanted.end())
                        ready.emplace(name, std::move(m));
                } else
                    ++it;
            }
        } while (wait && ready.size() < wanted.size());
    }
};
} // namespace city
