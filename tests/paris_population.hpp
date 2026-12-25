#pragma once

// Independent expected counts. An unloaded circuit must fail both the
// contact and the rendering checks, even if its geometry was removed.
namespace paris_population {
inline constexpr int montparnasse = 7 + 6 + 4;
inline constexpr int champs = 258;
inline constexpr int streets = champs + 181 + 81 + 86 + 103 + 154 + 164 + montparnasse;
inline constexpr int promenade = 18 + 4 + 14 + 5 + 12;
inline constexpr int all = streets + promenade;
} // namespace paris_population
