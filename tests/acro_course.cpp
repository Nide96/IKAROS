#include "acro_course.hpp"
#include <iomanip>
using namespace ik;
using namespace ik::acro_course;

// CPU reference for the Vulkan comparison. Keep map-loading messages on
// stdout, writing the optional trace to a distinct file.
int main(int argc, char **argv) {
    if (argc != 1 && (argc != 3 || std::string_view(argv[1]) != "--trace"))
        return 2;
    std::ofstream out;
    if (argc == 3) {
        out.open(argv[2]);
        out << std::fixed << std::setprecision(7) << "map,phase,move," << Snapshot::fields << '\n';
    }
    for (auto map : {Map::Lake, Map::Perth, Map::Paris})
        for (int phase : {4, 5})
            for (auto m : moves) {
                auto f = begin(map, m, phase);
                State s;
                double peakWake = 0., turn = 0.;
                for (int i = 0; i < frames(m); ++i) {
                    s.advance(f, m);
                    peakWake = max(peakWake, f.propwash);
                    turn -= glm::degrees(f.w.z) * step * ticks;
                    if (m == Move::Sink && s.index == 600 &&
                        (phase == 4 ? f.propwash != 0. : !(f.propwash > .25 && f.propwash < .5)))
                        throw std::runtime_error("Wake recovery changed");
                    if (argc == 3) {
                        out << label(map) << ',' << phase << ',' << name(m) << ',';
                        Snapshot(f, s).write(out);
                        out << '\n';
                    }
                    if (m == Move::Slalom && (f.a.p.y < 2. || f.a.p.y > 9.))
                        throw std::runtime_error("Slalom altitude");
                }
                if (!f.c.acroDrive || !f.c.acroLift || f.c.acroWash != (phase == 5) ||
                    f.c.acroRoll != (phase == 5) || s.index != frames(m) * ticks ||
                    abs(f.flying - s.index * step) > 1e-8)
                    throw std::runtime_error("Flight or time mismatch");
                if ((m == Move::Roll || m == Move::Flip) &&
                    (s.peakRate < 700. || s.peakRate > 750. || s.peakYaw > 6. || (f.a.q * up).y < .99))
                    throw std::runtime_error("Incomplete trick");
                if (m == Move::Recovery && !(s.recoveryMin < -7. && s.recoveryMax > 9.))
                    throw std::runtime_error("Incomplete recovery");
                if (m == Move::Recovery && peakWake > 1e-6)
                    throw std::runtime_error("Wake during fast translation");
                if (m == Move::Sink && !(peakWake > .99 && f.propwash < .001 && s.recoveryMin < -9. &&
                                         s.recoveryMax > 7. && f.a.p.y > 30.))
                    throw std::runtime_error("Incomplete vertical recovery");
                if ((m == Move::Roll || m == Move::Left) &&
                    (abs(turn - (m == Move::Roll ? 360. : -360.)) > 4. ||
                     (phase == 5 && s.peakYaw > (m == Move::Roll ? 3.5 : 6.5))))
                    throw std::runtime_error("Roll direction, authority or yaw regression");
                if (m == Move::Left &&
                    (s.peakRate < 700. || s.peakRate > 750. || s.peakYaw > 13. || (f.a.q * up).y < .98))
                    throw std::runtime_error("Incomplete left roll");
                if (m == Move::Fast && !(f.a.p.y > 4.5 && f.a.p.y < 10.5 && s.recoveryMax < 3.))
                    throw std::runtime_error("Fast slalom lift regression");
                std::cout << label(map) << " " << phase << " " << name(m) << " " << f.a.p.y << " m, yaw "
                          << s.peakYaw << " deg/s\n";
            }
    if (argc == 3 && !out.flush())
        return 1;
    return 0;
}
