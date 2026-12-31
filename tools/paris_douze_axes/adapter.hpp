// Adapt the shared visitor to Montorgueil's functional regression test.
namespace district {
using ik::onze_walks::douze::ways;
using ik::onze_walks::douze::grades;
using ik::onze_walks::near;
using ik::onze_walks::interval;
inline constexpr unsigned firstSeed = 3911023;
inline void visit(bool paris, F eye, double seconds, float r,
                  const paris_walk::Aircraft &drone, auto callback) {
    ik::onze_walks::visit(paris, eye, seconds, r, drone, [&](const auto &p) {
        if (p.seed >= firstSeed && p.seed < 4911031)
            callback(p);
    });
}
} // namespace district
