#include "perth_materials.hpp"
#include <iostream>

using namespace ik;
static void check(bool result, const char *why) {
    if (!result)
        throw std::runtime_error(why);
}
int main() {
    // Read the same Paris tiles the rolling GPU/GL atlas receives. No graphics device.
    StreetMap map;
    map.open("assets/paris/streets.iks");
    unsigned changed = 0, samples = 0;
    for (int col = 23; col <= 26; ++col)
        for (int row = 11; row <= 15; ++row) {
            std::vector<uint8_t> data(map.bytes, 200);
            paris_streets::junctions(col, row, data.data());
            auto copy = data;
            paris_streets::junctions(col, row, copy.data());
            check(copy == data, "Paving must be idempotent");
            auto raw = map.read(col, row);
            for (int i = 0; i < 65536; ++i) {
                const int x = (col - 8) * 256 + i % 256, z = (row - 16) * 256 + i / 256;
                const auto p = data.data() + 4 * i;
                if (p[0] == 200)
                    continue;
                check(p[1] == 128 && p[2] == 128 && p[3] == 0 && p[0] >= 43, "Unexpected road paint");
                check(std::equal(p, p + 4, raw + 4 * i), "Corrected channel missing from atlas");
                ++changed;
                check((z >= -872 && z < -860 && x >= 4305 && x < 4315) ||
                          (z >= -839 && z < -820 && x >= 4420 && x < 4440) ||
                          (z >= -821 && z < -807 && x >= 4480 && x < 4494) ||
                          (z >= -546 && z < -527 && x >= 4409 && x < 4439),
                      "Changed unrelated street");
            }
        }
    auto sample = [&](int x, int z, bool road) {
        const auto tile = map.read(x / 256 + 8, (z + 4096) / 256);
        const auto px = tile + 4 * ((z & 255) * 256 + (x & 255));
        check((road ? px[0] > 64 : px[0] < 64) && !px[3], "Missing lane or residual spur");
        ++samples;
    };
    for (int x = 4308; x <= 4311; ++x)
        sample(x, -866, false);
    for (int x = 4424; x <= 4426; ++x)
        sample(x, -833, false);
    for (int x = 4433; x <= 4435; ++x)
        sample(x, -826, false);
    for (int x = 4483; x <= 4487; ++x)
        sample(x, -815, false);
    for (int z = -834; z <= -825; ++z)
        sample(4430, z, true);
    for (int z = -816; z <= -813; ++z)
        sample(4489, z, true);
    for (int x = 4413; x <= 4433; ++x)
        sample(x, int(std::floor(-535.3 + .36 * (x + .5 - 4424.6))), x >= 4417 && x <= 4428);
    std::cout << changed << " paving texels in 20 tiles, " << samples << " portal and road samples\n";
}
