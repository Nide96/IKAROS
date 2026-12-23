#pragma once
// Local metric frame centred at Lambert-93 (647900, 6862100), +Z south.
// The chart is an 8192 m square. Keep a margin even at the boundary.
namespace ik {
constexpr V parisCenter(2048, 0, 0);
constexpr double parisRadius = 4000.;
constexpr V ienaBank(95.98, 0, -375.43), acrossIena(.703092, 0, .711099), upstream(.711099, 0, -.703092);
constexpr V ienaPier = ienaBank + 62.32 * acrossIena;
constexpr V seinePad = ienaPier - 52. * upstream + 1.20 * up;
constexpr V eiffel(337.05, 7., -156.18);
constexpr std::array<LaunchSite, 30> parisSites{{{"PONT D’IÉNA", seinePad, eiffel},
                                                 {"TROCADÉRO", {-116, 390, -602}, eiffel},
                                                 {"TOUR EIFFEL", {337, 44, -156}, ienaPier},
                                                 {"BIR-HAKEIM", {-202, 12, 72}, eiffel},
                                                 {"ÎLE AUX CYGNES", {-644.15, 370, 630.15}, eiffel},
                                                 {"INVALIDES", {1658, 390, 108}, {1657, 0, 212}},
                                                 {"GRAND PALAIS", {1761, 390, -1012}, {1648, 0, -1021}},
                                                 {"CONCORDE", {2262, 390, -882}, {2297, 0, -941}},
                                                 {"MUSÉE D’ORSAY", {2627, 390, -397}, {2686, 0, -323}},
                                                 {"LOUVRE", {3305, 390, -461}, {3374, 0, -436}},
                                                 {"PONT NEUF", {3753.85, 390, -21.85}, {4036, 0, 83}},
                                                 {"NOTRE-DAME", {4266, 390, 411}, {4392, 0, 474}},
                                                 {"PANTHÉON", {4009, 390, 1195}, {4110, 0, 1217}},
                                                 {"OPÉRA GARNIER", {3076, 390, -1555}, {3079, 0, -1664}},
                                                 {"SACRÉ-CŒUR", {3920, 390, -3228}, {3923, 0, -3298}},
                                                 {"MONTPARNASSE", {2337, 390, 1656}, eiffel},
                                                 {"RIVOLI · TUILERIES", {2848, 390, -865}, {2813, 17, -897}},
                                                 {"RUE DU LOUVRE", {3749, 390, -434}, {3758, 20, -492}},
                                                 {"RIVOLI · CHÂTELET", {4128, 390, -223}, {4169, 20, -202}},
                                                 {"ARC DE TRIOMPHE", {422.82, 390, -1866.48}, {392.22, 43, -1881.31}},
                                                 {"LES HALLES", {4018.68, 390, -585.91}, {4174.47, 13, -530.06}},
                                                 {"CENTRE POMPIDOU", {4532.37335, 390, -417.39827}, {4569.65, 17, -385.28}},
                                                 {"SAINTE-CHAPELLE", {4013.72791, 390, 180.46037}, {4043.484, 24, 196.969}},
                                                 {"RÉPUBLIQUE", {5419.06734, 390, -1132.35394}, {5432.001, 17, -1140.94}},
                                                 {"BOURSE DE COMMERCE", {3839.17803, 390, -651.319}, {3887.502, 20, -632.115}},
                                                 {"FONTAINE SAINT-MICHEL", {3946.86447, 390, 431.92483}, {3941.95000, 15.000, 440.39500}},
                                                 {"SAINT-GERMAIN-L’AUXERROIS", {3733.83943, 390, -272.46960}, {3743.83383, 19.500, -270.35714}},
                                                 {"PALAIS-ROYAL · COLONNES", {3459.76490, 390, -707.45778}, {3475.14202, 10.000, -750.64169}},
                                                 {"PALAIS-ROYAL · BASSIN", {3514.60696, 390, -863.02807}, {3521.94402, 8.500, -881.06919}},
                                                 {"JARDIN DU LUXEMBOURG", {3457.87478, 390, 1163.91897}, {3459.29993, 19.000, 1132.36187}}}};
// One lap around the pier separating spans two and three. The wide turns
// clear the masonry noses and give the pilot a view of the next opening.
inline V seineLap(double t) {
    return ienaPier - (17.5 * sin(t)) * acrossIena - (40. * cos(t)) * upstream + 2. * up;
}
} // namespace ik
