#include "sim.hpp"
#include <thread>
#include <stdexcept>
#include "traffic_fixture.hpp"
using namespace ik;
void verify(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}

int main() {
    const auto &map = perthMap();
    const auto &metro = map.metro;
    verify(metro.cars.size() == 542 && !metro.blocks.empty(), "Archive des quartiers");
    // All four compass directions, crossing both old geometry cutoffs.
    for (V dir : {ahead, -ahead, right, -right}) {
        Flight f;
        f.launchPerth();
        f.grounded = false;
        for (int i = 0; i < 6000; i += 4) {
            f.a.p = quay + dir * double(i) + up * 310.;
            f.contact(f.a.p - dir * 4.);
            verify(!f.crashed, "Mur invisible sur un axe de la carte");
        }
        f.a.p = quay + dir * perthRadius + up * perthCeiling;
        f.contact(f.a.p);
        verify(!f.crashed, "Frontière incluse");
        f.a.p += .01 * dir;
        f.contact(f.a.p);
        verify(f.crashed && f.cause == "Limite du secteur de Perth", "Rayon maximal");
        f.reset();
        f.launchPerth();
        f.a.p = quay + up * (perthCeiling + .01);
        f.contact(f.a.p);
        verify(f.crashed && f.cause == "Limite du secteur de Perth", "Plafond maximal");
        f.reset();
        f.launchPerth();
        f.unlimited = true;
        f.grounded = false;
        V tangent = glm::cross(dir, up);
        f.a.p = quay + dir * (perthRadius + .01) + up * (perthCeiling + .01);
        f.a.v = 8. * dir + 5. * up + 3. * tangent;
        f.contact(f.a.p - f.a.v * step);
        verify(!f.crashed && f.edgeDistance() >= 0. && f.a.p.y <= perthCeiling && f.a.v == 3. * tangent,
               "Glissement le long du secteur de Perth");
    }
    // Read every compressed block on the render side during flight. Verify the
    // true extents used by the collision cache, including large sloping faces.
    std::jthread reader([&] {
        size_t triangles = 0;
        for (unsigned i = 0; i < metro.blocks.size(); ++i) {
            auto verts = metro.load(i);
            auto &b = metro.blocks[i];
            verify(!verts.empty() && verts.size() % 3 == 0, "Bloc vide");
            for (auto &v : verts)
                verify(b.overlaps({v.p, v.p}), "Sommet hors des bornes d’un bloc");
            triangles += verts.size() / 3;
        }
        std::cout << metro.blocks.size() << " blocs vérifiés, " << triangles
                  << " triangles après expansion\n";
    });
    for (unsigned i = 0; i < perthSites.size(); ++i) {
        Flight f;
        f.launchPerth(i);
        f.env.breeze = false;
        V initial = f.a.p;
        std::cout << perthSites[i].name << " à " << horiz(initial - quay) << " m, altitude " << initial.y
                  << std::endl;
        for (int j = 0; j < 600; ++j)
            f.tick({.5});
        verify(!f.grounded && !f.crashed && f.a.p.y > initial.y + 1, "Décollage depuis un quartier");
        for (int j = 0; j < 4800 && !f.grounded && !f.crashed; ++j)
            f.tick({-.20});
        verify(f.grounded && !f.crashed && abs(f.a.p.y - initial.y) < .02,
               "Retour et appui sur quatre patins");
        if (i > 0) {
            verify(map.intersects(initial + up, initial - .12 * up), "Traversée d’une toiture");
            for (int j = 0; j < 360; ++j)
                f.tick({.55});
            verify(!f.grounded && !f.crashed, "Redécollage après escale");
        }
    }
    for (V p : {V(-5863, 250, 61), V(5943, 250, -2), V(4, 250, -5863)}) {
        auto s = map.below(p, 300.);
        verify(s.kind == Site::Roof && s.point.y > 10 && map.intersects(s.point + up, s.point - up),
               "Toits périphériques");
    }
    for (const auto &c : metro.cars) {
        for (int k = 0; k < c.period; ++k) {
            V center = V(c.center + c.shift(k / c.speed));
            auto surface = map.below(center + up * 2., 12.);
            double height = center.y - surface.point.y;
            verify(surface && height > .45 && height < 1.4, "Dégagement sur une voie animée");
        }
    }
    const auto &car = metro.cars.front();
    V pos = V(car.center + car.shift(.5));
    verify(glm::length(car.shift(.5)) > 2 && metro.carHit(pos, .5, hull), "Trafic mobile");
    verify(!metro.carHit(pos, 0, hull), "Collision fantôme au passage précédent");
    // Also probe the closed circuit used by the game. The archive
    // checks above cover the original road survey separately.
    pos = V(perthTestCar(.5).position);
    verify(perthTraffic().hit(pos, .5, hull) && !perthTraffic().hit(pos, 0, hull), "Circuit incohérent");
    Flight f;
    f.launchPerth();
    f.grounded = false;
    f.flying = .5;
    f.a.p = pos;
    f.contact(pos);
    verify(f.crashed && f.cause == "Impact avec un véhicule", "Voiture traversée");
    std::cout << "Rayon 6 km, plafond 1500 m, escales, périphérie et trafic OK\n";
}
