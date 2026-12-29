// File, shader and coordinate contracts only. This test never creates a GPU device.
#include "gpu/fragment_layout.hpp"
#include "gpu/lighting.hpp"
#include <string_view>

using namespace ik;
using namespace ik::gpu;
namespace fs = std::filesystem;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void format(const fs::path &path) {
    local::Volume v{"test", 2, {130, 9.5f, -880}, {.8, .6}, {.5, .25, .625}, 9, 7, 5};
    check(local::read(path, v).empty(), "Missing cache must be optional");
    std::vector<uint8_t> data(v.bytes());
    size_t i = 0;
    for (unsigned f = 0; f < 6; ++f)
        for (unsigned y = 0; y < v.ny; ++y)
            for (unsigned z = 0; z < v.nz; ++z)
                for (unsigned x = 0; x < v.nx; ++x) {
                    check(i == v.index(f, x, y, z), "3D texture slab order");
                    for (auto k : {f, x, y, z})
                        data[i++] = uint8_t(k);
                }
    check(i == data.size(), "Bad texture stride");
    local::write(path, v, data);
    check(local::read(path, v) == data, "Volume round trip");
    for (int k = 0; k < 7; ++k) {
        auto wrong = v;
        switch (k) {
        case 0:
            ++wrong.revision;
            break;
        case 1:
            ++wrong.map;
            break;
        case 2:
            wrong.name = "other";
            break;
        case 3:
            wrong.center.z += .01f;
            break;
        case 4:
            wrong.axis.x = -wrong.axis.x;
            break;
        case 5:
            wrong.pitch.y *= 2;
            break;
        case 6:
            std::swap(wrong.nx, wrong.ny);
            break;
        }
        check(local::read(path, wrong).empty(), "Stale cache accepted");
    }
    const auto size = fs::file_size(path);
    std::ofstream(path, std::ios::binary | std::ios::app).put('x');
    check(local::read(path, v).empty(), "Trailing stream accepted");
    fs::resize_file(path, size);
    {
        std::fstream f(path, std::ios::binary | std::ios::in | std::ios::out);
        f.seekg(size - 1);
        auto last = f.get();
        f.seekp(size - 1);
        f.put(char(last ^ 1));
    }
    check(local::read(path, v).empty(), "Damaged payload accepted");
    fs::resize_file(path, 3);
    check(local::read(path, v).empty(), "Short header accepted");
    fs::remove(path);
}

static void mapping(const local::Volume &v) {
    check(std::abs(glm::length(v.axis) - 1.f) < 1.e-5f, "Non-unit horizontal basis");
    check(v.nx <= 1024 && v.nz <= 1024 && v.ny * 6 <= 1024, "3D texture extent");
    LightField field;
    check(field.origin.w == 0 && field.select(v, v.center), "Local selection");
    const std::string_view name(v.name);
    const bool close = name == "sens" || name == "village" || name == "eginhard" || name == "louvre" || name == "vivienne";
    for (float cinema : {0.f, 1.f}) {
        field.quality = {cinema, cinema, 0.f, 0.f};
        check(field.select(v, v.center) && field.quality.x == cinema && field.quality.y == cinema,
              "Local selection changed the material or shadow mode");
        check(field.quality.z == (close ? 12.f : 32.f) && field.quality.w == (close ? 21.f : 56.f),
              "Unexpected local fade");
        float previous = 1.f;
        for (int i = 0; i <= 100; ++i) {
            float distance = v.reach * float(i) / 100.f;
            const float coverage = 1.f - glm::smoothstep(field.quality.z, field.quality.w, distance);
            check(coverage <= previous && previous - coverage < .04f, "Local fade discontinuity");
            previous = coverage;
        }
        check(previous == 0.f, "Local illumination still visible at cutoff");
    }
    for (unsigned x : {0u, v.nx / 2, v.nx - 1})
        for (unsigned y : {0u, v.ny / 2, v.ny - 1})
            for (unsigned z : {0u, v.nz / 2, v.nz - 1}) {
                auto p = v.point(x, y, z);
                auto q = v.coordinates(p) * F(field.inverseExtent) + .5f;
                check(glm::length(q * v.dimensions() - .5f - F(x, y, z)) < .002f, "Texel centre mismatch");
                for (unsigned face = 0; face < 6; ++face)
                    check(std::abs((q.y + face) * v.ny - .5f - float(y + face * v.ny)) < .002f,
                          "Cross-face filtering");
                // Even with the normal offset the final active fragment
                // must be fully faded before unbinding a volume.
                check(field.select(v, p + F(0, v.reach - .01f, 0)), "Early camera cutoff");
            }
    F limit = v.center + F(0, v.halfSize().y + v.reach, 0);
    check(field.select(v, limit + F(0, .1f, 0)), "Missing margin for normal offset");
    check(!field.select(v, limit + F(0, 1, 0)) && field.origin.w == 0.f, "Late cutoff");
    for (const auto &other : local::volumes) {
        if (&v == &other || v.map != other.map)
            continue;
        // Project both oriented boxes on the centre line. A containing sphere
        // overestimates the transverse reach of long, parallel naves (Brady,
        // Prado). Preserve the full spherical fade and normal bias on each.
        const F d = other.center - v.center;
        const F axis = glm::normalize(d);
        auto radius = [&](const local::Volume &box) {
            F u{box.axis.x, 0.f, box.axis.y}, w{-box.axis.y, 0.f, box.axis.x};
            F projection{glm::dot(axis, u), axis.y, glm::dot(axis, w)};
            return glm::dot(glm::abs(projection), box.halfSize()) + box.reach + box.normalBias();
        };
        check(glm::length(d) > radius(v) + radius(other), "Two local volumes visible at once");
    }
}

// A solid replacement roof can leave the flight corridor open while cutting off all daylight.
// Check sky visibility in the upward lobe near the centre of each nave and under both porches.
static void galleryLight(const local::Volume &volume, const std::vector<uint8_t> &data) {
    auto sky = [&](float x, float z, float y = 9.55f) {
        const F q = glm::round((volume.coordinates({x, y, z}) + volume.halfSize()) / volume.pitch);
        check(glm::all(glm::greaterThanEqual(q, F(0))) && glm::all(glm::lessThan(q, volume.dimensions())),
              "Gallery outside the local light field");
        return int(data.at(volume.index(2, unsigned(q.x), unsigned(q.y), unsigned(q.z)) + 3));
    };
    if (std::string_view(volume.name) == "vero") {
        check(sky(3692.02f, -635.52f, 12.41f) > sky(3681.49f, -641.27f, 12.41f) + 8,
              "Vero-Dodat central skylight blocked");
        return;
    }
    if (std::string_view(volume.name) == "prado") {
        check(sky(4702.79f, -1434.19f, 11.6f) > sky(4686.53f, -1387.32f, 11.6f) + 8,
              "Prado rotunda blocked");
        return;
    }
    if (std::string_view(volume.name) == "caire") {
        check(sky(4376.83f, -1214.47f, 12.7f) > sky(4335.76f, -1215.89f, 13.3f) + 8,
              "Caire skylight or Place du Caire porch blocked");
        return;
    }
    if (std::string_view(volume.name) == "brady") {
        check(sky(4739.57f, -1585.57f) > sky(4703.32f, -1599.96f) + 8,
              "Brady skylight or west porch blocked");
        return;
    }
    if (std::string_view(volume.name) == "vivienne") {
        // Compare both shops and the INHA drum to the neighbouring masonry.
        check(sky(3664.10f, -1067.84f, 11.76f) > sky(3654.21f, -1039.52f, 11.76f) + 8,
              "Vivienne barrel blocked");
        check(sky(3655.53f, -1109.99f, 10.62f) > sky(3630.02f, -1118.85f, 10.58f) + 8,
              "Vivienne west roof blocked");
        check(sky(3671.17f, -1054.72f, 11.93f) > sky(3684.27f, -1049.78f, 12.22f) + 8,
              "Banque roof blocked");
        check(sky(3635.11f, -1070.89f, 11.36f) > sky(3627.14f, -1049.31f, 11.42f) + 8 &&
                  sky(3641.30f, -1087.68f, 11.32f) > sky(3625.21f, -1096.07f, 10.98f) + 8,
              "Colbert gallery or rotunda blocked");
        return;
    }
    if (std::string_view(volume.name) == "boulevards") {
        // At flight height in each nave, compare sky visibility to a
        // point under the neighbouring masonry. Both bends stay covered.
        check(sky(3809.90f, -1542.83f, 12.36f) > sky(3798.64f, -1483.28f, 11.95f) + 8,
              "Panoramas skylight blocked");
        check(sky(3841.59f, -1683.33f, 12.09f) > sky(3831.40f, -1645.58f, 12.32f) + 8,
              "Jouffroy skylight blocked");
        check(sky(3845.86f, -1740.33f, 9.92f) > sky(3851.06f, -1761.75f, 9.49f) + 8,
              "Lower Jouffroy skylight blocked");
        check(sky(3859.51f, -1815.68f, 8.60f) > sky(3855.52f, -1786.96f, 8.95f) + 8,
              "Verdeau skylight blocked");
        return;
    }
    check(sky(4342.76f, -855.96f) > std::max(sky(4316.84f, -863.53f), sky(4416.98f, -835.45f)) + 8,
          "Grand-Cerf skylight blocked");
    check(sky(4461.45f, -821.77f) > std::max(sky(4441.68f, -824.80f), sky(4476.15f, -818.66f)) + 8,
          "Bourg-l'Abbe skylight blocked");
}

static void shader(const fs::path &path, unsigned samplers, unsigned buffers) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    const auto bytes = input.tellg();
    check(input && bytes > 20 && bytes % 4 == 0, "Missing fragment program");
    std::vector<uint32_t> code(size_t(bytes) / 4);
    input.seekg(0);
    check(bool(input.read(reinterpret_cast<char *>(code.data()), bytes)), "SPIR-V read");
    check(fragmentLayout(code, samplers, 2, buffers), "SDL resource mismatch");
    check(!fragmentLayout(code, samplers - 1, 2, buffers + 1), "Wrong storage class accepted");
    check(!fragmentLayout(code, samplers - 1, 2, buffers), "Stale pipeline accepted");
    // Reproduce a collision between the new texture and the lamp buffer.
    unsigned n = 0;
    for (size_t i = 5; i < code.size(); i += n) {
        n = code[i] >> 16;
        check(n && n <= code.size() - i, "Malformed shader instruction");
        if ((code[i] & 65535) == 71 && n == 4 && code[i + 2] == 33 && code[i + 3] == samplers + buffers - 1) {
            --code[i + 3];
            check(!fragmentLayout(code, samplers, 2, buffers), "Overlapping descriptors accepted");
            return;
        }
    }
    throw std::runtime_error("Missing final descriptor");
}

int main(int argc, char **argv) {
    check(argc >= 2, "GPU data directory required");
    fs::path dir(argv[1]);
    format(
        dir.parent_path() /
        ("local-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".test"));
    for (const auto &v : local::volumes) {
        mapping(v);
        if (argc > 2) {
            const auto data = local::read(dir / (std::string(v.name) + ".ikz"), v);
            check(data.size() == v.bytes(), v.name);
            if (std::string_view(v.name) == "galeries" || std::string_view(v.name) == "boulevards" ||
                std::string_view(v.name) == "vivienne" || std::string_view(v.name) == "brady" ||
                std::string_view(v.name) == "caire" || std::string_view(v.name) == "vero" ||
                std::string_view(v.name) == "prado")
                galleryLight(v, data);
        }
    }
    shader(dir / "city.frag.spv", 14, 1);
    shader(dir / "opaque.frag.spv", 14, 1);
    shader(dir / "trim.frag.spv", 8, 0);
    shader(dir / "glazing.frag.spv", 14, 1);
    shader(dir / "reflected.frag.spv", 14, 1);
    shader(dir / "alpine.frag.spv", 6, 0);
    shader(dir / "actor.frag.spv", 6, 0);
}
