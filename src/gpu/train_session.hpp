#pragma once
#include "passport.hpp"
#include "train_follow.hpp"

namespace ik::gpu {
struct TrainSession {
    passport::Reward reward;
    train::Mission mission;
    bool enabled = false, waiting = false, reference = false;
    void start(bool active) {
        *this = {};
        enabled = waiting = active;
    }
};
} // namespace ik::gpu
