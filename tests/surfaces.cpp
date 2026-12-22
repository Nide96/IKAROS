#include "perth_materials.hpp"
#include <iostream>

using namespace ik;
int main() {
    SurfaceMaps materials;
    for (int layer = 0; layer < materials.layers; ++layer) {
        auto src = materials.data.data() + layer * materials.pixels * 4;
        auto normal = src + materials.layers * materials.pixels * 4;
        unsigned smoothest = 255, roughest = 0, cavities = 0;
        unsigned low = 255, high = 0, relief = 0;
        for (int i = 0; i < materials.pixels; ++i) {
            unsigned roughness = normal[4 * i + 2], cavity = normal[4 * i + 3];
            if (roughness < 64 || roughness > 250 || cavity < 145)
                throw std::runtime_error("Matière PBR hors limites");
            smoothest = std::min(smoothest, roughness);
            roughest = std::max(roughest, roughness);
            cavities += cavity < 250;
            unsigned luma = src[4 * i + 3];
            low = std::min(low, luma);
            high = std::max(high, luma);
            relief += std::abs(int(normal[4 * i]) - 128) + std::abs(int(normal[4 * i + 1]) - 128);
        }
        if (roughest - smoothest < 12 || cavities < materials.pixels / 100)
            throw std::runtime_error("Rugosité ou occlusion uniforme");
        if (high - low < 54 || relief < 2 * materials.pixels)
            throw std::runtime_error("Matière sans relief ou vide");
    }
    StreetMap streets;
    streets.open();
    TileMargin<8> margin;
    margin.center(8, 15);
    if (margin.ring.size() != 36 || margin.find(8, 15))
        throw std::runtime_error("Marge de préchargement");
    for (int i = 0; i < 36; ++i)
        if (!margin.prepareOne(streets))
            throw std::runtime_error("Préchargement interrompu");
    if (margin.prepareOne(streets))
        throw std::runtime_error("Relecture inutile");
    for (const auto &t : margin.ring)
        if (std::memcmp(margin.find(t.x, t.z), streets.read(t.x, t.z), streets.bytes))
            throw std::runtime_error("Dalle mise en cache incorrecte");
    margin.center(0, 31);
    while (margin.prepareOne(streets)) {
    }
    if (margin.find(3, 10) || margin.ring.size() > 36)
        throw std::runtime_error("Cache hors limites");
    size_t roads = 0, marked = 0;
    for (int z = 0; z < streets.pitch; z++)
        for (int x = 0; x < streets.pitch; x++) {
            const auto pixels = streets.read(x, z);
            for (int i = 0; i < streets.bytes; i += 4) {
                roads += pixels[i] > 64;
                marked += pixels[i + 3] > 160;
            }
        }
    auto sample = [&](float x, float z) {
        int col = int((x / 15600.f + .5f) * 8192);
        int row = int((z / 15600.f + .5f) * 8192);
        auto p = streets.read(col / 256, row / 256);
        return p + 4 * ((row % 256) * 256 + col % 256);
    };
    if (roads < 4000000 || marked < 2000000 || marked > roads)
        throw std::runtime_error("Couverture routière incohérente");
    if (sample(872, -455)[0] < 88 || sample(862, -456)[3] < 160)
        throw std::runtime_error("Chaussée absente sous le trafic");
    if (sample(120, -62)[0] > 45 || sample(47, -46)[0] > 45)
        throw std::runtime_error("Bitume sur la pelouse ou au ponton");
    if (sample(3.6f, -130.3f)[2] < 150 || sample(-3812.3f, 2632.2f)[1] < 150)
        throw std::runtime_error("Contacts absents au pied des arbres ou des façades");
    std::cout << "8 matières, 1024 blocs routiers, " << roads << " points de chaussée, " << marked
              << " points avec axe identifié\n";
}
