#pragma once
namespace ik {
// Render blocks are independent of the CPU collision cache. Keep a buffer zone
// ahead of the visible radius and evict only after an extra 160 metres.
struct MetroRenderer {
    bool paris = false;
    struct Batch {
        GLuint vao = 0, vbo = 0;
        bool translucent = false, standby = false;
        bool inRange[2]{}; // main and reflection passes have different ranges
        GLsizei size = 0;
        std::vector<Metro::Tree> trees;
        size_t bytes() const { return size * sizeof(QuayVertex) + trees.size() * sizeof(Metro::Tree); }
        void init(const std::vector<QuayVertex> &data) {
            translucent = !data.empty() && (data.front().id == 24 || data.front().id == 30);
            glGenVertexArrays(1, &vao);
            glBindVertexArray(vao);
            glGenBuffers(1, &vbo);
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            size = data.size();
            glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(QuayVertex), data.data(), GL_STATIC_DRAW);
            auto attr = [](int slot, int n, GLenum type, bool norm, size_t start) {
                glEnableVertexAttribArray(slot);
                glVertexAttribPointer(slot, n, type, norm, sizeof(QuayVertex),
                                      reinterpret_cast<void *>(start));
            };
            attr(0, 3, GL_FLOAT, false, 0);
            attr(1, 3, GL_BYTE, true, 12);
            attr(2, 4, GL_UNSIGNED_BYTE, true, 16);
            attr(3, 2, GL_HALF_FLOAT, false, 20);
            attr(4, 1, GL_UNSIGNED_BYTE, false, 15);
        }
        void release() {
            glDeleteBuffers(1, &vbo);
            glDeleteVertexArrays(1, &vao);
            *this = {};
        }
    };
    Batch traffic;
    std::vector<Batch> buffers;
    std::vector<unsigned> active, pending, transparent;
    F anchor{1e8f};
    int profile = -1;
    // Paris High only. Keep the extra buffers out of the draw and shadow
    // lists until promoted by the same queue that serves a cold camera cut.
    static constexpr size_t standbyLimit = 128u << 20;
    std::vector<std::pair<float, unsigned>> aheadQueue;
    std::vector<unsigned> retiring;
    size_t standbyBytes = 0;
    unsigned uploaded = 0, warmed = 0, reused = 0;
    float reach(unsigned layer, float altitude) const {
        switch (layer) {
        case 0:
            return std::min(5500.f, 3150.f + altitude * 2);
        case 1:
            return (profile == 2 ? 1980.f : profile == 1 ? 1590.f : 1180.f) + std::min(1000.f, altitude);
        case 2:
            return profile == 2 ? 535.f : 375.f;
        default:
            return profile == 2 ? 675.f : profile == 1 ? 490.f : 340.f;
        }
    }
    void upload(const Metro &m, unsigned i) {
        auto &batch = buffers[i];
        auto vertices = m.load(i, &batch.trees);
        // Tag outer trunks only on the GPU copy. Physics keeps the original material IDs.
        if (!batch.trees.empty())
            for (auto &v : vertices)
                if (v.id == 0)
                    v.params = 255;
        batch.init(vertices);
        ++uploaded;
    }
    void prefetch(const Metro &m) {
        // Bound both the number of transfers and the expanded tree geometry.
        // Never stack speculative work on a frame already loading geometry.
        size_t room = 256u << 10;
        while (!aheadQueue.empty() && warmed < 3) {
            unsigned i = aheadQueue.back().second;
            const auto &b = m.blocks[i];
            const size_t bytes = b.count * (b.layer == 3 ? 512 * sizeof(QuayVertex) + sizeof(Metro::Tree)
                                                         : 3 * sizeof(QuayVertex));
            if (warmed && bytes > room)
                break;
            // A dense grove can exceed 512 KiB. Give it a frame of its own.
            if (standbyBytes + bytes > standbyLimit && !retiring.empty())
                break;
            aheadQueue.pop_back();
            if (bytes > (b.layer == 3 ? 1280u : 512u) * 1024 || standbyBytes + bytes > standbyLimit)
                continue;
            upload(m, i);
            buffers[i].standby = true;
            standbyBytes += buffers[i].bytes();
            room -= std::min(room, bytes);
            ++warmed;
        }
    }
    void stream(F eye, int quality) {
        auto &m = perthMap(paris).metro;
        uploaded = warmed = reused = 0;
        if (buffers.empty()) {
            buffers.resize(m.blocks.size());
            if (!paris)
                traffic.init(m.bodies);
        }
        float moved = glm::length(eye - anchor);
        bool relocate = paris && moved > 150.f && profile == quality;
        bool jump = moved > 150.f || profile != quality;
        unsigned required = 0;
        if (jump || moved > 32.f) {
            profile = quality;
            anchor = eye;
            pending.clear();
            active.clear();
            aheadQueue.clear();
            retiring.clear();
            for (unsigned i = 0; i < buffers.size(); ++i) {
                auto &b = m.blocks[i];
                auto &gpu = buffers[i];
                if (paris && jump)
                    gpu.inRange[0] = gpu.inRange[1] = false;
                float radius = reach(b.layer, abs(eye.y));
                float range = radius + 130.f;
                float dd = b.distance2(eye);
                if (gpu.vao && !gpu.standby && dd <= sq(range + 160.f)) {
                    active.push_back(i);
                    continue;
                }
                if (dd < sq(range)) {
                    pending.push_back(i);
                    continue;
                }
                // Allow half a kilometre of horizontal movement and a
                // 100 m climb. Distant layers expand as the camera rises.
                float margin = b.layer == 0 ? 712.f : b.layer == 1 ? 612.f : 512.f;
                if (paris && quality == 2 && dd <= sq(radius + margin)) {
                    if (gpu.standby)
                        continue;
                    if (!gpu.vao) {
                        aheadQueue.emplace_back((sqrtf(dd) - radius) / margin, i);
                        continue;
                    }
                    if (standbyBytes + gpu.bytes() <= standbyLimit) {
                        gpu.standby = true;
                        gpu.inRange[0] = gpu.inRange[1] = false;
                        standbyBytes += gpu.bytes();
                        continue;
                    }
                }
                // A camera cut can retire hundreds of VAO/VBO pairs. Hide them
                // now and reclaim a few per frame within the existing byte cap.
                // Rebuild this list at every recenter so a return flight can
                // promote a still-live block without deleting it underneath.
                if (paris && quality == 2 && gpu.vao &&
                    (gpu.standby || standbyBytes + gpu.bytes() <= standbyLimit)) {
                    if (!gpu.standby) {
                        gpu.standby = true;
                        gpu.inRange[0] = gpu.inRange[1] = false;
                        standbyBytes += gpu.bytes();
                    }
                    retiring.push_back(i);
                    continue;
                }
                if (gpu.standby)
                    standbyBytes -= gpu.bytes();
                if (gpu.vao)
                    gpu.release();
            }
            std::sort(aheadQueue.rbegin(), aheadQueue.rend());
            // After a cut, fill all visible layers and a short safety margin
            // immediately. The outer 90 m can use the regular upload queue.
            auto spare = [&](unsigned i) {
                const auto &b = m.blocks[i];
                return b.distance2(eye) > sq(reach(b.layer, abs(eye.y)) + 40.f);
            };
            auto split = relocate ? std::partition(pending.begin(), pending.end(), spare) : pending.begin();
            required = unsigned(pending.end() - split);
            auto farther = [&](unsigned a, unsigned b) {
                return m.blocks[a].distance2(eye) > m.blocks[b].distance2(eye);
            };
            std::sort(pending.begin(), split, farther);
            std::sort(split, pending.end(), farther);
        }
        unsigned budget = jump ? required : 3u;
        while (!pending.empty() && budget) {
            --budget;
            unsigned i = pending.back();
            pending.pop_back();
            auto &batch = buffers[i];
            if (batch.standby) {
                batch.standby = false;
                standbyBytes -= batch.bytes();
                ++reused;
            } else
                upload(m, i);
            // Maintain the same tie order at coplanar seams before and after a
            // stream refresh. Normal flights insert at most three new blocks.
            if (paris && !jump)
                active.insert(std::lower_bound(active.begin(), active.end(), i), i);
            else
                active.push_back(i);
        }
        if (paris && jump)
            std::sort(active.begin(), active.end());
        if (!jump)
            for (int n = 0; n < 12 && !retiring.empty(); ++n) {
                Batch &block = buffers[retiring.back()];
                retiring.pop_back();
                standbyBytes -= block.bytes();
                block.release();
            }
        if (!jump && !uploaded && !reused && !aheadQueue.empty())
            prefetch(m);
    }
    int draw(const glm::vec4 (&planes)[6], F eye, bool mirror, const Shader &city, double elapsed,
             Grove *grove) {
        auto &m = perthMap(paris).metro;
        int vertices = 0;
        transparent.clear();
        for (auto i : active) {
            const auto &b = m.blocks[i];
            auto &gpu = buffers[i];
            float range = reach(b.layer, abs(eye.y));
            if (mirror && b.layer != 0)
                range *= .62f;
            // A small retreat margin stops a hovering camera from toggling
            // whole city blocks when it drifts across the distance cutoff.
            if (paris && gpu.inRange[mirror])
                range += 8.f;
            gpu.inRange[mirror] = b.distance2(eye) <= sq(range);
            if (!gpu.inRange[mirror])
                continue;
            bool visible = true;
            for (auto plane : planes) {
                auto q = glm::mix(b.lo, b.hi, glm::greaterThan(F(plane), F(0)));
                if (glm::dot(F(plane), q) + plane.w < 0) {
                    visible = false;
                    break;
                }
            }
            if (!visible)
                continue;
            if (paris && gpu.translucent) {
                transparent.push_back(i);
                continue;
            }
            if (grove && !paris && !gpu.trees.empty()) {
                // Perth High uses a shared mesh per species. Never draw the
                // solid IKS collision proxy underneath the cutout canopy.
                for (const auto &t : gpu.trees)
                    grove->district(t, eye, mirror);
                continue;
            }
            if (grove && !gpu.trees.empty() && b.distance2(eye) < sq(166.f)) {
                for (auto &t : gpu.trees)
                    if (glm::distance(eye, t.pos + U * (5.f * t.scale)) < 162.f)
                        grove->models[int(t.model)].fringe.push_back(
                            {glm::vec4(t.pos, t.scale), glm::vec4(t.angle, t.tint)});
            }
            glBindVertexArray(gpu.vao);
            glDrawArrays(GL_TRIANGLES, 0, gpu.size);
            vertices += gpu.size;
        }
        if (paris)
            return vertices; // ParisAnimation also renders the reflections.
        glBindVertexArray(traffic.vao);
        city.set("instanced", 2);
        for (unsigned i = 0; i < m.cars.size(); ++i) {
            auto &car = m.cars[i];
            F shift = car.shift(elapsed), p = car.center + shift;
            auto delta = p - eye;
            if (glm::dot(delta, delta) > sq(mirror ? 300. : 650.))
                continue;
            bool visible = true;
            for (auto plane : planes)
                if (glm::dot(plane, glm::vec4(p, 1)) < (car.barge() ? -13.f : -3.f) * glm::length(F(plane))) {
                    visible = false;
                    break;
                }
            if (!visible)
                continue;
            city.set("translation", shift);
            glDrawArrays(GL_TRIANGLES, i * Car::size, Car::size);
            vertices += Car::size;
        }
        city.set("instanced", 0);
        return vertices;
    }
};
} // namespace ik
