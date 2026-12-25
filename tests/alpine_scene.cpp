#include "gpu/alpine_scene.hpp"
using namespace ik;

// Exercise the CPU half of the Vulkan backend without creating a graphics context.
static bool geometry(const gpu::alpine::Layout &layout, const Mesh &mesh) {
    if (layout.structures.first != 24 * 224 * 224 ||
        layout.meadow.first != layout.structures.first + layout.structures.count ||
        layout.lights.first != layout.meadow.first + layout.meadow.count ||
        size_t(layout.lights.first + layout.lights.count) != mesh.idx.size())
        return false;
    std::array<int, 17> materials{};
    for (const auto &v : mesh.v) {
        if (!std::isfinite(glm::length(v.p) + glm::length(v.n) + glm::length(v.c) + v.mat) || v.mat < 0 ||
            v.mat >= materials.size())
            return false;
        ++materials[int(v.mat)];
        if (v.mat == 1 && (v.n.y <= 0 || std::abs(height(v.p.x, v.p.z) - v.p.y) > .0002))
            return false;
    }
    for (int id : {1, 3, 4, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16})
        if (!materials[id])
            return false;
    size_t blades = 0;
    for (size_t i = 0; i < mesh.v.size(); ++i) {
        if (mesh.v[i].mat != 7)
            continue;
        if (i + 4 >= mesh.v.size())
            return false;
        for (auto k : {i, i + 1}) {
            F foot = mesh.v[k].p;
            float buried = grassFloor(mesh, foot.x, foot.z) - foot.y;
            if (mesh.v[k].n.y != 0.f || abs(buried - .009f) > .0001f)
                return false;
        }
        float mid = mesh.v[i + 2].n.y, tip = mesh.v[i + 4].n.y;
        if (mid <= 0 || mid != mesh.v[i + 3].n.y || tip <= mid || tip > 1.07f)
            return false;
        ++blades;
        i += 4;
    }
    if (!blades || materials[7] != int(5 * blades))
        return false;
    std::cout << blades << " anchored blades with flexible tips\n";
    for (size_t i = 0; i < mesh.idx.size(); ++i) {
        if (mesh.idx[i] >= mesh.v.size())
            return false;
        float id = mesh.v[mesh.idx[i]].mat;
        if ((id == 1) != (i < size_t(layout.structures.first)) ||
            (id == 7) != (i >= size_t(layout.meadow.first) && i < size_t(layout.lights.first)) ||
            (id == 16 && i < size_t(layout.lights.first)))
            return false;
    }
    return true;
}

static bool visible(const gpu::alpine::Layout &layout, const Mesh &mesh, const M &vp, bool detail,
                    bool festive) {
    std::vector<bool> submitted(mesh.idx.size());
    size_t end = 0;
    int draws = 0;
    bool ok = true;
    layout.visible(vp, detail, festive, [&](Uint32 first, Uint32 count) {
        if (!count || count % 3 || (draws && first <= end) || first + count > mesh.idx.size()) {
            ok = false;
            return;
        }
        end = first + count;
        ++draws;
        std::fill(submitted.begin() + first, submitted.begin() + end, true);
    });
    if (!ok || !draws || draws > 64 || !submitted[layout.structures.first] ||
        submitted[layout.meadow.first] != detail || submitted[layout.lights.first] != festive)
        return false;
    // The main prepass must only write depth for static triangles that
    // will be shaded at precisely the same location in the colour pass.
    size_t masked = 0;
    layout.visible(vp, false, false, [&](Uint32 first, Uint32 count) {
        if (first + count > Uint32(layout.meadow.first) ||
            !std::all_of(submitted.begin() + first, submitted.begin() + first + count, [](bool v) { return v; }))
            ok = false;
        masked += count;
    });
    if (!ok || masked != size_t(std::count(submitted.begin(), submitted.begin() + layout.meadow.first, true)))
        return false;
    // Every visible above-water triangle must survive conservative patch culling.
    for (int i = 0; i < layout.structures.first; ++i) {
        F p = mesh.v[mesh.idx[i]].p;
        if (p.y < 0 || submitted[i])
            continue;
        auto q = vp * glm::vec4(p, 1.f);
        if (q.w > 0 && std::abs(q.x) <= q.w && std::abs(q.y) <= q.w && q.z >= 0 && q.z <= q.w)
            return false;
    }
    return true;
}

int main() {
    gpu::alpine::Layout layout;
    auto mesh = layout.build();
    int errors = 0;
    auto check = [&](bool ok, const char *what) {
        std::cout << (ok ? "PASS " : "FAIL ") << what << '\n';
        errors += !ok;
    };
    check(geometry(layout, mesh), "Relief, parcours et matériaux des pontons");
    constexpr float near = .038f, far = 5900.f;
    M p = glm::perspective(1.16f, 1.6f, near, far);
    p[2][2] = near / (far - near);
    p[3][2] = far * p[2][2];
    M vp = p * glm::lookAt(F(0, 6, -65), F(27, 4, -87), U);
    check(visible(layout, mesh, vp, true, true), "Vue directe et décorations");
    check(visible(layout, mesh, vp * glm::scale(M(1), F(1, -1, 1)), false, true), "Reflet sans herbes");
    M sun = glm::orthoRH_ZO(-180.f, 180.f, -180.f, 180.f, .1f, 900.f) *
            glm::lookAt(F(-120, 313, -280), F(0, 0, -87), U);
    check(visible(layout, mesh, sun, false, false), "Ombres sans herbes ni lampions");
    return errors;
}
