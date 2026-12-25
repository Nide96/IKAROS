// End-to-end hull checks on the actual distributed city, not the authoring mesh.
#include "perth.hpp"
#include <iostream>

using namespace ik;
namespace {
int faults = 0;
V at(double s, double t, double y) {
    return V(3373.67832761, y, -436.02257082) + s * V(.93369352, 0., .35807319) +
           t * V(-.35807319, 0., .93369352);
}
void check(bool good, const char *why, V p) {
    if (!good && ++faults <= 16)
        std::cerr << why << " (" << p.x << ", " << p.y << ", " << p.z << ")\n";
}
struct Gate {
    double x1, t1, x2, t2, halfSpan;
};
void crossGate(const Perth &city, Gate g) {
    const V a = at(g.x1, g.t1, 0.), b = at(g.x2, g.t2, 0.);
    const V direction = glm::normalize(b - a);
    const V side = glm::cross(direction, up);
    const V mid = .5 * (a + b);
    for (double offset : {-.7, 0., .7})
        for (double y : {8.15, 11., 13.}) {
            const V bias = offset * g.halfSpan * side + y * up;
            const V p = a + bias - direction, q = b + bias + direction;
            check(!city.intersects(p, q) && !city.intersects(q, p), "Passage fermé", mid + bias);
        }
    for (int i = 0; i <= 20; ++i) {
        const auto p = glm::mix(a, b, i / 20.);
        const auto h = city.below(p + 8.6 * up, 2.4);
        check(h && h.point.y > 6.4 && h.point.y < 7.6, "Chaussée discontinue", p);
    }
    const auto p = mid + 12. * up;
    check(city.intersects(p, mid + 19. * up), "Voûte absente", p);
    // Reach into a pier just behind the facade, clear of the transverse galleries.
    const V entrance = a + direction + 11. * up;
    for (double sign : {-1., 1.})
        check(city.intersects(entrance, entrance + sign * (g.halfSpan + 1.) * side), "Pile absente",
              entrance);
}
} // namespace

int main() {
    const auto &city = perthMap(true);
    for (double s : {-148.55, -137.95, -127.70})
        crossGate(city, {s, 142.75, s, 127.65, 3.82});
    for (double s : {-161.60, -114.40})
        crossGate(city, {s, 144.9, s, 125.8, 1.65});
    constexpr Gate rivoli[]{
        {-130.85, -152.44, -133.35, -128.72, 1.62}, {-122.05, -151.60, -124.23, -131.15, 1.92},
        {-113.92, -150.83, -116.15, -130.34, 2.14}, {-107.22, -150.42, -108.29, -126.77, 1.92},
        {-98.07, -148.91, -98.54, -128.86, 1.92},   {-89.62, -148.32, -90.20, -128.05, 1.62},
    };
    for (auto gate : rivoli)
        crossGate(city, gate);
    // Straight on from the Pont du Carrousel to the court.
    const V start = at(-136.8, 210., 9.6), end = at(-138., 83., 9.6);
    check(!city.intersects(start, end) && !city.intersects(end, start), "Accès au pont", start);
    for (int t = 171; t < 181; ++t) {
        auto deck = city.below(at(-136.8, t, 9.6), 3.);
        check(deck && std::abs(deck.point.y - 7.76) < .36, "Seuil du pont", at(-136.8, t, 7.76));
    }
    if (faults)
        std::cerr << faults << " échecs.\n";
    else
        std::cout << "11 passages, 198 traversées, 231 contacts au sol, 22 appuis et raccord du pont.\n";
    return faults != 0;
}
