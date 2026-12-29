#pragma once
#include "gpu/facade_benchmark.hpp"

namespace ik::gpu::facades_060 {
using facade_benchmark::Wall;
using facade_benchmark::flyBy;
using facade_benchmark::leadFrames;
using facade_benchmark::passFrames;
using facade_benchmark::framesPerView;
using facade_benchmark::plan;
using facade_benchmark::Camera;
using facade_benchmark::coordinates;
using facade_benchmark::Pass;
inline constexpr Wall sample[] = {
#include "vues_060.inc"
};
inline constexpr facade_benchmark::Series series{sample, "paris060", 10050u, 20050u};

inline void checkVariant(bool after) { facade_benchmark::checkVariant(series, after); }
inline void checkPoses() { facade_benchmark::checkPoses(series); }
template <class Game> void run(Game &g, const std::string &stamp, bool after,
                               facade_benchmark::FlightMemory &memory) {
    facade_benchmark::run(series, g, stamp, after, &memory);
}
} // namespace ik::gpu::facades_060
