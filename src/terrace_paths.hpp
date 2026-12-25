#pragma once
#include "world.hpp"
#include <span>

namespace ik::cafe {
struct ApproachPoint {
    F point;
    float distance;
};
// The common start and chair are exact anchors. Distance is cumulative
// 3-D arc length in metres. Only the last segment is a seated transfer.
#include "terrace_paths.inc"

inline std::span<const ApproachPoint> approach(bool paris, unsigned option = 0) {
    using Path = std::span<const ApproachPoint>;
    if (paris)
        return option ? Path(innocents1) : Path(innocents0);
    return option ? Path(elizabeth1) : Path(elizabeth0);
}
} // namespace ik::cafe
