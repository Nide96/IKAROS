// CPU only. Check both the 96 inspection poses and the 180 timed positions.
#include "gpu/city.hpp"
#include "menu/street_plan.hpp"
#include "ponts_test.hpp"
#include <iostream>

using namespace ik;
int main(int argc, char **argv) {
    if (argc > 1) {
        for (int i = 1; i < argc; ++i) {
            auto s = LaunchSettings::load(argv[i]).forFlight();
            if (s.cinemaScale() != 110 || !s.fullscreen || s.map || s.activity || s.mode || !s.streetLaunch())
                throw std::runtime_error("Incorrect pilot launch profile");
            if (!street_launch::inspect(s.streetId, menu::StreetPlan::saved(s)).ok)
                throw std::runtime_error("Unsafe street launch");
            std::cout << nav::places().at(s.streetId).name << " OK\n";
        }
        return 0;
    }
    const auto &map = perthMap(true);
    for (auto &view : ponts::parisVisuel)
        for (int samples : {96, 180})
            for (int i = 0; i < samples; ++i) {
                auto p = ponts::sample(view, i, samples).pose.p;
                const F half(.198f);
                if (map.hit({F(p)-half,F(p)+half},p,V(1/.197),nullptr) ||
                    map.metro.hit({F(p)-half,F(p)+half},p,V(1/.197),nullptr))
                    throw std::runtime_error(std::string("Blocked view ") + view.label);
            }
    // Require the corrected payloads, not just the absence of a conflict.
    // Dropping a whole shop or flower pot also fails the test.
    struct Fixed { unsigned block, count, checksum; };
    for (const auto &fix : std::initializer_list<Fixed>{
             {54348, 1636, 0xf6389e01}, {54352, 2998, 0x3903cb2a}, {54356, 1610, 0x37d2d2fe},
             {54364, 2890, 0xb0f6c40e}, {54375, 1404, 0x4d6b2ed8}, {54379, 1618, 0xee1a2b84},
             {54383, 4106, 0x362a09ae}, {54397, 6000, 0x46287df8}, {54398, 2724, 0x39d41354}}) {
        const auto v = map.metro.load(fix.block);
        if (v.size() != 3 * fix.count ||
            crc32(0, reinterpret_cast<const Bytef *>(v.data()), v.size() * sizeof(v[0])) != fix.checksum)
            throw std::runtime_error("Unexpected storefront or leaf mesh " + std::to_string(fix.block));
    }
    constexpr unsigned pilot = 50, seriesWalls = ik::parisLiveStreetFronts, trimBlocks = pilot + 2 * seriesWalls;
    if (map.metro.blocks.size() < trimBlocks + 2)
        throw std::runtime_error("Missing trim archive");
    const auto end = map.metro.blocks.size() - 1; // Iena aprons follow the trim archive.
    const auto start = end - trimBlocks;
    std::array<bool, trimBlocks> seen{};
    unsigned trimCount = 0, specialized = 0, triangles = 0;
    for (auto &page : gpu::city::layout(map.metro)) {
        if (!page.detail)
            continue;
        std::vector<QuayVertex> data;
        page.decode(map.metro,data);
        for (auto &part : page.parts) {
            if (part.trim != (part.block >= start && part.block < end))
                throw std::runtime_error("Mismatched facade in depth pass " + std::to_string(part.block));
            if (part.trim) {
                const auto row = part.block - start;
                const auto &block = map.metro.blocks[part.block];
                if (seen[row] || !part.castsShadow || !part.vertices.count ||
                    part.vertices.count != 3 * block.count || page.detail != block.detail ||
                    (row >= pilot && (part.haussmann || page.detail != (row % 2 ? 58u : 132u))))
                    throw std::runtime_error("Invalid trim in depth pass " + std::to_string(row));
                seen[row] = true;
            }
            if (part.haussmann) {
                if (!part.trim || !part.castsShadow)
                    throw std::runtime_error("Expected opaque trim");
                ++specialized;
                triangles += part.vertices.count / 3;
            }
            trimCount += part.trim;
        }
        if (page.audit.duplicates || page.audit.conflicts)
            throw std::runtime_error("Coincident architectural triangles");
    }
    if (specialized != 26 || triangles != 33402)
        throw std::runtime_error("Unexpected Haussmann trim subset");
    if (trimCount != trimBlocks)
        throw std::runtime_error("Missing trim in depth pass");
    std::cout << std::size(ponts::parisVisuel) * (96 + 180)
              << " clear poses, 9 repaired blocks, " << trimCount
              << " trim blocks, no duplicate or conflicting faces\n";
}
