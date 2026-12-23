// Build tool only. Bake diffuse contact occlusion and project the top surface of
// each landmark. No Embree or LiDAR reader is required by the game.
#include <embree4/rtcore.h>
#include <glm/glm.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <vector>

using V = glm::vec3;
static_assert(sizeof(V) == 12);

struct Probe {
    V position, normal;
};
static_assert(sizeof(Probe) == 24);

// Stone, garments and feathers include two-sided surfaces. Choose the
// more exposed hemisphere at a seam, irrespective of the artist's winding.
// The result is a short range light-access term, never a fixed sun shadow.
static void contact(RTCScene scene, const std::vector<Probe> &probes, float *visibility) {
    std::array<V, 96> directions;
    for (unsigned i = 0; i < directions.size(); ++i) {
        float a = i * 2.39996323f, y = 2 * (i + .5f) / directions.size() - 1.f;
        float r = std::sqrt(1.f - y * y);
        directions[i] = {r * std::cos(a), y, r * std::sin(a)};
    }
#pragma omp parallel for schedule(dynamic, 128)
    for (size_t i = 0; i < probes.size(); ++i) {
        auto [p, normal] = probes[i];
        V n = normal / std::max(glm::length(normal), .00001f);
        float total[] = {.00001f, .00001f}, blocked[] = {0, 0};
        for (V d : directions) {
            float cosine = glm::dot(n, d);
            int face = cosine < 0.f;
            float w = std::abs(cosine);
            if (w < .045f)
                continue;
            V origin = p + n * (face ? -.0021f : .0021f);
            RTCRayHit q{};
            q.ray.org_x = origin.x;
            q.ray.org_y = origin.y;
            q.ray.org_z = origin.z;
            q.ray.dir_x = d.x;
            q.ray.dir_y = d.y;
            q.ray.dir_z = d.z;
            q.ray.tnear = .0011f;
            q.ray.tfar = .415f;
            q.ray.mask = ~0u;
            q.hit.geomID = RTC_INVALID_GEOMETRY_ID;
            rtcIntersect1(scene, &q);
            total[face] += w;
            if (q.hit.geomID != RTC_INVALID_GEOMETRY_ID) {
                float t = 1.f - q.ray.tfar / .415f;
                blocked[face] += w * t * t;
            }
        }
        visibility[i] = 1.f - std::min(blocked[0] / total[0], blocked[1] / total[1]);
    }
}

static int survey(const V *vertices, unsigned count, unsigned side, const float *bounds, float *top,
                  float *visibility, const std::vector<Probe> &probes) {
    if (!count || count % 3 || (!side && probes.empty()))
        return 1;
    RTCDevice device = rtcNewDevice("threads=6");
    if (!device)
        return 2;
    RTCScene scene = rtcNewScene(device);
    RTCGeometry geom = rtcNewGeometry(device, RTC_GEOMETRY_TYPE_TRIANGLE);
    void *vp = rtcSetNewGeometryBuffer(geom, RTC_BUFFER_TYPE_VERTEX, 0, RTC_FORMAT_FLOAT3, 12, count);
    auto *idx = static_cast<unsigned *>(
        rtcSetNewGeometryBuffer(geom, RTC_BUFFER_TYPE_INDEX, 0, RTC_FORMAT_UINT3, 12, count / 3));
    if (!vp || !idx) {
        rtcReleaseGeometry(geom);
        rtcReleaseScene(scene);
        rtcReleaseDevice(device);
        return 3;
    }
    std::memcpy(vp, vertices, count * sizeof(V));
    for (unsigned i = 0; i < count; ++i)
        idx[i] = i;
    rtcCommitGeometry(geom);
    rtcAttachGeometry(scene, geom);
    rtcReleaseGeometry(geom);
    rtcCommitScene(scene);
    if (!probes.empty()) {
        contact(scene, probes, visibility);
        int result = rtcGetDeviceError(device);
        rtcReleaseScene(scene);
        rtcReleaseDevice(device);
        return result;
    }
    // Project in the Lambert grid, north at the top. Voids such as the central
    // opening of the Eiffel Tower and museum courtyards are never infilled.
#pragma omp parallel for schedule(static)
    for (unsigned row = 0; row < side; ++row) {
        for (unsigned col = 0; col < side; ++col) {
            RTCRayHit q{};
            q.ray.org_x = bounds[0] + (col + .5f) * bounds[2] / side;
            q.ray.org_y = 500.f;
            q.ray.org_z = bounds[1] + (row + .5f) * bounds[3] / side;
            q.ray.dir_y = -1;
            q.ray.mask = ~0u;
            q.ray.tfar = 550.f;
            q.hit.geomID = RTC_INVALID_GEOMETRY_ID;
            rtcIntersect1(scene, &q);
            top[row * side + col] = q.hit.geomID == RTC_INVALID_GEOMETRY_ID ? -100.f : 500.f - q.ray.tfar;
        }
    }
    // Reuse the same directions on adjacent faces. Short rays darken recesses
    // under cornices and between beams without baking a particular sun angle.
    std::array<V, 40> rays;
    for (unsigned i = 0; i < rays.size(); ++i) {
        float a = i * 2.39996323f, y = 2 * (i + .5f) / rays.size() - 1.f;
        float r = std::sqrt(1.f - y * y);
        rays[i] = V(std::cos(a) * r, y, std::sin(a) * r);
    }
#pragma omp parallel for schedule(dynamic, 384)
    for (unsigned i = 0; i < count; i += 3) {
        V a = vertices[i], b = vertices[i + 1], c = vertices[i + 2];
        V n = glm::cross(b - a, c - a);
        n /= std::max(glm::length(n), 1.e-10f);
        V mid = (a + b + c) / 3.f;
        for (int j = 0; j < 3; ++j) {
            V p = vertices[i + j], delta = mid - p;
            p += n * .034f + delta * std::min(.2f, .12f / std::max(.01f, glm::length(delta)));
            float blocked = 0, total = .00001f;
            for (V d : rays) {
                float weight = glm::dot(n, d);
                if (weight <= .035f)
                    continue;
                RTCRay q{};
                q.org_x = p.x;
                q.org_y = p.y;
                q.org_z = p.z;
                q.dir_x = d.x;
                q.dir_y = d.y;
                q.dir_z = d.z;
                q.tnear = .012f;
                q.tfar = 4.5f;
                q.mask = ~0u;
                rtcOccluded1(scene, &q);
                if (q.tfar < 0.f)
                    blocked += weight;
                total += weight;
            }
            visibility[i + j] = 1.f - blocked / total;
        }
    }
    int result = rtcGetDeviceError(device);
    rtcReleaseScene(scene);
    rtcReleaseDevice(device);
    return result;
}

// A separate process keeps the parallel Embree runtime out of GDAL/Python.
// Input: number of vertices, tile side, XZWH bounds, then packed XYZ floats.
// Output: row-major top elevations, followed by one visibility per vertex.
// --carvings: two counts (vertices, probes), XYZ vertices, then position
// and normal per probe. Returns one float per probe without an elevation map.
int main(int argc, char **argv) {
    bool carvings = argc == 2 && std::strcmp(argv[1], "--carvings") == 0;
    unsigned count, length;
    float bounds[4]{};
    if ((argc != 1 && !carvings) || std::fread(&count, sizeof(count), 1, stdin) != 1 ||
        std::fread(&length, sizeof(length), 1, stdin) != 1 || !count || count > 10000000 || count % 3 ||
        !length || length > (carvings ? 1000000u : 4096u))
        return 1;
    if (!carvings && std::fread(bounds, sizeof(float), 4, stdin) != 4)
        return 1;
    unsigned side = carvings ? 0 : length;
    std::vector<V> points(count);
    std::vector<Probe> probes(carvings ? length : 0);
    if (std::fread(points.data(), sizeof(V), count, stdin) != count)
        return 1;
    if (carvings && std::fread(probes.data(), sizeof(Probe), length, stdin) != length)
        return 1;
    std::vector<float> height(side * side), visibility(carvings ? length : count);
    int status = survey(points.data(), count, side, bounds, height.data(), visibility.data(), probes);
    if (status)
        return status;
    return (!height.empty() && std::fwrite(height.data(), sizeof(float), height.size(), stdout) != height.size()) ||
           std::fwrite(visibility.data(), sizeof(float), visibility.size(), stdout) != visibility.size();
}
