// Fixed points on the high end walls, viewed from eleven lateral positions.
// Count material changes in the first hit. This is not a GPU benchmark.
#include "halles_course.hpp"
#include <embree4/rtcore.h>
#include <iostream>

using namespace ik;

int main() {
    const auto &map = perthMap(true);
    auto device = rtcNewDevice("threads=4");
    if (!device)
        return 1;
    std::string name;
    F centre{}, eye{};
    float bottom, top, half;
    unsigned total = 0;
    while (std::cin >> name >> centre.x >> centre.z >> eye.x >> eye.z >> bottom >> top >> half) {
        centre.y = (bottom + top) * .5f;
        const F side = glm::normalize(glm::cross(eye, U));
        std::vector<QuayVertex> vertices;
        for (unsigned i = 0; i < map.metro.blocks.size(); ++i) {
            auto &block = map.metro.blocks[i];
            if (block.layer > 2 || block.distance2(centre) > 160 * 160)
                continue;
            auto data = map.metro.load(i);
            for (size_t j = 0; j < data.size(); j += 3) {
                if (data[j].id == 29)
                    continue;
                for (auto v : {data[j], data[j + 1], data[j + 2]}) {
                    v.p -= centre;
                    vertices.push_back(v);
                }
            }
        }
        if (vertices.empty())
            return 1;
        auto scene = rtcNewScene(device);
        auto mesh = rtcNewGeometry(device, RTC_GEOMETRY_TYPE_TRIANGLE);
        rtcSetSharedGeometryBuffer(mesh, RTC_BUFFER_TYPE_VERTEX, 0, RTC_FORMAT_FLOAT3, vertices.data(), 0,
                                   sizeof(QuayVertex), vertices.size());
        auto indices = static_cast<unsigned *>(rtcSetNewGeometryBuffer(
            mesh, RTC_BUFFER_TYPE_INDEX, 0, RTC_FORMAT_UINT3, 12, vertices.size() / 3));
        for (unsigned i = 0; i < vertices.size(); ++i)
            indices[i] = i;
        rtcCommitGeometry(mesh);
        rtcAttachGeometry(scene, mesh);
        rtcReleaseGeometry(mesh);
        rtcCommitScene(scene);
        unsigned changes = 0, zinc = 0, stone = 0;
        for (int x = 0; x < 180; ++x)
            for (int y = 0; y < 120; ++y) {
                F target = side * (half * ((x + .5f) / 90.f - 1)) +
                           F(0, (top - bottom) * ((y + .5f) / 120.f - .5f), 0);
                bool a = false, b = false;
                for (int k = -5; k <= 5; ++k) {
                    auto p = eye + side * (k * .048f), d = glm::normalize(target - p);
                    RTCRayHit q{};
                    q.ray = {p.x, p.y, p.z, .0007f, d.x, d.y, d.z, 0.f, 5.f, ~0u, 0, 0};
                    q.hit.geomID = RTC_INVALID_GEOMETRY_ID;
                    rtcIntersect1(scene, &q);
                    if (q.hit.geomID == RTC_INVALID_GEOMETRY_ID)
                        continue;
                    auto &v = vertices.at(q.hit.primID * 3);
                    F rgb(v.rgb[0], v.rgb[1], v.rgb[2]);
                    a |= v.id == 10 && rgb == F(106, 113, 123);
                    b |= (v.id == 0 && rgb == F(234, 219, 192)) || (v.id == 21 && rgb == F(221, 208, 185));
                }
                changes += a && b;
                zinc += a;
                stone += b;
            }
        std::cout << name << ' ' << changes << ' ' << zinc << ' ' << stone << '\n';
        total += changes;
        rtcReleaseScene(scene);
    }
    rtcReleaseDevice(device);
    return !std::cin.eof() || total != 0;
}
