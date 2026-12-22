#pragma once
#include "mesh.hpp"
#include <semaphore>
#include <thread>
#include <exception>

namespace ik::gpu::alpine {
// The lake is resident. Prepare smaller ordered terrain lists for the
// predicted main and reflected frusta rather than decoding the mesh again.
// Reject a tile only if its support point stays outside even after BOTH
// an eye shift and a change of heading. The exact frustum still runs at draw.
struct Candidates {
    static constexpr float reach = 40.f, turn = .075f;
    using Planes = std::array<glm::vec4, 6>;
    F anchor{};
    Planes planes{};
    std::vector<Patch> terrain;
    bool valid = false;

    static Planes relative(const M &vp, F eye) {
        auto planes = Frustum(vp).planes;
        planes[4] = glm::transpose(vp)[2];
        for (auto &p : planes) {
            // Include the same tolerance as Frustum::intersects, before
            // normalising the very short reversed-Z far plane.
            p.w += glm::dot(F(p), eye) + .001f;
            p /= std::max(1.e-12f, glm::length(F(p)));
        }
        return planes;
    }
    void build(const std::vector<Patch> &all, const M &vp, F eye, F travel) {
        anchor = eye + travel;
        planes = relative(vp, eye);
        terrain.clear();
        terrain.reserve(all.size());
        for (auto &tile : all) {
            F delta = tile.center - anchor;
            float margin = reach + turn * glm::length(glm::abs(delta) + tile.extent) + .1f;
            bool keep = true;
            for (auto &p : planes) {
                if (glm::dot(F(p), delta) + p.w + glm::dot(glm::abs(F(p)), tile.extent) < -margin) {
                    keep = false;
                    break;
                }
            }
            if (keep)
                terrain.push_back(tile);
        }
        valid = true;
    }
    bool covers(const M &vp, float fraction = 1.f) const {
        if (!valid)
            return false;
        auto at = relative(vp, anchor);
        for (unsigned i = 0; i < planes.size(); ++i) {
            auto change = at[i] - planes[i];
            if (!(glm::length(F(change)) <= turn * fraction && std::abs(change.w) <= reach * fraction))
                return false;
        }
        return true;
    }
};

class TerrainPrefetch {
    std::array<Candidates, 2> ready, next;
    F eye{}, travel{};
    M vp{1};
    bool pending = false, quitting = false;
    std::exception_ptr error;
    std::binary_semaphore start{0}, finished{0};
    std::jthread worker;

  public:
    unsigned requests = 0, hits = 0;
    explicit TerrainPrefetch(const std::vector<Patch> &all)
        : worker([this, &all] {
              for (;;) {
                  start.acquire();
                  if (quitting)
                      return;
                  try {
                      next[0].build(all, vp, eye, travel);
                      constexpr F invert{1, -1, 1};
                      next[1].build(all, glm::scale(vp, invert), eye * invert, travel * invert);
                  } catch (...) {
                      error = std::current_exception();
                  }
                  finished.release();
              }
          }) {}
    ~TerrainPrefetch() {
        if (pending)
            finished.acquire();
        quitting = true;
        start.release();
        worker.join();
    }
    void prepare(const M &current, F at, F velocity) {
        if (pending && finished.try_acquire()) {
            pending = false;
            if (error)
                std::rethrow_exception(error);
            ready.swap(next);
        }
        if (pending || ready[0].covers(current, .55f))
            return;
        eye = at;
        vp = current;
        travel = velocity * .6f;
        travel /= std::max(1.f, glm::length(travel) / 18.f);
        pending = true;
        ++requests;
        start.release();
    }
    const std::vector<Patch> *lookup(const M &current, bool reflected) {
        auto &c = ready[reflected];
        if (!c.covers(current))
            return nullptr;
        ++hits;
        return &c.terrain;
    }
};
} // namespace ik::gpu::alpine
