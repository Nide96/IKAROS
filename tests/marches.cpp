// Balayage sur les vrais triangles de la carte. Aucun rendu ni chronométrage GPU.
#include "halles_course.hpp"
#include <iostream>

using namespace ik;

namespace {
struct Vue {
    const char *nom;
    V depart, cible, trajet;
};
constexpr Vue vues[]{
#include "marches.inc"
};

struct Volee {
    double debut, fin, pied, tete;
    int marches;
};
struct Rue {
    const char *nom;
    V a, b;
    double centre, demi;
    std::vector<Volee> volees;
    V point(double u, double t, double h) const {
        auto axe = normalize(b - a);
        return a + axe * u + V(-axe.z, 0., axe.x) * (centre + t) + up * h;
    }
};
const Rue rues[] = {
    {"Foyatier",
     {3882.014, 0., -3068.600},
     {3872.387, 0., -3204.357},
     .30,
     1.77,
     {{.25, 8.32, 54., 58.04, 25},
      {13.19, 21.46, 58.20, 62.15, 25},
      {23.88, 32.08, 62.24, 66.17, 25},
      {34.55, 42.78, 66.24, 70.14, 25},
      {45.35, 53.55, 70.22, 74.19, 25},
      {61.19, 69.39, 74.51, 78.62, 25},
      {73.23, 81.51, 78.76, 82.40, 23},
      {85.38, 93.54, 82.53, 86.12, 23},
      {97.32, 105.39, 86.26, 90.08, 25},
      {118.82, 126.13, 90.44, 94., 22},
      {129.26, 136.05, 94.16, 97.13, 20}}},
    {"Chappe",
     {3836.506, 0., -3106.043},
     {3854.284, 0., -3183.713},
     .44,
     1.65,
     {{-1.20, 2.06, 66.17, 67.94, 11},
      {5.66, 11.31, 68.10, 70.97, 17},
      {16.25, 21.52, 71.16, 73.89, 17},
      {24.36, 31.05, 73.98, 77.35, 21},
      {41.85, 51.08, 77.81, 82.18, 28},
      {52.54, 61.53, 82.29, 86.35, 27},
      {62.70, 72.28, 86.43, 91.04, 29}}},
    {"Abbesses",
     {3575.894, 0., -3140.580},
     {3587.902, 0., -3158.428},
     0.,
     1.12,
     {{-.08, 4.12, 58.08, 60.60, 14},
      {6.48, 9.91, 60.70, 62.75, 12},
      {12.36, 15.38, 62.82, 64.75, 11},
      {17.76, 21.10, 64.81, 66.89, 12}}},
};
int erreurs = 0;

void verifier(bool ok, const char *nom, const char *message, V p) {
    if (!ok && ++erreurs < 12)
        std::cerr << nom << " • " << message << " (" << p.x << ", " << p.y << ", " << p.z << ")\n";
}

template <class Carte> int controler(const Carte &carte) {
    for (auto &r : rues) {
        int marches = 0, appuis = 0, libres = 0, mains = 0;
        for (auto &f : r.volees) {
            marches += f.marches;
            V milieu = r.point((f.debut + f.fin) / 2, .11, (f.pied + f.tete) / 2 + 1.65);
            bool rail = carte.intersects(milieu, milieu - up * .99);
            verifier(rail, r.nom, "main courante absente", milieu);
            mains += rail;
            for (double v : {-.72 * r.demi, -.50, .50, .72 * r.demi}) {
                V a = r.point(f.debut, v, f.pied), b = r.point(f.fin, v, f.tete);
                // Un appui au milieu du giron et un relevé de chaque dénivelé.
                double dernier = f.pied;
                for (int j = 0; j <= f.marches; ++j) {
                    V p = glm::mix(a, b, double(j) / f.marches);
                    auto sol = carte.below(p + up * .48, 1.);
                    bool ok = sol.supports() && std::abs(sol.point.y - p.y) < .008;
                    verifier(ok, r.nom, "giron ou palier", p);
                    if (j > 0) {
                        auto h = sol.point.y - dernier;
                        verifier(h > .13 && h < .20, r.nom, "contremarche", p);
                        appuis += ok;
                    }
                    dernier = sol.point.y;
                }
                for (double h : {.72, 1.65, 2.35}) {
                    V d = up * h;
                    bool passe = !carte.intersects(a + d, b + d) && !carte.intersects(b + d, a + d);
                    verifier(passe, r.nom, "obstacle", a + d);
                    libres += passe;
                }
            }
        }
        std::cout << r.nom << " | " << marches << " marches, " << appuis << "/" << 4 * marches << " girons, "
                  << mains << "/" << r.volees.size() << " rampes, " << libres << "/" << 12 * r.volees.size()
                  << " allers-retours\n";
    }
    for (auto &vue : vues) {
        V a = vue.depart, b = a + vue.trajet;
        bool libre = !carte.intersects(a, b) && !carte.intersects(b, a);
        verifier(libre, vue.nom, "trajet caméra", a);
        std::cout << vue.nom << " | trajet caméra " << (libre ? "libre" : "bloqué") << "\n";
    }
    return erreurs ? 1 : 0;
}
} // namespace
int main() {
    return controler(perthMap(true));
}
