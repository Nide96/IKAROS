#include "perth.hpp"
#include <cstring>
#include <iostream>

using namespace ik;

int main() {
    const auto &m = perthMap(true).metro;
    int patched = 0;
    for (const auto &v : m.load(13918))
        if (v.id == 15 && v.n[0] == 27 && v.n[2] == -124 && v.params == 17 && v.rgb[0] == 211 &&
            v.rgb[1] == 200 && v.rgb[2] == 182 &&
            (std::abs(v.p.x - 3327.2f) < .002f || std::abs(v.p.x - 3266.4f) < .002f))
            ++patched;
    if (patched != 6)
        throw std::runtime_error("South elevation missing");
    // Isolate only the last IKA1 layer. Four sample points at 1.55 m already
    // touch existing geometry on the witness map. Trees must not validate a new rail.
    constexpr unsigned pilot = 50, seriesWalls = ik::parisLiveStreetFronts, trimBlocks = pilot + 2 * seriesWalls;
    CollisionMesh carved;
    std::ifstream input("assets/paris/modenatures.ikd", std::ios::binary);
    uint32_t header[2];
    if (!input.read(reinterpret_cast<char *>(header), sizeof(header)) || std::memcmp(header, "IKA1", 4) ||
        header[1] != pilot + 2 * ik::parisStreetFronts || m.blocks.size() < trimBlocks + 2)
        throw std::runtime_error("Missing trim metadata");
    const auto last = m.blocks.size() - 1; // Iena aprons follow the last IKA1 layer.
    const auto first = last - trimBlocks;
    const auto part = m.blocks[first].part;
    if (!part || m.blocks[first - 1].part == part || m.blocks[last].part == part)
        throw std::runtime_error("Unexpected trim archive boundary");
    constexpr unsigned previous = pilot + 2 * 10000;
    uLong previousCRC = crc32(0, Z_NULL, 0);
    unsigned extraTriangles = 0;
    for (size_t i = first; i < last; ++i) {
        const auto &b = m.blocks[i];
        const auto row = i - first + (i - first >= cirqueTrimFirst ? 2 : 0);
        if (row == cirqueTrimFirst + 2) {
            // Validate the historical digest over the untouched archive, including
            // the two Amelot pages retired from both live renderers and contacts.
            auto offset = m.blocks[i - 1].offset + m.blocks[i - 1].bytes;
            for (unsigned j = cirqueTrimFirst; j != cirqueTrimFirst + 2; ++j) {
                uint32_t meta[3];
                input.seekg(8 + 36 * j);
                if (!input.read(reinterpret_cast<char *>(meta), sizeof(meta)) ||
                    meta[1] != (j == cirqueTrimFirst ? 432u : 540u) || meta[2] > 512 * 1024)
                    throw std::runtime_error("Amelot trim metadata");
                std::vector<Bytef> data(meta[2]), raw(3 * meta[1] * sizeof(QuayVertex));
                uLongf bytes = raw.size();
                input.seekg(offset);
                if (!input.read(reinterpret_cast<char *>(data.data()), data.size()) ||
                    uncompress(raw.data(), &bytes, data.data(), data.size()) != Z_OK || bytes != raw.size())
                    throw std::runtime_error("Amelot archive payload");
                previousCRC = crc32(previousCRC, raw.data(), bytes);
                offset += meta[2];
            }
            if (offset != b.offset)
                throw std::runtime_error("Wrong trim blocks removed");
        }
        if (b.part != part || b.layer != 2 || (b.detail != 58 && b.detail != 132) || b.overlayArea ||
            !b.count || b.count > 6500 || (row >= 34 && b.detail != (row % 2 ? 58u : 132u)))
            throw std::runtime_error("Wrong trim block");
        auto vertices = m.load(i);
        if (vertices.size() != b.count * 3)
            throw std::runtime_error("Corrupt trim block");
        for (size_t j = 0; j < vertices.size(); j += 3) {
            auto *p = &vertices[j];
            if (!(glm::length(glm::cross(p[1].p - p[0].p, p[2].p - p[0].p)) > 1e-7f))
                throw std::runtime_error("Collapsed facade triangle");
        }
        if (row < previous)
            previousCRC = crc32(previousCRC, reinterpret_cast<const Bytef *>(vertices.data()),
                                vertices.size() * sizeof(QuayVertex));
        if (row + 1 == pilot + 2 * 5000 && previousCRC != 0x1026035f)
            throw std::runtime_error("The 10,050 trim blocks from 0.59 changed");
        if (row + 1 == pilot + 2 * 500 && previousCRC != 0x6808fcb0)
            throw std::runtime_error("The 1,050 trim blocks from 0.58 changed");
        if (row < pilot) {
            carved.vertices.insert(carved.vertices.end(), vertices.begin(), vertices.end());
            continue;
        }
        // Test a real contact in each new page independently. A neighbouring
        // wall cannot hide a missing collision and only one local BVH is needed.
        const V point = (V(vertices[0].p) + V(vertices[1].p) + V(vertices[2].p)) / 3.;
        const F half(.011f);
        CollisionMesh local;
        local.vertices = std::move(vertices);
        local.buildIndex();
        if (!local.hit({F(point) - half, F(point) + half}, point, V(100.), nullptr))
            throw std::runtime_error("Missing facade contact in trim block " + std::to_string(row));
        extraTriangles += b.count;
    }
    // CRC over decompressed vertices, independent of the installed zlib version.
    if (previousCRC != 0xc80a83ce)
        throw std::runtime_error("The 20,050 trim blocks from 0.60 changed");
    if (carved.vertices.size() != 72510 * 3 ||
        crc32(0, reinterpret_cast<const Bytef *>(carved.vertices.data()),
              carved.vertices.size() * sizeof(QuayVertex)) != 0x0ca60b6e)
        throw std::runtime_error("The original 50 trim blocks changed");
    carved.buildIndex();
    auto hit = [&](V v, double r, bool all) {
        F half(r + .001);
        Bounds box{F(v) - half, F(v) + half};
        if (all)
            return m.hit(box, v, V(1 / r), nullptr);
        return carved.hit(box, v, V(1 / r), nullptr);
    };
    const V a(3327.2, 7.4812244, -1719.50464), b(3266.4001, a.y, -1732.8047);
    const V axis = glm::normalize(b - a), street = glm::cross(axis, up);
    const double pitch = glm::length(b - a) / 18, storey = (29.044 - a.y) / 6;
    unsigned contact = 0, clear = 0;
    auto check = [&](V point, double radius, bool expected, bool gallery = false) {
        if (hit(point, radius, gallery) != expected || (expected && !hit(point, radius, true))) {
            std::cerr << point.x << " " << point.y << " " << point.z << " expected " << expected << "\n";
            throw std::runtime_error("Bad facade contact");
        }
        expected ? ++contact : ++clear;
    };
    for (int j = 0; j < 18; ++j) {
        V foot = a + axis * ((j + .5) * pitch);
        for (int level = 1; level <= 5; ++level) {
            // Centre of sash and clear air 1.55 m off the wall.
            V p = foot + up * ((level + .5) * storey);
            check(p + street * .067, .017, true);
            check(p + street * 1.55, .18, false);
            if (level == 2 || level == 5) {
                double reach = level == 2 ? .86 : .67;
                check(foot + up * (storey * level + .355 + .935) + street * (reach - .062), .055, true);
                check(foot + up * (storey * level + .355) + street * (reach * .72), .04, true);
            }
        }
    }
    const V r(2836.6, 13.43556, -885.4046), s(2849.7, r.y, -878.8046);
    const V tangent = glm::normalize(s - r), face = glm::cross(tangent, up);
    // Eight bays of Panoramax wall 19. Check sill contact, jambs and free
    // space immediately in front of each photographic shutter at mid height.
    struct Opening {
        double left, right, sill;
    };
    constexpr Opening samples[] = {{24, 78, 373}, {154, 209, 373}, {285, 339, 373}, {415, 469, 372},
                                   {24, 65, 214}, {156, 200, 211}, {291, 333, 209}, {425, 468, 207}};
    for (auto [left, right, sill] : samples) {
        const double y = (24.583 - r.y) * (1. - sill / 390.);
        V p = r + (left + right) / 1000. * (s - r) + up * y;
        const double half = (right - left) / 1000. * glm::length(s - r);
        check(p - up * .067 + face * .207, .028, true);
        check(p + up * 1.15 + face * 1.5, .18, false);
        if (sill < 250)
            check(p + up * .68 + face * .205, .02, true);
        for (double sign : {-1., 1.}) {
            V jamb = p + up * 1.04 + tangent * (sign * half);
            check(jamb + tangent * (sign * .08) + face * .09, .022, true);
            check(jamb + tangent * (sign * .31) + face * .28, .105, false);
        }
    }
    // Check actual loaded panels, including all mounted overlays. A successful
    // raw IKS3 extraction alone cannot prove the wall is still in the scene.
    struct Elevation {
        double x, z, endX, endZ, top, height;
        int bays, floors, first;
    };
    constexpr Elevation streets[] = {
        {4147.9, -730.705, 4150.7, -744.205, 26.574, 3.84190, 5, 5, 2},
        {4173.1, -795.305, 4170.3, -783.505, 30.539, 3.32906, 4, 7, 2},
        {4060.9, -816.205, 4058., -824.405, 27.6, 4.08411, 3, 5, 1},
        {4058., -824.405, 4054.7, -833.905, 26.354, 3.22634, 3, 6, 1},
        {4154.1, -634.905, 4164.584, -631.146, 26.981, 2.9664, 3, 6, 1},
        {4164.584, -631.146, 4174.182, -627.706, 29.172, 3.4046, 3, 6, 1},
        {4174.182, -627.706, 4186.613, -623.249, 28.486, 3.2674, 4, 6, 1},
        {4451., -534.505, 4474.8, -526.105, 24.943, 2.67615, 8, 6, 1},
    };
    unsigned windows = 0;
    for (const auto &w : streets) {
        const V origin(w.x, w.top, w.z), end(w.endX, w.top, w.endZ);
        const V along = glm::normalize(end - origin), out = glm::cross(along, up);
        const double pitch = glm::length(end - origin) / w.bays;
        unsigned walls = 0;
        const F half(.01f);
        const Bounds near{F(end) - half, F(end) + half};
        for (size_t i = 0; i < m.blocks.size(); ++i) {
            if (m.blocks[i].layer != 1 || !m.blocks[i].overlaps(near))
                continue;
            const auto v = m.load(i);
            for (size_t j = 0; j < v.size(); j += 3) {
                if (v[j].id != 15 || glm::length(V(v[j + 2].p) - end) >= .003)
                    continue;
                V q(v[j].p);
                q.y = w.top;
                if (glm::length(q - origin) < .003)
                    ++walls;
            }
        }
        if (walls != 1)
            throw std::runtime_error("Missing or repeated street wall at " + std::to_string(w.x));
        for (int j = 0; j < w.bays; ++j) {
            const V top = origin + along * ((j + .5) * pitch);
            // The new layer alone must never block a shop or doorway.
            for (double y : {.4, 1.65, 2.48})
                check(top + (y - w.floors * w.height) * up + .095 * out, .13, false);
            for (int k = w.first; k < w.floors; ++k) {
                const V centre = top - (w.floors - k - .5) * w.height * up;
                check(centre + out * .067, .015, true);
                check(centre + out * .33, .18, false);
                check(centre + out * 1.12, .197, false, true);
                ++windows;
            }
        }
    }
    if (windows != 152)
        throw std::runtime_error("Unexpected street bay count");
    for (int j = 0; j < 145; ++j)
        check(Rivoli::origin + Rivoli::axis * double(j), .197, false, true);
    std::cout << carved.vertices.size() / 3 + extraTriangles << " tested triangles, " << patched
              << " vertices on the street plane, " << contact << " contacts, " << clear << " clear probes\n";
    std::cout << seriesWalls << " street and " << seriesWalls << " close-range collision probes\n";
}
