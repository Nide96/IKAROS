// Portique de l’Odéon dans la scène réellement chargée, sans contexte graphique.
#include "perth.hpp"
#include <iostream>

using namespace ik;
namespace {
V point(double u, double v, double h) {
    const double f = 1. / std::hypot(1., .011);
    return {3573.42 + f * (u + .011 * v), h, 821.60 + f * (v - .011 * u)};
}
struct Vol {
    const char *nom;
    V depart, regard, trajet;
};
constexpr Vol vols[] = {
#include "odeon.inc"
};
}

int main() try {
    const auto &ville = perthMap(true);
    int volsLibres = 0, contacts = 0;
    auto balayer = [&](V a, V b, bool attendu, const char *nom) {
        const V taille(hull, foot, hull);
        for (auto sens : {1, -1}) {
            Surface touche;
            bool heurt = ville.intersects(sens > 0 ? a : b, sens > 0 ? b : a, taille, nullptr, &touche);
            if (heurt != attendu) {
                auto p = heurt ? touche.point : a;
                std::cerr << nom << " • " << p.x << ", " << p.y << ", " << p.z << '\n';
                throw std::runtime_error(heurt ? "Obstacle inattendu" : "Collision absente");
            }
        }
        attendu ? ++contacts : ++volsLibres;
    };
    for (auto &v : vols)
        balayer(v.depart, v.depart + v.trajet, false, v.nom);
    // Sept intervalles. Deux déports de chaque côté du centre et quatre altitudes.
    for (int i = -3; i <= 3; ++i)
        for (double ecart : {-.56, -.28, 0., .28, .56})
            for (double hauteur : {16.82, 17.86, 20.25, 24.16}) {
                double x = i * 3.225 + ecart;
                balayer(point(x, -6.70, hauteur), point(x, -1.32, hauteur), false, "Entrée du portique");
            }
    for (double v : {-1.94, -1.55, -1.14, -.76})
        for (double h : {17.05, 18.21, 21.63, 24.58})
            balayer(point(-14., v, h), point(14., v, h), false, "Passage transversal");
    for (int i = 0; i < 8; ++i)
        for (double h : {16.86, 17.72, 21., 24.56}) {
            double x = (i - 3.5) * 3.225;
            balayer(point(x, -4.74, h), point(x, -1.42, h), true, "Colonne absente");
        }
    for (int i = -3; i <= 3; ++i) {
        double x = i * 3.225;
        balayer(point(x, -2.05, 24.), point(x, -2.05, 26.), true, "Plafond");
        balayer(point(x, -1.02, 17.96), point(x, 1.06, 17.96), true, "Entrée fermée");
        for (int j = 0; j < 5; ++j) {
            V p = point(x, -5.43 + j * .39, 16.9);
            auto appui = ville.below(p, 1.8);
            if (!appui || std::abs(appui.point.y - (15.44 + j * .18)) > .012)
                throw std::runtime_error("Hauteur de marche");
        }
    }
    std::cout << "Odéon • " << volsLibres << " trajets libres dans les deux sens, " << contacts
              << " contacts attendus dans les deux sens, 35 appuis du perron\n";
    return 0;
} catch (const std::exception &erreur) {
    std::cerr << erreur.what() << '\n';
    return 1;
}
