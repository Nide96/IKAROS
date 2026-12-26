#pragma once
#include "sim.hpp"

namespace ik::street_pads {
// Keep the historic N-key sequence and share the launch geometry with the map.
inline constexpr unsigned dussoubs = 2, palestro = 3, turbigo = 4, louvre = 5;
inline constexpr unsigned panoramas = 6, verdeau = 7;
inline constexpr std::array<unsigned, 8> indices{55, 56, passage_site::grandCerf, passage_site::bourg,
                                                 57, 58, passage_site::panoramas, passage_site::verdeau};
inline constexpr auto pads = [] {
    std::array<LaunchSite, indices.size()> result{};
    for (size_t i = 0; i < indices.size(); ++i)
        result[i] = parisSites[indices[i]];
    return result;
}();
inline void launch(Flight &f, unsigned index) {
    f.launchParis(indices.at(index));
}
} // namespace ik::street_pads
