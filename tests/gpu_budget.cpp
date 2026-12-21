#include "gpu/budget.hpp"
#include <stdexcept>
#include <limits>
using namespace ik::gpu;
int main() {
    auto check = [](bool ok) {
        if (!ok)
            throw std::runtime_error("Invalid adaptive rendering tier");
    };
    Budget q;
    q.pitchSweep(true, -240.f);
    check(q.sweep == 0.f);
    q.pitchSweep(true, 390.f);
    check(q.sweep == .5f && q.rapidPitch);
    q.pitchSweep(true, 370.f);
    check(q.rapidPitch);
    q.pitchSweep(true, -720.f);
    check(q.sweep == 1.f);
    for (int i = 0; i < 6; ++i)
        q.pitchSweep(true, 0.f);
    check(q.sweep == 0.f && !q.rapidPitch);
    q.pitchSweep(true, 370.f);
    check(!q.rapidPitch);
    q.pitchSweep(true, 720.f);
    q.pitchSweep(false, 720.f);
    check(q.sweep == 0.f && !q.rapidPitch);
    check(q.level == 1 && q.changes == 0);
    for (int i = 0; i < 120; i++)
        q.observe(16.3);
    check(q.level == 1);
    q.observe(54.);
    for (int i = 0; i < 12; i++)
        q.observe(15.);
    check(q.level == 1);
    for (int i = 0; i < 180; i++)
        q.observe(10.);
    check(q.maximum == 2 && q.level == 2 && q.changes == 1);
    for (int i = 0; i < 4; i++)
        q.observe(23.);
    check(q.level == 1);
    for (int i = 0; i < 4; i++)
        q.observe(23.);
    check(q.minimum == 0 && q.level == 0 && q.changes == 3);
    q.observe(std::numeric_limits<double>::quiet_NaN());
    q.observe(290.);
    check(q.cost < 24.f);
    for (int i = 0; i < 90; i++)
        q.observe(9.);
    check(q.level == 0);
    for (int i = 0; i < 90; i++)
        q.observe(9.);
    check(q.level == 1 && q.changes == 4);
    check(!Budget::delay(0, 21'000'000) && !Budget::delay(2, 1) &&
          Budget::delay(500, 500 + 10'000'000) == 6'666'667);

    check(Budget::Resolution::extent(1920) == 1728 && Budget::Resolution::extent(1200) == 1080);
    check(Budget::Resolution::extent(1365) == 1229 && Budget::Resolution::extent(1) == 1);
    check(Budget::Resolution::extent(1920, Budget::Resolution::rotation) == 1344 &&
          Budget::Resolution::extent(1200, Budget::Resolution::rotation) == 840);
    q = {};
    auto scale = [&](int scene, int mirror, int changes) {
        check(q.resolution.scenePercent() == scene && q.resolution.mirrorPercent() == mirror &&
              q.resolution.changes == changes);
    };
    auto frames = [&](int count, double ms) {
        for (int i = 0; i < count; ++i)
            q.observe(ms);
    };
    for (int i = 0; i < 80; ++i) {
        q.observe(74.);
        frames(4, 16.);
    }
    scale(100, 100, 0);
    frames(23, 18.);
    frames(20, std::numeric_limits<double>::quiet_NaN());
    frames(20, 251.);
    scale(100, 100, 0);
    frames(1, 18.);
    scale(100, 90, 1);
    frames(300, 16.3);
    scale(100, 90, 1);
    frames(11, 22.);
    scale(100, 90, 1);
    frames(1, 22.);
    scale(90, 90, 2);
    frames(500, 23.);
    frames(400, 14.);
    frames(149, 10.);
    scale(90, 90, 2);
    frames(10, 10.);
    scale(100, 90, 3);
    frames(160, 10.);
    scale(100, 100, 4);
    frames(300, 9.);
    scale(100, 100, 4);
    frames(30, 25.);
    scale(90, 90, 6);
    q = {};
    scale(100, 100, 0);
}
