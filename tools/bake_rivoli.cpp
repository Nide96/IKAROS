// Offline conversion of Poly Haven 1k scans and local shop art. All slices
// and their mip maps are baked once on CPU, never while flying.
#include "gpu/rivoli_materials.hpp"
#include "rivoli_shops.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <turbojpeg.h>
#include <vector>

using namespace ik::gpu::rivoli;
namespace {
std::vector<uint8_t> scan(const std::string &name) {
    std::ifstream in("tools/materials/rivoli/" + name + "_1k.jpg", std::ios::binary);
    std::vector<uint8_t> packed(std::istreambuf_iterator<char>(in), {});
    if (packed.empty())
        throw std::runtime_error("Missing material " + name);
    std::vector<uint8_t> image(side * side * 3);
    int w{}, h{}, sampling{};
    auto decoder = tjInitDecompress();
    bool ok = decoder && tjDecompressHeader2(decoder, packed.data(), packed.size(), &w, &h, &sampling) == 0 &&
              w == int(side) && h == int(side) &&
              tjDecompress2(decoder, packed.data(), packed.size(), image.data(), side, 0, side, TJPF_RGB,
                            TJFLAG_ACCURATEDCT) == 0;
    if (decoder)
        tjDestroy(decoder);
    if (!ok)
        throw std::runtime_error("Invalid material " + name);
    return image;
}
uint8_t channel(float v) {
    return uint8_t(std::clamp(std::lround(v), 0l, 255l));
}

void finish(uint8_t *dest, unsigned layer) {
    struct Grade {
        const char *name;
        float diffuse, contrast, zero, slope, rough;
    };
    // These JPGs have different mean luminances and normal encodings.
    // Re-centre each scan before applying the gallery's local tint.
    constexpr Grade grade[] = {{"concrete_floor", 137.3f, 2.1f, 127.6f, 2.4f, -39.f},
                               {"oak_veneer_01", 130.7f, 3.58f, 127.4f, 4.7f, -22.f},
                               {"sandstone_blocks_05", 157.8f, .96f, 156.93f, .74f, -16.f}};
    const auto &g = grade[layer];
    auto color = scan(std::string(g.name) + "_diff"), normal = scan(std::string(g.name) + "_nor_gl"),
         rough = scan(std::string(g.name) + "_rough");
    for (unsigned i = 0; i < side * side; ++i) {
        auto j = 3 * i;
        float luma = .22f * color[j] + .67f * color[j + 1] + .11f * color[j + 2];
        dest[4 * i] = channel(128.f + (luma - g.diffuse) * g.contrast);
        dest[4 * i + 1] = channel(128.f + (normal[j] - g.zero) * g.slope);
        dest[4 * i + 2] = channel(128.f - (normal[j + 1] - g.zero) * g.slope);
        dest[4 * i + 3] = channel(rough[j] + g.rough);
    }
}

void filter(uint8_t *base, bool surface) {
    for (unsigned level = 1; level < levels; level++) {
        unsigned w = side >> level;
        auto src = base + offset(level - 1);
        auto dst = base + offset(level);
        for (unsigned j = 0; j < w; j++)
            for (unsigned i = 0; i < w; i++) {
                const uint8_t *a = src + 4 * (4 * j * w + 2 * i);
                const uint8_t *b = a + 8 * w;
                for (int c = 0; c < 4; c++)
                    dst[c] = uint8_t((a[c] + a[4 + c] + b[c] + b[4 + c] + 2) / 4);
                if (surface) {
                    // Filter the mean slope and move unresolved variance into
                    // the specular lobe instead of making distant pores glitter.
                    float variance = 0;
                    for (auto p : {a, a + 4, b, b + 4}) {
                        for (int c : {1, 2}) {
                            float error = p[c] - float(dst[c]);
                            variance += error * error;
                        }
                    }
                    dst[3] = channel(std::sqrt(float(dst[3]) * dst[3] + .16f * variance));
                }
                dst += 4;
            }
    }
}
} // namespace
int main(int argc, char **argv) try {
    if (argc != 2)
        return 2;
    std::vector<uint8_t> image(size);
    GalleryArt art;
    for (unsigned layer = 0; layer < layers; ++layer) {
        uint8_t *slice = image.data() + stride * layer;
        if (layer < materials)
            finish(slice, layer);
        else
            art.paint(slice, layer - materials);
        filter(slice, layer < materials);
    }
    auto h = header(image);
    std::ofstream out;
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.open(argv[1], std::ios::binary);
    out.write(reinterpret_cast<const char *>(h.data()), sizeof h);
    out.write(reinterpret_cast<const char *>(image.data()), image.size());
    out.close();
    std::cout << "Rivoli • IKM1 • " << layers << " × " << side << " • " << size << " bytes\n";
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
