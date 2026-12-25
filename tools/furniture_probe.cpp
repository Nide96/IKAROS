#include "furniture_survey.hpp"
#include <iomanip>
#include <iostream>

using namespace ik;
using namespace ik::furniture;
int main(int argc, char **argv) {
    if (argc != 4)
        throw std::runtime_error("furniture_probe paris|perth candidates.txt accepted.txt");
    const std::string city = argv[1];
    if (city != "paris" && city != "perth")
        throw std::runtime_error("Ville inconnue");
    const bool paris = city == "paris";
    Survey survey(paris);
    std::ifstream in(argv[2]);
    std::ofstream out(argv[3]);
    if (!in || !out)
        throw std::runtime_error("Inventaire inaccessible");
    out << std::setprecision(10);
    std::string key;
    std::vector<Item> placed;
    std::set<std::string> seen;
    int model;
    float x, z, ax, az, y;
    while (in >> key >> model >> x >> z >> ax >> az >> y) {
        if (seen.contains(key))
            continue;
        if (model < 0 || model >= models || std::abs(std::hypot(ax, az) - 1.f) > .0001f)
            throw std::runtime_error("Orientation ou modèle invalide");
        Item i{{x, 0, z}, {ax, 0, az}, Kind(model)};
        if (!survey.place(i, y))
            continue;
        if (std::any_of(placed.begin(), placed.end(), [&](const Item &a) {
                // Some OSM stops and kiosks have both a node and an outline.
                if ((a.kind == Kind::Shelter || a.kind == Kind::Stop || a.kind == Kind::Kiosk) &&
                    i.kind == a.kind && glm::distance(a.position, i.position) < 7.f)
                    return true;
                return tooClose(i, a);
            }))
            continue;
        seen.insert(key);
        placed.push_back(i);
        out << key << ' ' << model << ' ' << i.position.x << ' ' << i.position.y << ' ' << i.position.z << ' '
            << ax << ' ' << az << '\n';
    }
    if (!in.eof() || placed.empty() || !out)
        throw std::runtime_error("Implantations invalides");
    std::cout << city << " : " << placed.size() << " objets vérifiés\n";
}
