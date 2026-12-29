// Check the installed Paris meshes, including voids that must remain flyable.
#include "sim.hpp"
#include "mesh.hpp"
#include <iostream>

using namespace ik;
namespace {
struct Frame {
    double x, z, a;
    V at(double u, double v, double y) const {
        return {x + cos(a) * u - sin(a) * v, y, z + sin(a) * u + cos(a) * v};
    }
};
constexpr Frame antin{1546.9, -1029.48, -.023}, gervais{4720.6, 166.34, .596},
    sulpice{3232.95, 683.53, -.121};
constexpr Frame bourgogne{4272.53, -797.12, -1.476}, germain{3225.96, 334.24, .275},
    grace{3807.04, 1842.64, .4078};
constexpr Frame samaritaine{3829.72, -182.95, .3612}, orangerie{2408.4, -750.25, .469},
    chevet{4399.9723, 464.36678, 2.04311323};
constexpr Frame sorbonne{3901.27, 967.55, .3578}, etienne{4220.91, 1174.11, .2}, arenes{4599.24, 1354.1, .2};
constexpr Frame louis{4936.3933, 646.043, .5056}, trinite{3071.27, -2214.89, -1.8439},
    vincent{4559.73, -2378.545, -1.3823}, roch{3107.4905, -870.2663, -.9765},
    prieure{4742.0746, -994.1934, .3614}, nicolas{4688.8135, -935.9731, .3784},
    lorette{3605.705, -2115.815, -1.3242}, laurent{4997.847, -1961.3266, .0269};
constexpr Frame rouge{3133.27, -3010.42, .373}, tertre{3757.87, -3267.57, .2462},
    galette{3490.54, -3368.35, -.455};
constexpr Frame nord{4823.8, -2643.3, .305}, est{5181.3, -2361.8, .37}, lazare{2614, -2163.8, -.165},
    montpar{2213.6, 1784.3, .714}, auster{5566.8, 1683.2, 1.047};
constexpr Frame lafayette{3112, -1848, .102}, brongniart{3786.91, -1336.12, .31195},
    branly{570.6, -441.2, -.4984}, canal{5487, -1680, -.469};
constexpr Frame observatoire{3400.1, 2294.4, .0095}, jussieu{4915.9, 1082.3, .807},
    plantes{4848, 1670.19, -.365}, vosges{5545, 184, .259};
constexpr Frame monceau{1539., -2568., 0.}, batignolles{1709., -3843., -.421}, champ{334.31, -166.92, .7676},
    temple{5234., -784., .58};
constexpr Frame beaugrenelle{-369.4, 739.3, .715}, expo{34.8, 3066, .008}, rex{4241.6, -1471.7, .095},
    ima{4933.9, 918.6, .817}, maillot{-444.4, -2503, .507}, maine{2338.1, 1657.2, -.879};
constexpr Frame arts{3497.5, -150.5, 1.905258060954965}, denis{4616.8223, -1402.1068, .3345},
    martin{4833.7247, -1328.3584, .3493}, quadrige{3158.4474, -517.2013, -1.2355},
    column{2908.925, -1158.165, .5845080537611049}, dauphine{3850, 70, .36};
constexpr Frame augustin{2148.21941, -2128.612974, -.426925},
    bastille{5911.990094, 593.786874, -.5156273755982989}, bourbon{2118.212023, -526.337449, .4563278},
    chaillot{-127.66195, -616.82026, -.7875361660190241}, horloge{4036.420749, 82.938991, .3660883},
    hotel{4591.560791, 84.275093, -1.214578};
constexpr Frame invalides{1657.752927, 212.660589, .0884677}, napoleon{3373.678328, -436.022571, .3662034},
    alexandre{1740.043682, -743.11629, .0881434}, sacre{3923.235661, -3298.348671, -.0689979},
    concorde{2297.910729, -941.399944, .4623974};
} // namespace
int main() try {
    const auto &map = perthMap(true);
    int total = 0, failed = 0;
    auto require = [&](bool ok, const char *why) {
        ++total;
        if (!ok) {
            std::cerr << why << '\n';
            ++failed;
        }
    };
    auto sweep = [&](V from, V to, bool expected, const char *why) {
        for (int rev = 0; rev != 2; ++rev) {
            Surface s;
            bool hit = map.intersects(from, to, V(hull, foot, hull), nullptr, &s);
            if (hit != expected)
                std::cerr << "contact " << hit << " at " << s.point.x << ' ' << s.point.y << ' ' << s.point.z
                          << " • ";
            require(hit == expected, why);
            std::swap(from, to);
        }
    };
    auto level = [&](V p, double tolerance, const char *why) {
        auto top = map.below({p.x, 390, p.z}, 400.);
        const bool ok = top && abs(top.point.y - p.y) < tolerance;
        if (!ok)
            std::cerr << "roof " << top.point.y << " expected " << p.y << " • ";
        require(ok, why);
    };
    level(antin.at(0, 0, 46.15), .41, "Antin lantern");
    level(antin.at(0, 7, 41.57), .67, "Antin central dome");
    for (double sign : {-1., 1.}) {
        level(antin.at(0, sign * 32, 33.60), .32, "Antin gallery ridge");
        level(antin.at(0, sign * 63.1, 38.52), .41, "Antin end cupola");
        sweep(antin.at(30, sign * 64, 25), antin.at(47, sign * 64, 25), false, "Keep both outer courts open");
        sweep(antin.at(-34, sign * 42, 18), antin.at(0, sign * 42, 18), true, "West wing exterior");
    }
    sweep(antin.at(-38, 0, 16), antin.at(-25.65, 0, 16), false, "West entrance recess");
    sweep(antin.at(-25.6, 0, 16), antin.at(-22.8, 0, 16), true, "West entrance doors");
    sweep(gervais.at(-13, 0, 15), gervais.at(0, 0, 15), false, "Saint-Gervais steps");
    sweep(gervais.at(0, 0, 15), gervais.at(5, 0, 15), true, "Saint-Gervais door");
    level(gervais.at(17, 0, 48.64), .33, "Saint-Gervais ridge");
    level(gervais.at(43.6, -7.66, 59.86), .32, "Bell lantern");
    sweep(gervais.at(36, -8, 62), gervais.at(52, -8, 62), false, "Construction shelter removed");
    for (double y : {15., 32.}) {
        for (int j = -3; j <= 3; ++j) {
            double v = 5.22 * j;
            sweep(sulpice.at(-8, v, y), sulpice.at(8.7, v, y), false, "Seven open arches");
            sweep(sulpice.at(8.7, v, y), sulpice.at(12, v, y), true, "Rear loggia wall");
            sweep(sulpice.at(-8, v + 2.61, y), sulpice.at(3.2, v + 2.61, y), true, "Front column");
        }
        sweep(sulpice.at(7.5, -17, y), sulpice.at(7.5, 17, y), false, "Loggia length");
    }
    level(sulpice.at(6.72, -21.04, 78.64), .56, "North bell tower");
    level(sulpice.at(6.72, 21.04, 76.21), .34, "South bell tower");
    level(sulpice.at(32, 0, 50.54), .31, "Saint-Sulpice nave");
    level(bourgogne.at(1., .15, 34.83), .31, "Duke's stair tower");
    sweep(bourgogne.at(-12., 0, 12), bourgogne.at(-6., 0, 12), false, "Keep the courtyard open");
    sweep(bourgogne.at(-6.3, 0, 13), bourgogne.at(-4., 0, 13), true, "Tower masonry");
    level(germain.at(0, 0, 67.14), .22, "Abbey spire");
    level(germain.at(26, 0, 35.96), .21, "Abbey nave");
    sweep(germain.at(-15., 0, 12), germain.at(-6.1, 0, 12), false, "Abbey porch");
    sweep(germain.at(-6.1, 0, 12), germain.at(-4.3, 0, 12), true, "Abbey door");
    level(grace.at(0, 0, 90.36), .22, "Val-de-Grace lantern");
    level(grace.at(-23.3, 0, 54.84), .21, "Val-de-Grace nave");
    sweep(grace.at(-68., 0, 37), grace.at(-44., 0, 37), false, "Courtyard");
    sweep(grace.at(-45., 0, 37), grace.at(-31., 0, 37), true, "Entrance");
    level(sorbonne.at(0, 0, 72.70), .25, "Sorbonne lantern");
    level(sorbonne.at(58.33, -47.27, 66.17), .25, "Observatory roof");
    level(sorbonne.at(0, -29, 19.69), .045, "Court upper level");
    level(sorbonne.at(0, -59, 18.84), .045, "Court lower level");
    for (double sign : {-1., 1.}) {
        level(sorbonne.at(18.9 * sign, -46.57, sign > 0 ? 50.65 : 49.54), .29, "Paired pavilions");
        for (int j = -1; j <= 1; ++j) {
            double v = -46.57 + 3.34 * j;
            sweep(sorbonne.at(7.5 * sign, v, 20.8), sorbonne.at(12. * sign, v, 20.8), false, "Side arcade");
            sweep(sorbonne.at(12. * sign, v, 20.8), sorbonne.at(14. * sign, v, 20.8), true, "Side door");
        }
    }
    for (int j = -2; j <= 2; ++j) {
        double u = 4.95 * j;
        sweep(sorbonne.at(u, -81., 21.), sorbonne.at(u, -54., 21.), false, "Five archways");
        sweep(sorbonne.at(u, -54., 20.55), sorbonne.at(u, -33., 20.55), abs(j) == 2, "Side statue plinths");
        sweep(sorbonne.at(u + 2.475, -80.41, 21.), sorbonne.at(u + 2.475, -76., 21.), true,
              "Masonry between archways");
    }
    sweep(sorbonne.at(-11., -80.47, 21.), sorbonne.at(11., -80.47, 21.), false, "Gallery under north wing");
    sweep(sorbonne.at(0, -34., 23.5), sorbonne.at(0, -14.5, 23.5), false, "Portico");
    sweep(sorbonne.at(0, -15., 23.5), sorbonne.at(0, -11., 23.5), true, "Chapel entry");
    level(etienne.at(12.34, -6.39, 85.06), .28, "Bell cap");
    level(etienne.at(34.13, 41.28, 71.75), .27, "Clovis parapet");
    level(etienne.at(22., 0, 62.98), .27, "Abbey ridge");
    sweep(etienne.at(-9, 0, 33), etienne.at(0, 0, 33), false, "Clear western steps");
    sweep(etienne.at(0, 0, 33), etienne.at(3, 0, 33), true, "Central door");
    level(arenes.at(0., 0., 18.17), .065, "Sand at survey point");
    level(arenes.at(4., -9., 18.0), .065, "Centre of sloping sand");
    for (int i = 0; i < 36; ++i) {
        double t = i * glm::radians(10.);
        V c = arenes.at(4., -9., 19.46);
        auto p = arenes.at(4. + 18. * cos(t), -9. + 18. * sin(t), 19.46);
        sweep(c, p, false, "Unobstructed arena");
        // A short ray starting just above the ground ignores tree crowns.
        for (int r = 4; r <= 42; r += 2) {
            auto point = arenes.at(4. + r * cos(t), -9. + r * sin(t), 29.);
            const auto below = map.below(point, 13.2);
            require(below && below.point.y > 16., "Continuous arena surface");
        }
    }
    sweep(arenes.at(10.05, 13.58, 19.45), arenes.at(11.31, 18.27, 19.45), true, "Arena wall");
    sweep(arenes.at(20.33, 9.13, 19.66), arenes.at(24.61, 13.89, 19.66), false, "East ramp");
    sweep(arenes.at(-5.72, -28.94, 19.66), arenes.at(-8.53, -34.69, 19.66), false, "North ramp");
    for (double angle : {75., 215.}) {
        const double t = glm::radians(angle), r = angle == 75. ? 27.37 : 25.075;
        const double rise = angle == 75. ? .354 : .407, depth = angle == 75. ? .931 : .859;
        for (int k = 0; k < (angle == 75. ? 9 : 10); ++k) {
            const auto d = r + 2.06 + (k + .5) * depth;
            level(arenes.at(4. + d * cos(t), -9. + d * sin(t), 20.6 + rise * (k + 1)), .11, "Bleacher tread");
        }
    }
    level(samaritaine.at(0., -23., 47.26), .17, "Samaritaine rooftop");
    level(samaritaine.at(0., -50.32, 41.93), .23, "Jourdain glass roof");
    level(samaritaine.at(0., -85., 17.82), .12, "First light court");
    level(samaritaine.at(0., -141., 13.62), .1, "Rivoli light court");
    sweep(samaritaine.at(0., -85., 54.), samaritaine.at(0., -85., 18.5), false, "Keep light court open");
    sweep(samaritaine.at(0., -140., 52.), samaritaine.at(0., -140., 14.1), false, "Rivoli roof opening");
    sweep(samaritaine.at(0., 8., 18.), samaritaine.at(0., -1., 18.), true, "Seine elevation");
    sweep(samaritaine.at(0., -170., 21.), samaritaine.at(0., -155., 21.), true, "Rivoli glass");
    sweep(samaritaine.at(-16., -118., 22.), samaritaine.at(13., -119., 22.), false, "Rue Baillet");
    level(orangerie.at(0., 0., 23.48), .17, "Orangerie glass roof");
    for (double s : {-1., 1.}) {
        sweep(orangerie.at(59. * s, 0., 13.), orangerie.at(51. * s, 0., 13.), false,
              "Room before the recessed door");
        sweep(orangerie.at(51. * s, 0., 13.), orangerie.at(49. * s, 0., 13.), true, "Orangerie door");
        sweep(orangerie.at(57. * s, 2.91, 13.), orangerie.at(50.9 * s, 2.91, 13.), true, "Twin columns");
        sweep(orangerie.at(-29., 10. * s, 14.), orangerie.at(29., 10. * s, 14.), false, "Terrace path");
        sweep(orangerie.at(0., 9.36 * s, 14.), orangerie.at(0., 5.77 * s, 14.), true, "Orangerie wings");
    }
    for (int k = -4; k <= 4; k++) {
        const double a = glm::radians(k * 22.5);
        auto radial = [&](double r, double y) { return chevet.at(r * sin(a), -43.41 - r * cos(a), y); };
        sweep(radial(28., 15.), radial(20., 15.), true, "Chevet masonry");
        sweep(radial(15.7, 40.), radial(15.7, 26.), true, "Chevet flying buttress");
        if (k != 4) {
            double b = a + glm::radians(11.25);
            auto bay = [&](double r, double y) { return chevet.at(r * sin(b), -43.41 - r * cos(b), y); };
            sweep(bay(14., 42.), bay(14., 28.), false, "Between the buttresses");
            sweep(bay(13., 33.), bay(7., 33.), true, "Clerestory glass");
            sweep(bay(26., 14.), bay(20.93, 14.), true, "Radiating chapel");
        }
    }

    level(louis.at(14., 0., 36.43), .24, "Ile Saint-Louis nave");
    level(louis.at(43., 0., 38.83), .24, "Ile Saint-Louis choir");
    sweep(louis.at(1.86, -21., 26.), louis.at(1.86, -12.1, 26.), true, "Clock tower");
    sweep(louis.at(-7., -17.41, 12.), louis.at(23., -17.41, 12.), false, "Rue Saint-Louis en l'Île");
    level(trinite.at(26., 0., 41.38), .23, "Trinity roof");
    sweep(trinite.at(-10., 0., 55.), trinite.at(9., 0., 55.), true, "Trinity clock");
    sweep(trinite.at(-10., 0., 76.), trinite.at(9., 0., 76.), false, "No temporary roof above Trinity");
    for (double z : {-8.32, 0., 8.32}) {
        sweep(trinite.at(-7., z, 13.), trinite.at(3.21, z, 13.), false, "Open Trinity porch");
        sweep(trinite.at(3.21, z, 13.), trinite.at(5., z, 13.), true, "Trinity doors");
    }
    sweep(trinite.at(1., -17., 14.), trinite.at(1., 17., 14.), false, "Across the three bays");
    level(vincent.at(47., 0., 56.84), .21, "Vincent nave");
    for (double s : {-1., 1.}) {
        level(vincent.at(16.56, 14.64 * s, 69.02), .17, "Vincent twin towers");
        sweep(vincent.at(-3., s * 1.932, 32.), vincent.at(2.4, s * 1.932, 32.), true, "Vincent Ionic column");
        sweep(lorette.at(-2., s * 1.85, 13.), lorette.at(3.2, s * 1.85, 13.), true, "Lorette column");
    }
    sweep(vincent.at(-5., 0., 32.), vincent.at(11.9, 0., 32.), false, "Vincent entrance");
    sweep(vincent.at(4., -16., 32.), vincent.at(4., 16., 32.), false, "Vincent colonnade");
    level(roch.at(28., 0., 38.22), .23, "Saint-Roch nave");
    level(roch.at(47.43, 11., 38.18), .27, "Saint-Roch crossing");
    level(roch.at(94.29, .34, 43.72), 1.04, "Virgin's chapel");
    sweep(roch.at(-7., 0., 12.), roch.at(3.5, 0., 12.), false, "Saint-Roch steps");
    sweep(roch.at(3.5, 0., 12.), roch.at(6., 0., 12.), true, "Saint-Roch portal");
    level(prieure.at(18., 0., 38.2), .24, "Priory roof");
    level(prieure.at(24., -31., 7.25), 1.18, "Open museum courtyard");
    sweep(prieure.at(24., -31., 43.), prieure.at(24., -31., 8.5), false, "Uncovered museum courtyard");
    sweep(prieure.at(80., 1., 14.), prieure.at(71., 1., 14.), true, "Priory apse");
    level(nicolas.at(32., 0., 33.9), .24, "Nicolas nave");
    sweep(nicolas.at(8.42, 19., 31.), nicolas.at(8.42, 8., 31.), true, "Nicolas bell tower");
    level(lorette.at(37., 0., 27.69), .23, "Lorette gable");
    sweep(lorette.at(-4., 0., 12.), lorette.at(5., 0., 12.), false, "Lorette portico");
    sweep(lorette.at(5., 0., 12.), lorette.at(9., 0., 12.), true, "Lorette door");
    level(laurent.at(16., 0., 39.85), .21, "Saint-Laurent high nave");
    level(laurent.at(31., 0., 34.59), .24, "Saint-Laurent low nave");
    sweep(laurent.at(9., -5., 48.), laurent.at(9., 5., 48.), true, "Saint-Laurent spire");

    // Check open railway halls both ways. Flying over a terminal stop
    // must not hit one of the Haussmann blocks in the original street mesh.
    level(nord.at(-7.65, 27., 57.96), .33, "Nord ridge");
    sweep(nord.at(-7., -116., 35.), nord.at(-7., 77., 35.), false, "Nord free corridor");
    sweep(nord.at(-7., 71., 33.), nord.at(-7., 85., 33.), true, "Nord concourse");
    level(est.at(-59.94, 201., 41.97), .33, "Est west roof");
    level(est.at(54.92, 201., 43.55), .33, "Est east roof");
    sweep(est.at(3.21, -74., 21.14), est.at(3.21, 126., 21.14), false, "Est under canopy");
    sweep(est.at(5., 230.93, 21.64), est.at(-63., 230.93, 21.64), false, "Est covered arcade");
    sweep(est.at(3., 127., 21.6), est.at(3., 146., 21.6), true, "Est concourse");
    sweep(lazare.at(-97., -122., 17.54), lazare.at(-53., -16., 17.54), false, "Saint-Lazare fans");
    sweep(lazare.at(-12., 58., 9.35), lazare.at(6., 58., 9.35), false, "Hotel bridge underneath");
    sweep(lazare.at(-12., 58., 14.1), lazare.at(6., 58., 14.1), true, "Hotel bridge span");
    level(montpar.at(-16., 12., 90.36), .27, "Montparnasse head building");
    sweep(montpar.at(4., 27., 36.8), montpar.at(4., 233., 36.8), false, "Tracks below park");
    sweep(montpar.at(4., 97., 36.), montpar.at(4., 97., 45.), true, "Garden slab");
    sweep(montpar.at(4., 84., 44.2), montpar.at(4., 142., 44.2), false, "Garden walk");
    level(auster.at(48., 14.91, 36.71), .38, "Austerlitz restored ridge");
    sweep(auster.at(-88., 11.14, 13.23), auster.at(171., 11.14, 13.23), false, "Austerlitz train hall");
    sweep(auster.at(-7., 5.11, 12.41), auster.at(-7., 5.11, 18.42), true, "Crossing metro deck");
    sweep(auster.at(-7., -58., 19.81), auster.at(-7., 11., 19.81), false, "Above metro line");

    level(lafayette.at(-3.15, 10.76, 50.18), .18, "Lafayette lantern");
    level(lafayette.at(-3.15, 20.76, 41.83), .54, "Lafayette glass cone");
    sweep(lafayette.at(7.21, 29., 40.34), lafayette.at(34., 29., 40.34), false, "Terrace east aisle");
    level(brongniart.at(0., -20.56, 40.71), .24, "Bourse north lantern");
    level(brongniart.at(0., 20.56, 40.61), .24, "Bourse south lantern");
    for (double sign : {-1., 1.}) {
        sweep(brongniart.at(sign * 31., -19., 16.), brongniart.at(sign * 31., 19., 16.), false,
              "Bourse peristyle");
        for (int i = 0; i < 14; ++i) {
            double v = -23.32 + i * (46.64 / 13);
            sweep(brongniart.at(sign * 37., v, 15.4), brongniart.at(sign * 31., v, 15.4), true,
                  "Bourse column");
            if (i != 13)
                sweep(brongniart.at(sign * 37., v + 1.79, 15.4), brongniart.at(sign * 31., v + 1.79, 15.4),
                      false, "Bourse intercolumniation");
        }
    }
    sweep(branly.at(-19., -3., 9.), branly.at(-14., -3., 9.), true, "Branly rotunda");
    sweep(branly.at(-14., -3., 9.), branly.at(32., -3., 9.), false, "Branly undercroft");
    sweep(branly.at(-7., -30., 16.8), branly.at(-7., -19., 16.8), true, "Branly suspended bay");
    sweep(branly.at(0., -1., 9.), branly.at(0., -1., 15.), true, "Branly underside");
    for (auto sample : std::array<std::pair<double, double>, 4>{
             {{-212., 12.72}, {-174., 12.72}, {-122., 9.84}, {35., 6.97}}}) {
        auto wet = map.below(canal.at(0., sample.first, sample.second + 1.7), 2.1);
        require(wet.kind == Site::Pool && abs(wet.point.y - sample.second) < .022, "Canal lock pool");
    }
    for (double z : {-198.73, -142.17, -83.66}) {
        auto y = z < -145. ? 13.3 : z < -94. ? 10.33 : 8.82;
        sweep(canal.at(1.34, z - 1.6, y), canal.at(1.34, z + .65, y), true, "Timber lock gate");
    }
    for (auto sample : std::array<std::pair<double, double>, 4>{
             {{-196.04, 18.89}, {-103.16, 15.07}, {-89.66, 9.82}, {72.19, 13.19}}}) {
        level(canal.at(.21, sample.first, sample.second), .14, "Canal crossing");
    }
    sweep(canal.at(.5, 43., 9.2), canal.at(.5, 106., 9.2), false, "Low bridge pass");
    sweep(canal.at(1., -211., 15.4), canal.at(1., -169., 15.4), false, "Upstream footbridge");
    sweep(canal.at(0., -119., 12.2), canal.at(0., -98., 12.2), false, "Lower chamber bridge");

    level(observatoire.at(18.16, 9.33, 70.44), .23, "Large observation dome");
    level(observatoire.at(-11.63, -5.17, 63.83), .25, "Small observation dome");
    sweep(observatoire.at(18, 19, 66), observatoire.at(18, 8, 66), true, "Eastern telescope casing");
    level(jussieu.at(-31.0, 128, 100.82), .19, "Zamansky tower");
    sweep(jussieu.at(-49, 92, 14), jussieu.at(-49, 63, 14), false, "Jussieu stilt passage");
    sweep(jussieu.at(-49, 77, 14), jussieu.at(-49, 77, 18), true, "Jussieu soffit");
    sweep(jussieu.at(-54, 128, 32), jussieu.at(-34, 128, 32), true, "Zamansky west corner");
    level(plantes.at(-2.12, 12, 41.51), .32, "Glazed roof of the museum");
    level(plantes.at(111, -66.95, 27.92), .29, "Greenhouse ridge");
    sweep(plantes.at(98, 6, 12), plantes.at(343, 6, 9), false, "Keep the axial promenade open");
    for (double z : {-76.69, 70.25}) {
        sweep(vosges.at(-63, z, 10.64), vosges.at(64, z, 10.64), false, "Arcade gallery");
        sweep(vosges.at(1.38, z, 10.64), vosges.at(1.38, z, 17), true, "Vault above gallery");
    }
    for (double x : {-71.63, 74.18})
        sweep(vosges.at(x, -61, 10.65), vosges.at(x, 62, 10.65), false, "Side gallery");
    sweep(vosges.at(1.38, 51, 10.89), vosges.at(1.38, 92, 10.89), false, "King's entrance");
    sweep(vosges.at(1.38, -59, 10.89), vosges.at(1.38, -99, 10.89), false, "Queen's entrance");
    // Both carriage gates run north/south. The separate street along the
    // northern edge of the square must stay open right up to the roofline.
    for (double y : {9.8, 11.6, 18., 26.}) {
        for (double offset : {-1.25, 0., 1.25}) {
            V west = vosges.at(-58.5, -66.3 + offset, y);
            V east = vosges.at(62.2, -67.6 + offset, y);
            sweep(vosges.at(-95.7, -67.9 + offset, y), west, false, "Rue des Francs-Bourgeois");
            sweep(west, east, false, "Place des Vosges east-west crossing");
            sweep(east, vosges.at(113., -69.9 + offset, y), false, "Rue du Pas-de-la-Mule");
        }
    }
    for (double x : {-71.63, 74.18})
        sweep(vosges.at(x, -70, 10.65), vosges.at(x, -57, 10.65), false, "Side arcade entrance");
    for (double x : {-71.34, 74.10}) {
        sweep(vosges.at(x, -69, 10.65), vosges.at(x, -76.7, 10.65), false, "North corner arch");
        sweep(vosges.at(x, -76.7, 10.65), vosges.at(1.38, -76.7, 10.65), false, "North corner walk");
    }
    for (double x : {-75., 78.})
        sweep(vosges.at(x, -68, 11), vosges.at(x, -58, 11), true, "Corner building behind arcade");
    sweep(vosges.at(1.38, 2.1, 11.3), vosges.at(1.38, -4.3, 11.3), true, "Louis XIII pedestal");

    auto gardenWater = [&](V p) {
        auto wet = map.below(p + V(0., 1.23, 0.), 1.77);
        if (wet.kind != Site::Pool || abs(wet.point.y - p.y) > .022)
            std::cerr << "garden contact " << wet.point.y << " at " << p.x << " " << p.z << " • ";
        require(wet.kind == Site::Pool && abs(wet.point.y - p.y) < .022, "Garden pond");
    };
    gardenWater(monceau.at(17, -14, 17.88));
    gardenWater(monceau.at(-32, 34.26, 17.88));
    gardenWater(batignolles.at(-8, -44, 9.90));
    gardenWater(batignolles.at(33, 6, 9.91));
    gardenWater(batignolles.at(61, 24, 9.90));
    gardenWater(champ.at(-2, 97, 5.13));
    gardenWater(champ.at(10, -88, 5.12));
    gardenWater(temple.at(3.21, 3.54, 6.74));
    level(monceau.at(-38.55, 35.9, 20.91), .15, "Monceau bridge deck");
    sweep(monceau.at(-45.2, 37.56, 18.86), monceau.at(-29, 33.51, 18.86), false, "Keep Monceau stream clear");
    sweep(monceau.at(-38.55, 35.9, 18.86), monceau.at(-38.55, 35.9, 21.5), true, "Stone arch at Monceau");
    sweep(temple.at(-41., 8.62, 10.22), temple.at(-24., 8.62, 10.22), false, "Octagonal bandstand");
    sweep(temple.at(-33.52, 8.62, 10.22), temple.at(-33.52, 8.62, 14.58), true, "Bandstand canopy");
    sweep(champ.at(107, 7.2, 8.14), champ.at(286, 7.2, 9.68), false, "Champ-de-Mars north lawn");

    level(beaugrenelle.at(15, 69, 100.43), .25, "Beaugrenelle south tower");
    level(beaugrenelle.at(40, -84, 140.41), .12, "Grenelle chimney lip");
    sweep(beaugrenelle.at(26, -84, 126.), beaugrenelle.at(46, -84, 126.), true, "District heating chimney");
    sweep(beaugrenelle.at(-10, 5, 16.), beaugrenelle.at(9, 5, 16.), false, "Pedestrian walk");
    level(expo.at(0, 0, 41.28), .15, "Pavilion 6 roof light");
    sweep(expo.at(-19, -76, 39.), expo.at(-19, -76, 48.), true, "Entrance roof");
    level(rex.at(11.26, -11.48, 43.98), .16, "Rex rotunda");
    sweep(rex.at(11.26, -21., 46.), rex.at(11.26, -4., 46.), true, "Rex sign");
    sweep(rex.at(22., -28., 20.), rex.at(22., -9., 20.), false, "Cinema corner");
    sweep(ima.at(-7., 21., 24.), ima.at(-7., 15., 24.), true, "IMA modules");
    sweep(ima.at(-30., 19., 24.), ima.at(26., 19., 24.), false, "IMA parvis");
    level(maillot.at(-5.13, -106.38, 140.62), .15, "Porte Maillot hotel equipment");
    level(maillot.at(0, -105, 139.82), .15, "Porte Maillot terrace");
    sweep(maillot.at(1., -136., 123.), maillot.at(1., -86., 123.), true, "Hotel walls");
    sweep(maillot.at(2., -85., 79.), maillot.at(2., -32., 79.), false, "Gap between hotel and palace");
    // The survey separates the maintenance roof (231.19) from the much
    // smaller public deck. No ghost barrier or old central aerial.
    level(maine.at(2, -14, 231.19), .035, "Montparnasse maintenance roof");
    level(maine.at(0, 0, 234.612), .022, "Montparnasse blue disc");
    level(maine.at(9.116, 1.271, 234.59), .022, "Montparnasse terrace boards");
    level(maine.at(-17, 2.24, 237.34), .14, "Montparnasse pavilion");
    sweep(maine.at(0., 19., 236.69), maine.at(0., 13., 236.69), false, "Montparnasse outer walkway");
    for (double side : {-1., 1.}) {
        for (double along : {-8.17, .42, 10.71}) {
            sweep(maine.at(along, side * 13., 236.69), maine.at(along, side * 7.98, 236.69), true,
                  "Montparnasse glass railing");
        }
        sweep(maine.at(side * 23., -4.11, 236.19), maine.at(side * 18.88, -4.11, 236.19), true,
              "Montparnasse end screen");
        sweep(maine.at(0., side * 23., 132.14), maine.at(0., side * 14., 132.14), true,
              "Montparnasse glazed facade");
        sweep(maine.at(0., side * 23., 132.14), maine.at(0., side * 20.89, 132.14), false,
              "Montparnasse clear facade approach");
    }
    sweep(maine.at(-11., -.36, 235.13), maine.at(11., -.36, 235.13), false, "Clear former aerial");
    sweep(maine.at(-19., -5., 235.26), maine.at(19., -5., 235.26), false, "Free viewing gallery");
    sweep(maine.at(-13., 2., 235.49), maine.at(-15., 2., 235.49), true, "Pavilion doors");
    {
        Flight roof;
        roof.launchParis(15);
        auto p = roof.a.p;
        require(abs(p.y - 234.69) < .06, "Montparnasse departure on blue disc");
        sweep(p + .45 * up, p + 18. * up, false, "Open departure on Montparnasse");
        for (int j = 0; j < 480; ++j)
            roof.tick({.52, 0, 0, 0});
        require(!roof.crashed && roof.started && !roof.grounded, "Montparnasse takeoff");
    }
    sweep(maine.at(-22., 0., 237.67), maine.at(22., 0., 237.67), false, "Terrace clearance");

    // At 7 m a drone clears the iron soffit through the centre of all
    // seven spans. At 2 m the stone cutwaters separate those same lanes.
    const double pitch = std::hypot(49., 141.) / 7;
    for (int span = -3; span <= 3; ++span) {
        for (double y : {1.24, 4.35, 6.81})
            sweep(arts.at(span * pitch, -7.3, y), arts.at(span * pitch, 7.3, y), false,
                  "Pont des Arts through passage");
        sweep(arts.at(span * pitch, -2., 6.57), arts.at(span * pitch, -2., 10.04), true,
              "Pont des Arts deck");
        if (span < 3)
            sweep(arts.at((span + .5) * pitch, -8., 1.93), arts.at((span + .5) * pitch, 8., 1.93), true,
                  "Pont des Arts pier");
    }
    for (double side : {-1., 1.}) {
        sweep(arts.at(-72, side * 3.27, 9.45), arts.at(72, side * 3.27, 9.45), false, "Clear half deck");
        level(arts.at(0, side * 2.7, 8.69), .04, "Wooden footway");
    }
    auto gate = [&](Frame frame, double w, double b, double h) {
        for (double u : {-w, 0., w}) {
            sweep(frame.at(u, -6.27, b + 1.81), frame.at(u, 6.27, b + 1.81), false,
                  "Open side and central arch");
            sweep(frame.at(u, 0., b + 1.81), frame.at(u, 0., h + 4.), true, "Arch soffit");
        }
        sweep(frame.at(w * .66, -6.27, b + 1.72), frame.at(w * .66, 6.27, b + 1.72), true, "Gate pier");
    };
    gate(denis, 8.98, 9.1, 34.46);
    gate(martin, 5.91, 8.77, 25.8);
    gate(quadrige, 7.41, 8.45, 23.1);
    level(denis.at(4., 0., 34.46), .08, "Porte Saint-Denis attic");
    level(martin.at(-4., 0., 25.8), .08, "Porte Saint-Martin attic");
    level(quadrige.at(0., -1.92, 27.7), .32, "Carrousel charioteer");
    for (double u : {-2.32, -.786, .786, 2.32})
        sweep(quadrige.at(u, -2.62, 25.39), quadrige.at(u, 2.62, 25.39), true, "Four bronze horses");
    sweep(quadrige.at(-.23, -1., 28.74), quadrige.at(.56, 2., 28.74), false,
          "Overflight above the bronze group");
    level(column.at(0, 0, 50.31), .19, "Vendome column height");
    sweep(column.at(2.6, -4, 23.48), column.at(2.6, 4, 23.48), false, "Clear orbit around column");
    sweep(column.at(0., -64., 10.13), column.at(0., -77., 10.13), false, "North entrance to Vendome");
    sweep(column.at(0., 62., 10.13), column.at(0., 74., 10.13), false, "South entrance to Vendome");
    sweep(dauphine.at(-85, -28.36, 13.), dauphine.at(-57, -21.7, 13.), false, "Pont Neuf gatehouses");
    sweep(dauphine.at(-72., -25, 17.), dauphine.at(-72., -37, 17.), true, "North pavilion");
    sweep(dauphine.at(-77., -26, 17.), dauphine.at(-77., -16, 17.), true, "South pavilion");

    level(augustin.at(.01, 38.04, 48.15), .13, "Saint-Augustin front cross");
    sweep(augustin.at(0, 43.32, 31.76), augustin.at(0, 37.88, 31.76), true, "Rosace");
    sweep(augustin.at(-6, 40.31, 21), augustin.at(6, 40.31, 21), false, "Outside the apostles");
    require(map.cells.at(3).levels.back() == 3 * (24571 - 128 - 31 * 15 - (23846 - 13609)),
            "July pedestal and shaft replaced exactly once");
    constexpr Frame port{5808.974, 456.467, .300};
    level(port.at(9, 102.8, 11.01), .036, "Arsenal upper landing");
    level(port.at(9, 114.1, 7.504), .036, "Arsenal lower landing");
    level(port.at(9, 124.7, 3.852), .036, "Arsenal quay");
    level(port.at(0, 128.8, 12.009), .04, "Bastille station canopy");
    for (double z : {111., 135., 174., 257., 366., 535., 655.}) {
        auto water = map.below(port.at(z > 144. ? -13. : 0., z, 5.), 3.);
        require(water.kind == Site::Pool && abs(water.point.y - 2.598) < .02, "Arsenal water level");
    }
    sweep(port.at(0, 106, 4.74), port.at(0, 175, 4.74), false, "Line 1 waterway");
    sweep(port.at(11.13, 124.95, 4.92), port.at(11.13, 145., 4.92), false, "Line 1 foot passage");
    sweep(port.at(0, 128., 5.41), port.at(0, 128., 8.53), true, "Line 1 deck");
    sweep(port.at(0, 111., 4.7), port.at(0, 102., 4.7), true, "Canal tunnel end");
    sweep(port.at(11.8, 0, 13.04), port.at(17.3, 0, 13.04), true, "July enclosure");
    sweep(port.at(0, 0, 41), port.at(4, 0, 41), true, "July bronze shaft");
    // Cross both faces. Starting inside a hollow casting only tests its back face.
    sweep(port.at(-1.2, 0, 57.154), port.at(1.2, 0, 57.154), true, "Gilt sphere");
    level(port.at(.41, 0, 57.71), .033, "July gilded globe");

    constexpr Frame nation{7769.94, 1003.74, .139}, throne{7956.66, 1030.54, .139};
    level(nation.at(0, 0, 36.14), .16, "Triomphe de la Republique");
    level({7959.47, 63.04, 1010.28}, .21, "Saint Louis");
    level({7953.86, 63.04, 1050.79}, .21, "Philippe Auguste");
    level({7967.8, 44.91, 1084.145}, .061, "South pavilion");
    level({7982.41, 45.01, 982.01}, .061, "North pavilion");
    for (const auto &stairs : {Frame{7702.44, 1042.68, 1.26}, Frame{7713.3, 1069.8, .889}}) {
        auto down = map.below(stairs.at(-.72, -1.7, 24.5), 4.);
        auto upper = map.below(stairs.at(-.72, 2.1, 24.5), 4.);
        require(down.supports() && upper.supports() && abs(upper.point.y-down.point.y-1.824)<.035,
                "Guimard opening below street level");
    }
    sweep(nation.at(-9, 0, 27.1), nation.at(1, 0, 27.1), true, "Chariot");
    sweep(nation.at(-7, 0, 37.), nation.at(6, 0, 37.), false, "Above Marianne");
    sweep(throne.at(-41, 0, 29.), throne.at(45, 0, 29.), false, "Between the two gates");
    for (double sign : {-1., 1.})
        sweep(throne.at(-10, sign*20.45, 47.), throne.at(10, sign*20.45, 47.), true, "Fluted shaft");
    level(bastille.at(5.31, -104.72, 10.61), .129, "Clear the old Opera ramp");
    level(bastille.at(2, -88.63, 34.243), .07, "Opera canopy");
    auto landing = map.below(bastille.at(2, -88.63, 16.3), 2.);
    require(landing && abs(landing.point.y - 14.776) < .07, "Opera upper landing under canopy");
    sweep(bastille.at(1.11, -112, 11.67), bastille.at(1.11, -102.58, 11.67), false, "Opera apron");
    sweep(bastille.at(1.11, -104, 12), bastille.at(1.11, -90.46, 12), true, "Opera risers");
    sweep(bastille.at(-34, -170.26, 17.1), bastille.at(-21.91, -170.26, 17.1), true, "July pedestal");
    level(bourbon.at(-17.42, -23.78, 30.99), .17, "Chamber roof");
    level(bourbon.at(-6, 19.5, 6.27), .10, "Assembly courtyard");
    sweep(bourbon.at(-12.2, 18.43, 11.21), bourbon.at(1.381, 14.24, 11.21), false,
          "Assembly portico clearance");
    require(map.cells.at(5).levels.back() == 3 * (12628 - 864), "Replace the eight coarse figures");
    require(map.cells.at(9).levels.back() == 3 * (17788 - 508), "Replace the old clock");
    for (double sign : {-1., 1.}) {
        sweep(chaillot.at(sign * 8., -6., 36.3), chaillot.at(sign * 8., 57., 36.3), false,
              "Chaillot central gap");
        sweep(chaillot.at(sign * 44.992, 66.09, 36.), chaillot.at(sign * 44.992, 66.09, 33.7), true,
              "Chaillot handrail");
        level(hotel.at(sign * 33.1, -.8, 8.04), .08, "Hotel de Ville courts");
        sweep(hotel.at(sign * 33.1, -.8, 53), hotel.at(sign * 33.1, -.8, 8.69), false,
              "Open city hall courts");
        sweep(hotel.at(sign * 28, -3, 19), hotel.at(sign * 10, -3, 19), true, "City hall dividing wing");
    }
    sweep(chaillot.at(15.6, 32, 37.24), chaillot.at(15.6, 39, 37.24), true, "Gilded figure");
    sweep(horloge.at(106, -10.04, 15.23), horloge.at(99.22, -10.04, 15.23), false, "Clock view");
    sweep(horloge.at(99.22, -10.04, 15.23), horloge.at(97.79, -10.04, 15.23), true, "Clock face");
    level(horloge.at(53.15, 23, 37.15), .31, "Palais de Justice glazing");
    level(hotel.at(.94, -4, 23.91), .13, "Town hall skylight");
    level(hotel.at(-64, 34.67, 45.52), .18, "Lobau pavilion");
    level(hotel.at(11.02, -63.72, 7.99), .09, "Forecourt paving");

    // The entrance and the two covered sides must allow actual low passes.
    sweep(invalides.at(-.69, -234, 14), invalides.at(-.69, -125, 14), false, "Invalides entrance axis");
    for (double sign : {-1., 1.}) {
        sweep(invalides.at(-.69 + sign * 34.249, -187, 14), invalides.at(-.69 + sign * 34.249, -136, 14),
              false, "Invalides open gallery");
        sweep(invalides.at(-.69 + sign * 25.55, -160.044, 14),
              invalides.at(-.69 + sign * 35.68, -160.044, 14), false, "Invalides middle arch");
        sweep(invalides.at(-.69 + sign * 34.249, -160.044, 16.9),
              invalides.at(-.69 + sign * 34.249, -160.044, 20.2), true, "Invalides gallery floor");
        for (int i = 0; i < 21; ++i) {
            const double z = -211.527 + (i + .5) * (211.527 - 108.561) / 21;
            sweep(invalides.at(-.69 + sign * 28., z, 13.4), invalides.at(-.69 + sign * 34.28, z, 13.4), false,
                  "Invalides arch bay");
        }
        level(napoleon.at(1, sign * 72.55, 52.7), .57, "Louvre central pavilion roof");
        for (double end : {-1., 1.})
            level(napoleon.at(end * 77.74, sign * 72.55, 47.02), .56, "Louvre corner roof");
    }
    level(invalides.at(-.69, -160, 10.81), .04, "Cour d'honneur");
    level(napoleon.at(0, 0, 28.39), 1.2, "Louvre pyramid peak");
    sweep(napoleon.at(1, -58, 11), napoleon.at(1, -124, 11), false, "Richelieu passage");
    sweep(napoleon.at(120, 0, 11), napoleon.at(160, 0, 11), false, "Cour Carree entrance");
    require(map.cells.at(21).levels.back() == 3 * (50156 - 1264 - 240 - 144 - 288),
            "Keep the bridge, replace its four sculpted groups");
    for (auto approach : {alexandre.at(-24.4, 70, 17.), alexandre.at(24., 65., 17.)})
        sweep(approach - 6. * up, approach + 14. * up, false, "Open air at the south abutment");
    // The two street levels must coexist. Walk the instrumented road in
    // both directions through the former 1.5 m depression on each bank.
    for (double u : {-7.5, 0., 6.5}) {
        double previous = 0.;
        for (int i = -148; i <= 148; ++i) {
            double z = .89 + .5 * i;
            auto hit = map.below(alexandre.at(u, z, 10.05), 4.);
            require(hit.kind == Site::Deck && hit.point.y >= 7.78 && hit.point.y <= 9.02 &&
                        hit.normal.y > .995,
                    "Alexandre III continuous asphalt");
            if (previous > 0.)
                require(abs(hit.point.y - previous) < .026, "Alexandre III deck slope");
            previous = hit.point.y;
        }
    }
    for (double z : {-65.837, 62.842}) {
        for (double dz : {-1.865, 0., 1.865}) {
            for (double y : {2.987, 4.2, 5.117})
                sweep(alexandre.at(-31, z + dz, y), alexandre.at(31, z + dz, y), false,
                      "Alexandre III towpath");
        }
        for (double u : {-23., -16., -8., 0., 8., 16., 23.}) {
            auto low = map.below(alexandre.at(u, z, 3.54), 2.);
            require(low.supports() && low.point.y > 1.92 && low.point.y < 2.24, "Alexandre III low quay");
        }
        sweep(alexandre.at(0., z, 4.431), alexandre.at(0., z, 9.361), true, "Alexandre III arch crown");
        for (double side : {-1., 1.}) {
            sweep(alexandre.at(0., z, 3.541), alexandre.at(0., z + side * 4.21, 3.541), true,
                  "Alexandre III arch pier");
            double x = -.385 + side * 22.684;
            for (int i = 0; i < 32; ++i) {
                auto step = map.below(
                    alexandre.at(x, z + std::copysign(3.109 + 10.532 * (i + .5) / 32., z), 10.), 10.);
                require(step.kind == Site::Deck && step.normal.y > .999, "Alexandre III stair tread");
            }
        }
    }
    level(alexandre.at(0, .89, 8.96), .029, "Alexandre III crown datum");
    for (double z : {-12., 0., 12.})
        sweep(alexandre.at(-27, z, 2.5), alexandre.at(27, z, 2.5), false, "Under Alexandre III");
    sweep(alexandre.at(0, -73, 10.6), alexandre.at(0, 74, 10.6), false, "Alexandre III deck");
    for (auto p : {alexandre.at(-17.35, 71.59, 28.8), alexandre.at(16.65, 71.58, 28.8),
                   alexandre.at(-17.42, -69.8, 28.8), alexandre.at(16.59, -69.81, 28.8)}) {
        sweep(p - 3. * V(1, 0, 0), p + 3. * V(1, 0, 0), true, "Winged horse torso");
        // Probe both sides below the sculptures. The bridge slope used to
        // displace one edge of the pylon crown by more than two metres.
        for (double direction : {-1., 1.}) {
            V tip = p + alexandre.at(0., 2.232 * direction, -2.407) - alexandre.at(0., 0., 0.);
            auto support = map.below(tip, .85);
            require(support && abs(support.point.y - 26.08) < .02, "Flat pylon cornice");
        }
    }
    for (double u : {-15., 15.})
        level(sacre.at(u, 48, 98.577), .02, "Sacré-Coeur terrace");
    level(sacre.at(-2, 61, 96.778), .02, "Sacré-Coeur approach");
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 15; ++i) {
            const double z = 78.119 + 6.551 * j + (i + .5) * 5.501 / 15.;
            const double y = 95.912 - 7.33 * (j + i / 15.) / 3.;
            for (double x : {-6., 0., 6.})
                level(sacre.at(x, z, y), .017, "Louise-Michel tread");
        }
    for (double x : {-17.57, 17.57}) {
        level(concorde.at(x, -41, 5.953), .015, "Concorde kerb");
        for (double z : {-19., 0., 19.})
            level(concorde.at(x, z, 5.85), .015, "Concorde crossing");
    }
    for (double z : {-19., 19.})
        sweep(concorde.at(-19, z, 6.51), concorde.at(19, z, 6.51), false, "Concorde walk");

    level(rouge.at(-6., 1., 43.14), .12, "Cabaret terrace");
    level(rouge.at(0., 0., 52.81), .18, "Cabaret roof");
    require(glm::distance(rouge.at(0, 4.65, 50.96), cabaret::hub) < 1e-6, "Cabaret axle alignment");
    for (int k = 0; k < 72; ++k) {
        // A small sphere must fit between two real sails. After 1/8 turn the
        // new spar occupies the same location and carries the correct velocity.
        double t = k * cabaret::period / 72.;
        V spoke(0);
        cabaret::frame(t, true, [&](V a, V b, double, cabaret::Part kind) {
            if (kind != cabaret::Part::Spar || glm::length(spoke) > 0.)
                return;
            spoke = glm::normalize(b - a);
        });
        V target = cabaret::hub + 4.35 * spoke;
        auto hit = cabaret::contact(target, V(.11), t);
        require(hit.cause && abs(glm::length(hit.velocity) - 4.35 * cabaret::omega) < .001,
                "Sail contact velocity");
        require(!cabaret::contact(target, V(.16), t + cabaret::period / 8.).cause,
                "No invisible disc between sails");
        require(!cabaret::contact(target + .61 * cabaret::normal, V(.17), t).cause,
                "Clear flight in front of the mill");
        V tip = cabaret::hub + spoke * cabaret::reach;
        sweep(cabaret::hub + spoke * .69, tip, false, "Clear rotating spars");
    }
    Mesh rotor;
    cabaret::append(rotor, F(cabaret::hub), 10.);
    require(!rotor.idx.empty(), "Cabaret local geometry");
    Mesh culled;
    cabaret::append(culled, F(0, 15, 0), 10.);
    require(culled.idx.empty(), "Do not build distant sails");
    constexpr Frame louise{3938.2468, -3168.68, -.1343}, pierre{3826.94, -3288.28, .0881},
        maison{3749.27, -3439.21, .1744};
    auto stairs = [&](double x, double z, double endZ, double top, double bottom, unsigned count) {
        for (unsigned j = 0; j < count; ++j) {
            double y = std::lerp(top, bottom, double(j) / count) + .032;
            auto p = louise.at(x, std::lerp(z, endZ, (j + .5) / count), y);
            auto step = map.below(p + .49 * up, .75);
            require(step.supports() && abs(step.point.y - y) < .008, "Louise-Michel tread");
            require(!map.intersects(p + .38 * up, p + 1.24 * up), "Clear above a stair");
        }
    };
    stairs(-.61, -23.13, -17.58, 88.583, 86.283, 17);
    stairs(-.61, -15.84, -10.33, 86.283, 83.814, 17);
    for (double x : {-9.61, 9.61}) {
        stairs(x, 15.77, 27.92, 75.13, 71.125, 31);
        stairs(x, 29.54, 41.55, 71.125, 66.795, 31);
        stairs(x, 46.96, 58.92, 66.56, 62.64, 31);
        stairs(x, 60.59, 72.5, 62.64, 58.534, 31);
    }
    level(louise.at(4., 3., 75.357), .03, "Fountain waterline");
    const auto pool = map.below(louise.at(4., 3., 76.), 1.);
    require(pool.kind == Site::Pool && !pool.supports(), "Cannot land on flowing water");
    level(louise.at(0., -3.2, 83.705), .035, "Fountain terrace");
    for (double x : {-6.89, 0., 6.89}) {
        sweep(louise.at(x, 2., 78.17), louise.at(x, -1.38, 78.17), false, "Recessed fountain");
        sweep(louise.at(x, -1.38, 78.17), louise.at(x, -3.68, 78.17), true, "Fountain vault");
    }
    level(pierre.at(42.14, -7.61, 131.91), .045, "Bell tower cross");
    level(pierre.at(12., -.14, 120.279), .045, "Nave ridge with coping");
    level(pierre.at(46.72, -.34, 116.94), .07, "Apse peak");
    sweep(pierre.at(58., -.34, 107.), pierre.at(51., -.34, 107.), true, "Round chevet");
    sweep(pierre.at(47., .4, 118.), pierre.at(59., .4, 118.), false, "Open above the apse");
    level(maison.at(1.3, 0., 104.067), .04, "Bel Air hipped roof with coping");
    level(maison.at(.243, -10., 89.89), .04, "Lower garden");
    level(maison.at(.243, 11., 94.443), .04, "Upper garden");
    sweep(maison.at(0., -14., 92.), maison.at(0., -4.4, 92.), false, "Garden walk");
    sweep(maison.at(.14, 7.5, 96.125), maison.at(.14, 17., 96.125), false, "Arbour path");
    sweep(maison.at(.14, 7.5, 96.125), maison.at(.14, 2., 96.125), true, "Bel Air doors");
    for (const auto &table : cafe::tertre) {
        V p(table.center);
        // Probe the paving under the canopy, not the top of the tree.
        auto support = map.below(p + 3. * up, 3.8);
        require(support.supports() && abs(support.point.y - p.y) < .045, "Tertre ground survey");
        sweep(p + .28 * up, p + 2.7 * up, false, "Open terrace footprint");
        require(cafe::contact(table, p + .79 * up, V(.12)).cause, "Tertre table contact");
    }
    for (const auto &table : cafe::butte) {
        const V p(table.center);
        auto support = map.below(p + 1.75 * up, 2.);
        require(support.supports() && abs(support.point.y - p.y) < .02, "Café pavement datum");
        require(!table.parasol && cafe::contact(table, p + .79 * up, V(.08)).cause,
                "Outdoor table contact");
        require(!cafe::contact(table, p + 1.2 * up, V(.12)).cause &&
                    !cafe::contact(table, p + 2.57 * up, V(.12)).cause, "Invisible parasol");
        sweep(p + .32 * up, p + 1.91 * up, false, "Montmartre table under canopy");
        cafe::legs(table, [&](F foot, F, float) {
            const V end = p + V(table.basis() * foot);
            auto ground = map.below(end + .33 * up, .48);
            require(ground.supports() && ground.point.y - end.y > -.004 && ground.point.y - end.y < .068,
                    "Chair leg mismatch on steep street");
        });
        int people = 0;
        cafe::visit(true, table.center, .9f, 35., [](auto &) {},
                    [&](const paris_walk::Place &place, double, unsigned, bool) {
                        require(place.manner.hasCup(), "No table guest");
                        const auto hip = paris_walk::hipAt(0.f, place.manner);
                        const F side = glm::cross(place.forward, F(up));
                        const F grade(glm::dot(place.gradient, side), 0, glm::dot(place.gradient, place.forward));
                        for (int i : {0, 1}) {
                            F ankle = paris_walk::limbs(i, hip, 0, 1.4f, grade, false, place.manner).ankle;
                            const V foot(place.point + side * ankle.x + F(up) * (ankle.y - .087f) +
                                         place.forward * ankle.z);
                            auto ground = map.below(foot + .34 * up, .51);
                            require(ground.supports() && abs(ground.point.y - foot.y) < .04,
                                    "Feet under café table");
                        }
                        ++people;
                    });
        require(people == 2, "Two chairs at each table");
    }
    level(tertre.at(0., 0., 98.62), .13, "Tertre passage");
    sweep(tertre.at(1.7, -10., 100.5), tertre.at(1.7, 12., 100.5), false, "Keep painters' lane clear");
    sweep(galette.at(0., 9., 89.), galette.at(0., -.13, 89.), true, "Radet post mill");
    sweep(galette.at(-39., -43., 97.), galette.at(-39., -53., 97.), true, "Blute-fin timber box");
    constexpr std::array reference{5., 9.15, 8.15, 6.39, 8.94, 26.98, 20.66, 29.32, 18.16, 24.22, 11.6,
                                   95.92, 98.62, 9.82, 7.69, 7.95, 9.95, 10.34, 5.92, 9.91, 9.67, 7.72, 11.65, 8.28, 9.21,
                                   7.16, 6.64, 7.36, 8.97,
                                   // 60–94: riverbanks, covered passages and rail cuttings.
                                   2.05, 1.24, 1.97, 2.20, 8.18, 8.97, 8.52,
                                   8.22, 5.62, 55.50, 44.24, 9.78, 9.78, 1.67,
                                   2.13, 25.00, 24.78, 10.19, 9.55, 12.81, 12.13,
                                   10.07, 12.44, 35.44, 37.54, 36.49, 37.57, 10.82,
                                   10.67, 30.68, 11.00, 10.44, 9.93, 30.49, 29.35,
                                   // 95: top of the Tuileries ramp, 4.61 m plus landing gear.
                                   4.69};
    static_assert(reference.size() + 30 == parisSites.size());
    for (unsigned i = 30; i < parisSites.size(); ++i) {
        Flight fly;
        fly.launchParis(i);
        auto p = fly.a.p;
        std::cout << parisSites[i].name << " • " << p.x << " " << p.y << " " << p.z << '\n';
        require(abs(p.y - reference[i - 30]) < 1.6, "Departure must be on the square");
        sweep(p + .45 * up, p + 18. * up, false, "Open departure");
        for (int j = 0; j < 480; ++j)
            fly.tick({.52, 0, 0, 0});
        require(!fly.crashed && fly.started && !fly.grounded, "Unobstructed takeoff");
    }
    std::cout << total - failed << " / " << total << " checks passed\n";
    return failed ? 1 : 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
