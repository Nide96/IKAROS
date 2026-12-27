// CPU-only. Check scheduling, the resident collision index and decoded
// scenery without opening a display or holding two large maps at once.
#include "perth.hpp"

using namespace ik;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void tasks() {
    using namespace ik::map_startup;
    check(lanes(0) == 1 && lanes(1) == 1 && lanes(4) == 4 && lanes(64) == 6, "Worker budget");
    const auto caller = std::this_thread::get_id();
    Task serial(false, [&] { check(caller == std::this_thread::get_id(), "Unexpected worker"); });
    serial.wait();
    for (bool parallel : {false, true}) {
        int calls = 0;
        try {
            Task bad(parallel, [&] {
                ++calls;
                throw std::system_error(std::make_error_code(std::errc::resource_unavailable_try_again));
            });
            bad.wait();
            check(false, "Worker failure swallowed");
        } catch (const std::system_error &error) {
            check(error.code() == std::errc::resource_unavailable_try_again && calls == 1,
                  "Worker failure must not rerun decoder");
        }
    }
    bool complete = false;
    try {
        Task reader(true, [&] { complete = true; });
        throw std::runtime_error("Other archive invalid");
    } catch (const std::runtime_error &) {
        check(complete, "Reader not joined during stack unwinding");
    }
}

static void indexSplits() {
    CollisionMesh mesh;
    // Cover partial and full last levels and both sides of the parallel threshold.
    for (unsigned count : {0, 1, 12, 13, 24, 25, 26, 47, 48, 49, 65'535, 65'536, 65'537, 131'073, 3}) {
        mesh.vertices.clear();
        for (unsigned i = 0; i < count; ++i) {
            QuayVertex v{};
            v.id = 5;
            v.n[1] = 127;
            v.p = F(i, 1 + i % 17, 0);
            mesh.vertices.push_back(v);
            v.p.x += 1;
            mesh.vertices.push_back(v);
            v.p.x -= 1;
            v.p.z += 1;
            mesh.vertices.push_back(v);
        }
        mesh.buildIndex({}, 6);
        CollisionMesh::Neighborhood cache;
        // Share the leaf list between a short ground probe and the hull.
        // Alternate continuous motion, a jump, and an empty part of the block.
        for (double x : {12.14, 12.22, 12.32, 87.18, 87.27, -3., 12.08}) {
            const V p(x, 1.04 + int(x) % 17, .25), radius(.21, .06, .21);
            const Bounds box{F(p - radius), F(p + radius)};
            double a = p.y - .35, b = a;
            Surface floor, cached, impact, other;
            mesh.lower(p, a, floor);
            mesh.lower(p, b, cached, &cache);
            auto same = [](const Surface &s, const Surface &t) {
                return s.kind == t.kind && s.point == t.point && s.normal == t.normal;
            };
            check(a == b && same(floor, cached), "Cached ground probe changed the support");
            bool hit = mesh.hit(box, p, 1. / radius, nullptr, &impact);
            bool otherHit = mesh.hit(box, p, 1. / radius, nullptr, &other, &cache);
            check(hit == otherHit && same(impact, other), "Cached hull probe changed the impact");
        }
        // The small final iteration also verifies that rebuilding discards
        // the old root and the previous right subtree.
        for (unsigned i = 0; i <= count; ++i) {
            Surface hit;
            double bottom = 0.;
            mesh.lower({i + .25, 30., .25}, bottom, hit);
            if (i == count)
                check(!hit, "Outside last triangle");
            else
                check(hit.kind == Site::Terrain && bottom == 1 + i % 17, "Triangle lost during split");
        }
    }
}

static uLong digest(const auto &data) {
    return crc32(0, reinterpret_cast<const Bytef *>(data.data()), data.size() * sizeof(data.front()));
}

static auto snapshot(const char *file, unsigned workers) {
    const Perth city(file, workers);
    std::array<uLong, 6> hash{digest(city.vertices), digest(city.sky), digest(city.atlas),
                              digest(city.metro.atlas)};
    auto add = [](uLong &sum, const auto &v) {
        sum = crc32(sum, reinterpret_cast<const Bytef *>(&v), sizeof(v));
    };
    unsigned hits = 0;
    for (const auto &cell : city.cells) {
        // Exclude layout padding from the comparison.
        add(hash[4], cell.lo);
        add(hash[4], cell.hi);
        add(hash[4], cell.first);
        add(hash[4], cell.proxy);
        add(hash[4], cell.levels);
        add(hash[4], cell.surface);
        if (!cell.levels.back())
            continue;
        const auto *v = city.vertices.data() + cell.first;
        V p = (V(v->p) + V(v[1].p) + V(v[2].p)) / 3.;
        p.y = cell.hi.y + 1.;
        Surface hit;
        double bottom = -1000.;
        city.lower(p, bottom, hit);
        hits += bool(hit);
        add(hash[5], hit.kind);
        add(hash[5], hit.point);
        add(hash[5], hit.normal);
    }
    check(hits > 0, "Empty collision index");
    return hash;
}

int main() {
    tasks();
    indexSplits();
    for (const char *file : {"assets/paris/seine.ikp", "assets/perth/quay.ikp"}) {
        const auto serial = snapshot(file, 1);
        check(serial == snapshot(file, 6), "Parallel decoding changed the scenery or contacts");
    }
}
