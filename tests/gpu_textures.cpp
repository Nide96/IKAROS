#include "gpu/textures.hpp"

using namespace ik;

static void check(bool result, const char *message) {
    if (!result)
        throw std::runtime_error(message);
}

// Verify the byte ranges and the toroidal addressing in world metres without
// a GPU. Each entry stores the signature of one uploaded base-level tile.
static void inspect(bool paris) {
    gpu::CityImages images(paris);
    int bindings = 0;
    images.init([&](int b, int w, int h, int layers, const uint8_t *rgba) {
        check(b == ++bindings && w == h, "City texture binding");
        check((layers > 1) == (b >= 4), "City texture dimension");
        check((rgba == nullptr) == (b == 3 || (b == 2 && paris)), "Rolling atlas reservation");
        if (b == 4) {
            check(layers == 19, "Unexpected tree texture layers");
            for (int i = 16; i < layers; ++i) {
                unsigned leaves = 0, twigs = 0, frost = 0;
                for (int j = 0; j < w * h; ++j) {
                    auto q = rgba + 4 * (i * w * h + j);
                    check(q[0] <= q[3] && q[2] <= q[1], "Non-premultiplied spray");
                    if (j % w == 0 || j % w == w - 1 || j >= w * (h - 1))
                        check(!q[3] && !q[1], "Foliage clipped on atlas border");
                    leaves += q[3];
                    twigs += q[1];
                    frost += q[2];
                }
                unsigned total = 255 * w * h;
                check(leaves > total / 3 && leaves < total / 2 && twigs > total / 20 && twigs < total / 8 &&
                          frost > twigs / 8,
                      "Missing seasonal texture detail");
            }
        }
        if (b == 5 && paris)
            check(w == FacadeArchive::side, "Rivoli side");
        if (b == 5 && paris && w == FacadeArchive::side) {
            FacadeArchive walls;
            FacadeArchive cite("assets/paris/cite.ikf");
            FacadeArchive coeur("assets/paris/coeur.ikf");
            FacadeArchive beaubourg("assets/paris/beaubourg.ikf");
            FacadeArchive halles("assets/paris/halles.ikf");
            FacadeArchive arc("assets/paris/arc.ikf");
            check(w == walls.side && arc.count == 13 && halles.count == 4 && beaubourg.count == 4 &&
                      coeur.count == 4 && cite.count == 4 &&
                      layers == int(walls.count + cite.count + coeur.count + beaubourg.count + halles.count + arc.count),
                  "Paris dimensions");
            for (int i = 0; i < layers; ++i) {
                auto source = walls.next < walls.count           ? walls.read()
                              : cite.next < cite.count           ? cite.read()
                              : coeur.next < coeur.count         ? coeur.read()
                              : beaubourg.next < beaubourg.count ? beaubourg.read()
                              : halles.next < halles.count       ? halles.read()
                                                                 : arc.read();
                size_t sample = size_t(w) * (w / 2) + 71;
                auto pixel = rgba + 4 * (size_t(i) * w * h + sample);
                check(!std::memcmp(pixel, source + 3 * sample, 3) && pixel[3] == 255, "Paris RGBA");
            }
            check(coeur.file.peek() == EOF && beaubourg.file.peek() == EOF && halles.file.peek() == EOF &&
                      arc.file.peek() == EOF,
                  "Paris elevation trailing data");
        }
        if (b == 6 && paris)
            check(w == MonumentAtlas::side && layers == MonumentAtlas::layers, "Landmark layers");
    });
    check(bindings == 6, "Missing texture");

    StreetMap street;
    street.open(paris ? "assets/paris/streets.iks" : "assets/perth/streets.iks");
    AerialMap air;
    if (paris)
        air.open("assets/paris/ortho.ikt");
    std::array<uint32_t, 64> streets{}, photos{};
    int changes = 0;
    auto upload = [&](int b, int x, int y, int w, int h, const uint8_t *pixels) {
        int count = b == 2 || !paris ? 4 : 8;
        check((b == 3 || (paris && b == 2)) && pixels && w == h && w == (b == 2 ? 512 : 256), "Tile data");
        check(x >= 0 && y >= 0 && x % w == 0 && y % h == 0 && x < count * w && y < count * h, "Tile range");
        auto &slots = b == 2 ? photos : streets;
        slots[(y / h) * count + x / w] = crc32(0, pixels, w * h * 4);
        ++changes;
    };
    auto move = [&](F eye, int expected) {
        changes = 0;
        images.stream(eye, upload);
        check(changes == expected, "Redundant or missing tile");
        // Compare the central road mask directly with its source. Verify the
        // four crossed directions before and after the cache preloads tiles.
        float pitch = paris ? 256.f : street.metres;
        int n = paris ? 8 : 4;
        int x = int(std::floor(eye.x / pitch)), z = int(std::floor(eye.z / pitch));
        int i = x + (paris ? 8 : 16), j = z + 16;
        const auto *pixels = street.read(i, j);
        check(streets[(z & (n - 1)) * n + (x & (n - 1))] == crc32(0, pixels, street.bytes),
              "Street mask location");
        if (paris) {
            std::vector<uint8_t> rgb(4 * air.side * air.side, 255);
            auto src = air.read(i, j);
            for (int k = 0; k < air.side * air.side; ++k)
                std::memcpy(rgb.data() + 4 * k, src + 3 * k, 3);
            check(photos[(z & 3) * 4 + (x & 3)] == crc32(0, rgb.data(), rgb.size()), "Ortho tile location");
        }
    };
    int full = paris ? 80 : 16, strip = paris ? 12 : 4;
    move(F(0), full);
    changes = 0;
    for (int k = 0; k < 60; ++k)
        images.stream(F(0), upload);
    check(changes == 0, "Unchanged view");
    move({300, 0, 0}, strip);
    move({-300, 0, 0}, 2 * strip);
    move({-300, 0, 300}, strip);
    move({-300, 0, -300}, 2 * strip);
    move({2843, 8.5, -879}, full);
}
// Emulate the reserve and the two GPU atlases using checksums. Compare every
// destination slot against the CPU path, including the far side of the torus.
static void staged(bool paris) {
    gpu::CityImages cpu(paris), gpuCache(paris);
    using Atlas = std::array<std::array<uint32_t, 64>, 2>;
    Atlas expected{}, actual{}, reserve{};
    std::array<std::array<bool, 64>, 2> ready{};
    int direct = 0, copies = 0, warmed = 0;
    auto place = [&](Atlas &atlas, int b, int x, int z, int side, uint32_t crc) {
        int width = b == 2 || !paris ? 4 : 8;
        check(b == 3 || (b == 2 && paris), "Wrong atlas");
        check(side == (b == 2 ? AerialMap::side : StreetMap::side), "Wrong tile size");
        check(x >= 0 && z >= 0 && x % side == 0 && z % side == 0 && x < width * side && z < width * side,
              "Incorrect tile destination");
        atlas[b - 2][(z / side) * width + x / side] = crc;
    };
    auto cold = [&](int b, int x, int z, int w, int h, const uint8_t *rgba) {
        place(expected, b, x, z, w, crc32(0, rgba, w * h * 4));
    };
    auto emit = [&](int b, int x, int z, int w, int h, const uint8_t *rgba) {
        place(actual, b, x, z, w, crc32(0, rgba, w * h * 4));
        ++direct;
    };
    auto validate = [&](int b, int layer, int side) {
        check((paris && b == 2) || b == 3, "Unexpected reserve");
        check(side == (b == 2 ? AerialMap::side : StreetMap::side), "Incorrect reserve dimensions");
        check(layer >= 0 && layer < (b == 2  ? TileMargin<4>::capacity
                                     : paris ? TileMargin<8>::capacity
                                             : TileMargin<4, 2>::capacity),
              "Reserve layer overflow");
    };
    auto stage = [&](int b, int layer, int side, const uint8_t *rgba) {
        validate(b, layer, side);
        check(rgba && ++warmed == 1, "Multiple tiles staged per frame");
        reserve[b - 2][layer] = crc32(0, rgba, side * side * 4);
        ready[b - 2][layer] = true;
    };
    auto reuse = [&](int b, int layer, int x, int z, int side) {
        validate(b, layer, side);
        check(ready[b - 2][layer], "Read from uninitialized reserve");
        place(actual, b, x, z, side, reserve[b - 2][layer]);
        ++copies;
    };
    auto frame = [&](F eye, int uploads, int reused, F velocity = F(0), std::optional<F> cut = std::nullopt) {
        direct = copies = warmed = 0;
        cpu.stream(eye, cold);
        gpuCache.stream(eye, emit, stage, reuse, velocity, cut);
        check(direct == uploads && copies == reused, "Unexpected uploads or GPU copies");
        check(expected == actual, "Staged atlas differs from CPU reference");
        if (uploads || reused)
            check(!warmed, "Staging on a crossing frame");
        return warmed;
    };
    // Give the reserve exactly enough frames for the next strip. A blind
    // fill around the entire border would miss most of the new column.
    const int full = paris ? 80 : 16, strip = paris ? 12 : 4;
    F edge(paris ? 100.f : 210.f, 0, 0);
    frame(edge, full, 0);
    for (int i = 0; i < strip; ++i)
        check(frame(edge, 0, 0, F(20, 0, 0)), "Missing predicted strip");
    F crossed(300, 0, 0);
    frame(crossed, 0, strip);

    // From a stationary camera, request a three-column diagonal cut
    // outside the normal Paris halo, or the two-row jump in Perth.
    F landing = paris ? F(1068, 0, 256) : F(300, 0, -747);
    int needed = paris ? 13 + 29 : 8;
    for (int i = 0; i < needed; ++i)
        check(frame(crossed, 0, 0, F(0), landing), "Incomplete cut prefetch");
    frame(landing, 0, needed);
    frame({3150, 0, 3200}, full, 0);
    ready = {};
    frame(F(0), full, 0);
    if (!paris) {
        constexpr int count = TileMargin<4, 2>::capacity;
        for (int i = 0; i < count; ++i)
            check(frame(F(0), 0, 0) == 1, "Missing Perth prefetch");
        check(!frame(F(0), 0, 0), "Duplicate Perth prefetch");
        check(std::count(ready[1].begin(), ready[1].end(), true) == count, "Layer alias in Perth");
        frame({102, 22, -747}, 0, 8);
        frame(F(0), 8, 0); // reverse before any new uploads
        for (int i = 0; i < count; ++i)
            frame(F(0), 0, 0);
        frame({-900, 0, 900}, 0, 12);
        frame({3150, 0, 3200}, 16, 0);
        return;
    }
    constexpr int total = TileMargin<4>::capacity + TileMargin<8>::capacity;
    for (int i = 0; i < total; ++i)
        check(frame(F(0), 0, 0) == 1, "Incomplete prefetch");
    check(!frame(F(0), 0, 0), "Repeated prefetch");
    check(std::count(ready[0].begin(), ready[0].end(), true) == TileMargin<4>::capacity &&
              std::count(ready[1].begin(), ready[1].end(), true) == TileMargin<8>::capacity,
          "Duplicate reserve layer assigned");
    frame({256, 0, 0}, 0, 12);
    frame(F(0), 12, 0); // Immediately reverse, before warming the new margin.
    for (int i = 0; i < total; ++i)
        frame(F(0), 0, 0);
    frame({-256, 0, 256}, 0, 22);  // Diagonal includes the shared corner once.
    frame({3072, 0, -768}, 80, 0); // Teleport clears both old rings.
    for (int i = 0; i < TileMargin<4>::capacity; ++i)
        frame({3072, 0, -768}, 0, 0);
    frame({3072, 0, -1024}, 8, 4); // Only the photo margin was ready.
    frame({-2048, 0, -4096}, 80, 0);
    for (int i = 0; i < total; ++i)
        frame({-2048, 0, -4096}, 0, 0);
    frame({-2304, 0, -4096}, 12, 0); // Outside the survey, use clamped archive data.
}

int main() {
    inspect(true);
    inspect(false);
    staged(true);
    staged(false);
}
