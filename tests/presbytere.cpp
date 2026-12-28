// Parcours CPU sur la carte du jeu. Aucun rendu ni chronométrage.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;
namespace {
struct PoseVol {
    const char *nom;
    V depart, cible, trajet;
};
constexpr PoseVol vues[] = {
#include "presbytere.inc"
};

int erreurs = 0;
V position(double x, double z, double h) {
    const V u = glm::normalize(V(.907, 0., .421));
    return V(4341.18, h, 474.89) + x * u + z * glm::cross(u, up);
}
void verifier(bool ok, const char *nom, V p) {
    if (!ok) {
        ++erreurs;
        if (erreurs < 12)
            std::cerr << nom << " (" << p.x << ", " << p.y << ", " << p.z << ")\n";
    }
}
}
int main() {
    const auto &carte = perthMap(true);
    int degages = 0, contacts = 0;
    auto parcours = [&](V a, V b, bool obstacle, const char *nom) {
        Surface impact;
        auto collision = [&](V p, V q) {
            verifier(carte.intersects(p, q, V(hull, foot, hull), nullptr, &impact) == obstacle,
                     nom, obstacle ? p : impact.point);
        };
        collision(a,b);
        collision(b,a);
        (obstacle ? contacts : degages)++;
    };
    parcours({4326.,13.,473.}, {4369.,13.,496.}, true, "Ancien passage dans le presbytère");
    for (double y : {9., 10.1, 13., 15.1}) {
        for (double x : {3., 6., 8., 10., 12., 15.5})
            parcours(position(x,16.,y),position(x,9.,y),true,"Façade sud");
        for (double z : {1.8, 3.76, 5.6}) {
            parcours(position(-3.,z,y),position(1.,z,y),true,"Pignon");
            parcours(position(18.,z,y),position(15.,z,y),true,"Façade est");
        }
        parcours(position(7.,-4.,y),position(7.,-.7,y),true,"Escalier nord");
    }
    for (double x : {2.93,16.18})
        parcours(position(x,14.,14.1),position(x,12.58,14.1),true,"Échauguette");
    for (double h : {9.9,11.5,15.,18.,22.}) {
        for (double z : {14.5,15.,15.5})
            parcours(position(-7.,z,h),position(19.,z,h),false,"Côté fleuve");
        parcours(position(-7.,-3.,h),position(-7.,16.,h),false,"Parvis ouest");
    }
    for (const auto &v : vues)
        parcours(v.depart,v.depart+v.trajet,false,v.nom);
    // Chaque station centrale doit rencontrer le haut de la maison.
    int n = 0;
    for (int i = 0; i <= 56; ++i)
        for (int j = 0; j <= 46; ++j) {
            V p = position(2.6+i*.25,.45+j*.25,26.6);
            const auto s = carte.below(p,12.);
            verifier(s && s.point.y > 16.3 && s.point.y < 26.5, "Lacune de couverture", p);
            ++n;
        }
    for (auto v : {position(9.42,6.18,23.69),position(12.76,9.48,24.44),position(12.76,3.08,24.44),position(5.69,3.62,24.44),
                   position(5.56,6.98,24.44),position(.1,3.76,24.75)}) {
        const auto s = carte.below(v+2.*up,3.);
        verifier(s && std::abs(s.point.y-v.y)<.13,"Faîte et souches",v);
    }
    std::cout << "Presbytère • " << degages << " trajets libres, " << contacts << " butées dans les deux sens, "
              << n << " points de toiture, " << erreurs << " erreurs\n";
    return erreurs ? 1 : 0;
}
