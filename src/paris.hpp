#pragma once
#include "tuileries_path.hpp"
// Local metric frame centred at Lambert-93 (647900, 6862100), +Z south.
// The original disk and the Nation and Canal Saint-Martin corridors are
// preserved. The north cap adds 2.847 km² within the surveyed terrain.
namespace ik {
constexpr V parisCenter(2048, 0, 0);
constexpr double parisRadius = 4000.;
struct CityEdge {
    V outward;
    double gap;
};
// Clockwise in (X,Z). The faces are precomputed so physics ticks only
// need dot products and a single square root outside the polygon.
inline constexpr std::array<V, 10> parisEast{{
    {6230, 0, -1730}, {5520, 0, -1470}, {5660, 0, 1270}, {6170, 0, 1670}, {7640, 0, 1670},
    {7960, 0, 1230}, {8100, 0, -350}, {7990, 0, -900}, {7350, 0, -1520}, {6900, 0, -1660}
}};
inline constexpr double parisRounding = 250.;
// The shared outline seed (5500, -1324) is inside both rounded polygons.
// The furthest northern point is 254 metres inside the surveyed tiles.
inline constexpr std::array<V, 8> parisNorth{{
    {2910, 0, -4360}, {2910, 0, -3380}, {4480, 0, -1230},
    {5580, 0, -1140}, {5520, 0, -2730}, {5120, 0, -3860},
    {4885.925, 0, -4430}, {3150, 0, -4430}
}};
inline constexpr double northRounding = 180.;
template <const auto &vertices> inline CityEdge roundedBoundary(V p, double radius) {
    struct Side {
        V d, normal;
        double scale;
    };
    static const auto sides = [] {
        std::array<Side, vertices.size()> result{};
        for (size_t i = 0; i < result.size(); ++i) {
            const V d = vertices[(i + 1) % vertices.size()] - vertices[i];
            result[i] = {d, V(-d.z, 0, d.x) / horiz(d), 1. / glm::dot(d, d)};
        }
        return result;
    }();
    double farthest = -std::numeric_limits<double>::infinity(), nearest = -farthest;
    V normal{}, delta{};
    for (size_t i = 0; i < sides.size(); ++i) {
        const auto &side = sides[i];
        const V q = p - vertices[i];
        const double plane = glm::dot(q, side.normal);
        if (plane > farthest) {
            farthest = plane;
            normal = side.normal;
        }
        const V r = q - std::clamp(glm::dot(q, side.d) * side.scale, 0., 1.) * side.d;
        const double r2 = glm::dot(r, r);
        if (r2 < nearest) {
            nearest = r2;
            delta = r;
        }
    }
    if (farthest <= 0. || nearest < 1.e-16)
        return {normal, radius - farthest};
    const double m = std::sqrt(nearest);
    return {delta / m, radius - m};
}
// Use one boundary for the safety brake, heading, assisted flight and acro.
// Taking the larger clearance avoids an invisible wall in the overlap.
inline CityEdge parisBoundary(V p) {
    p.y = 0;
    constexpr V a(5650, 0, 676), b(7610, 0, 995);
    const V d = b - a;
    const double t = std::clamp(glm::dot(p - a, d) / glm::dot(d, d), 0., 1.);
    const V main = p - parisCenter, east = p - (a + t * d);
    const double radial = parisRadius - horiz(main), local = 485. - horiz(east);
    CityEdge edge = local > radial ? CityEdge{east, local} : CityEdge{main, radial};
    // Keep both towpaths, the approaches from République and the Louis-Blanc
    // bridge in one continuous area. Even the east rim remains within x=6144.
    const V canal = p - V(5500., 0., std::clamp(p.z, -2780., -1500.));
    const double gap = 604. - horiz(canal);
    if (gap > edge.gap)
        edge = {canal, gap};
    // A separating plane supplies an upper bound on the north cap gap.
    if (std::min({p.x - 2730., 5760. - p.x, -960. - p.z, p.z + 4610.}) > edge.gap) {
        const auto north = roundedBoundary<parisNorth>(p, northRounding);
        if (north.gap > edge.gap)
            edge = north;
    }
    // To the west the supporting plane bounds the extra clearance from above.
    if (p.x - (5520. - parisRounding) <= edge.gap)
        return edge;
    const auto extension = roundedBoundary<parisEast>(p, parisRounding);
    return extension.gap > edge.gap ? extension : edge;
}
constexpr V acrossIena(.703092, 0, .711099), upstream(.711099, 0, -.703092);
// Centre of the surveyed tablier at the second pier, projected back onto the bank.
constexpr V ienaBank = V(95.98, 0, -375.43) + 14.58 * upstream;
constexpr V ienaPier = ienaBank + 62.32 * acrossIena;
constexpr V seinePad = ienaPier - 52. * upstream + 1.20 * up;
// The Seine pad faces a pier. Accept either adjacent opening, but only
// after crossing the bridge in one direction, under the deck and in GPS.
// This optional landmark never advances the 37 beacons or a race clock.
struct IenaCrossing {
    static constexpr double halfSpan = 15.58;
    int entrance = 0;
    bool lifted = false, braked = false;
    double steady = 0.;
    double clearedAt = -1.;
    void sample(V previous, V position, double time) {
        if (clearedAt >= 0.)
            return;
        const V p = position - ienaPier;
        const double along = glm::dot(p, upstream);
        const double lateral = glm::dot(p, acrossIena);
        const int opening = lateral < 0. ? -1 : 1;
        if (along < -16. || std::abs(std::abs(lateral) - halfSpan) > 12. ||
            p.y < .1 || p.y > 7. || (entrance && entrance != opening)) {
            entrance = 0;
            return;
        }
        if (glm::dot(previous - ienaPier, upstream) < -16.)
            entrance = opening;
        if (entrance && along >= 16.) {
            clearedAt = time;
            entrance = 0;
        }
    }
};
constexpr V eiffel(337.05, 7., -156.18);
// Zero-based, appended to preserve the numbered sites in existing profiles.
namespace passage_site {
inline constexpr int grandCerf = 44, bourg = 45, panoramas = 46, jouffroy = 47, verdeau = 48,
                     vivienne = 49, colbert = 50, brady = 51, caire = 52, vero = 53, prado = 54;
}
// Append only. Existing favourite bits, routes and saved pads are stable.
inline constexpr int tunnelPad = 94;
inline constexpr int louvrePad = 60;
constexpr std::array<LaunchSite, tunnelPad + 1> parisSites{{{"PONT D’IÉNA", seinePad, eiffel},
                                                 {"TROCADÉRO", {-116, 390, -602}, eiffel},
                                                 {"TOUR EIFFEL", {337, 44, -156}, ienaPier},
                                                 {"BIR-HAKEIM", {-202, 12, 72}, eiffel},
                                                 {"ÎLE AUX CYGNES", {-644.15, 370, 630.15}, eiffel},
                                                 {"INVALIDES", {1673.00, 390, 32.96}, {1657.75, 38, 212.66}},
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
                                                 {"JARDIN DU LUXEMBOURG", {3457.87478, 390, 1163.91897}, {3459.29993, 19.000, 1132.36187}},
                                                 {"PALAIS D’ANTIN", {1504.91111, 390, -1028.51409}, {1522.90635, 18.100, -1028.92805}},
                                                 {"SAINT-GERVAIS", {4705.50480, 390, 156.10122}, {4722.75173, 19.500, 167.79948}},
                                                 {"SAINT-SULPICE", {3198.26442, 390, 686.57901}, {3236.29750, 22.000, 683.22370}},
                                                 {"TOUR JEAN-SANS-PEUR", {4272.42915, 390, -781.05743}, {4272.05673, 15.700, -792.14245}},
                                                 {"SAINT-GERMAIN-DES-PRÉS", {3204.36731, 390, 326.06957}, {3223.91966, 19.500, 333.66432}},
                                                 {"VAL-DE-GRÂCE", {3739.75455, 390, 1816.83946}, {3776.74615, 44.100, 1829.55251}},
                                                 {"CHAPELLE DE LA SORBONNE", {3863.77711, 390, 950.75587}, {3877.85326, 32.100, 958.79464}},
                                                 {"SAINT-ÉTIENNE-DU-MONT", {4201.75366, 390, 1172.47156}, {4222.08608, 42.500, 1174.34840}},
                                                 {"ARÈNES DE LUTÈCE", {4602.00809, 390, 1345.47807}, {4601.08083, 22.000, 1370.18637}},
                                                 {"PLACE DE LA NATION", {7744.7, 390, 1026.26}, {7769.94, 30, 1003.74}},
                                                 {"PLACE DE LA BASTILLE", {5795.3, 390, 493.44}, {5808.974, 29, 456.467}},
                                                 {"PARVIS DU SACRÉ-CŒUR", {3930.28, 390, -3222.11}, {3040, 40, -110}},
                                                 {"PLACE DU TERTRE", {3757.87, 390, -3267.57}, {3923, 143, -3298}},
                                                 {"CANAL SAINT-MARTIN", {5454.35, 390, -1764.35}, {5440.6, 14., -1772.}},
                                                 {"PASSAGE DU GRAND-CERF", {4306.37, 390, -866.935}, {4311.37, 9.6, -865.31}},
                                                 {"PASSAGE DU BOURG-L’ABBÉ", {4486.55, 390, -814.445}, {4483.55, 9.9, -815.66}},
                                                 {"PASSAGE DES PANORAMAS", {3796.36, 390, -1469.47}, {3797.01, 11.90, -1473.41}},
                                                 {"PASSAGE JOUFFROY", {3827.78, 390, -1632.19}, {3828.79, 12.30, -1635.93}},
                                                 {"PASSAGE VERDEAU", {3874.35, 390, -1854.56}, {3871.52, 7.85, -1852.49}},
                                                 {"GALERIE VIVIENNE", {3643.12, 390, -1007.8}, {3644.31, 11.96, -1011.20}},
                                                 {"GALERIE COLBERT", {3615.166, 390, -1016.848}, {3616.07, 11.72, -1019.29}},
                                                 {"PASSAGE BRADY", {4694.859, 390, -1603.313}, {4697.74, 9.94, -1602.17}},
                                                 {"PASSAGE DU CAIRE", {4326.90, 390, -1212.215}, {4330.22, 13.42, -1213.59}},
                                                 {"GALERIE VÉRO-DODAT", {3655.69, 390, -655.37}, {3666.57, 10.02, -649.42}},
                                                 {"PASSAGE DU PRADO", {4683.43, 390, -1378.44}, {4687.50, 11.02, -1390.15}},
                                                 {"MONTORGUEIL", {4154.31, 390, -737.18}, {4160.52, 10, -766.53}},
                                                 {"RUE MONTMARTRE", {4035.65, 390, -914.86}, {4030.93, 10, -944.62}},
                                                 {"SAINT-EUSTACHE", {4145, 390, -681}, {4126, 10.3, -657}},
                                                 {"PORTE DU LOUVRE", {3919, 390, -598}, {3917, 11., -582}},
                                                 {"PORT DES INVALIDES", {1634, 6, -685.4}, {1660, 3.2, -687.6}},
                                                 {"PORT DU LOUVRE", {2940, 5, -408.2}, {2964.9, 3.1, -395.16}},
                                                 {"PORT DE SOLFÉRINO", {2471, 7, -502.3}, {2497, 3, -487.9}},
                                                 {"PONT ALEXANDRE III", {1824, 6, -690.0}, {1834, 2.8, -706.5}},
                                                 {"RUE RAMBUTEAU", {4413.7, 12, -539.5}, {4382, 8.95, -550.58}},
#include "quais_departs.inc"
#include "quais_departs_nord_sud.inc"
{"TUNNEL DES TUILERIES", tuileries::point(0., 0., 1.4), tuileries::point(8.)},
}};
// One lap around the pier separating spans two and three. The wide turns
// clear the masonry noses and give the pilot a view of the next opening.
inline V seineLap(double t) {
    return ienaPier - (17.5 * sin(t)) * acrossIena - (40. * cos(t)) * upstream + 2. * up;
}
} // namespace ik
