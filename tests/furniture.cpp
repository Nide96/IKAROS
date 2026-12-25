#include "furniture.hpp"
#include "../tools/furniture_survey.hpp"
#include <iostream>

namespace {
using namespace ik;
using namespace ik::furniture;
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
struct Pose {
    glm::vec4 pivot, axis;
};
using Groups = std::array<std::vector<Pose>, 2 * models>;

// Changing the adaptive LOD must never move the outlined type, nor
// change which destinations are printed. The cap applies to both cities.
void checkSign(bool paris, const Item &i) {
    const bool stop = i.kind == Kind::Shelter || i.kind == Kind::Stop;
    require(stop == (i.stop != 0), "Arrêt non synchronisé");
    if (!stop)
        return;
    require(i.stop <= (paris ? std::size(parisStops) : std::size(perthStops)), "Référence de halte invalide");
    const Destination &label = paris ? parisStops[i.stop - 1] : perthStops[i.stop - 1];
    require(!label.name.empty(), "Arrêt sans nom");
    for (auto line : {label.name, label.ref})
        for (auto c : line)
            require(furniture::type::alphabet.find(c) != std::u32string_view::npos, "Lettre absente");
    Mesh text;
    furniture::detail::board(text, i, 6.f);
    require(!text.v.empty() && text.v.size() < 1024 && text.idx.size() % 3 == 0, "Budget signalétique");
    for (const auto &v : text.v) {
        V p = i.local(v.p);
        require(std::abs(p.x) < 1.9 && std::abs(p.z) < .84 && p.y > 0 && p.y < 3.03,
                "Lettre hors du support");
    }
    for (unsigned j : text.idx)
        require(j < text.v.size(), "Index de lettre invalide");
    Mesh baseline;
    for (int q : {0, 1, 2}) {
        Mesh layer;
        Groups g;
        draw(paris, i.at(0, 1.8f, 6.f), -i.axis, q, g.data(), &layer);
        require(layer.v.size() >= text.v.size() && layer.v.size() <= 4 * 1024,
                "Couche de proximité invalide");
        if (!q)
            baseline = std::move(layer);
        else {
            require(layer.idx == baseline.idx && layer.v.size() == baseline.v.size(),
                    "Changement du panneau avec la qualité");
            for (size_t j = 0; j < layer.v.size(); ++j)
                require(layer.v[j].p == baseline.v[j].p, "Déplacement du panneau avec la qualité");
        }
    }
}

size_t checkModels() {
    size_t bytes = 0;
    for (int k = 0; k < models; ++k) {
        F e = Item{{}, {}, Kind(k)}.extent();
        unsigned coarse = 0;
        for (int fine = 0; fine < 2; ++fine) {
            Mesh m = model(2 * k + fine);
            require(!m.idx.empty() && m.idx.size() % 3 == 0, "Indices manquants");
            if (fine)
                require(m.idx.size() > coarse, "Détail lointain non réduit");
            else
                coarse = m.idx.size();
            bytes += m.v.size() * sizeof(Vertex) + m.idx.size() * sizeof(unsigned);
            for (const auto &v : m.v) {
                require(glm::all(glm::lessThanEqual(glm::abs(v.p), e + F(.0001))) && v.p.y >= -.095f,
                        "Modèle hors emprise");
                require(std::abs(glm::length(v.n) - 1.f) < .001f && std::isfinite(glm::length(v.c)),
                        "Attribut non fini");
                require(v.mat == 0 || v.mat == 1 || v.mat == 4 || v.mat == 8,
                        "Matériau de roue ou de feu actif");
            }
            for (size_t j = 0; j < m.idx.size(); j += 3) {
                const F a = m.v.at(m.idx[j]).p, b = m.v.at(m.idx[j + 1]).p, c = m.v.at(m.idx[j + 2]).p;
                require(glm::length(glm::cross(b - a, c - a)) > 1.e-9f, "Face dégénérée");
            }
        }
    }
    require(bytes < 1024 * 1024, "Budget des modèles de mobilier dépassé");
    return bytes;
}

void checkContact(bool paris, const Item &i) {
    auto hit = [&](double x, double y, double z) {
        auto h = contact(paris, V(i.at(x, y, z)), V(.061, .036, .061));
        if (h.cause) {
            require(std::abs(glm::length(h.normal) - 1.) < .0001, "Normale de contact invalide");
            require(glm::length(h.velocity) == 0., "Objet fixe en mouvement");
        }
        return h.cause != nullptr;
    };
    using enum Kind;
    require(!hit(0, i.extent().y + .16, 0), "Obstacle invisible au-dessus du modèle");
    require(blocked(paris, V(i.position), .1), "Empreinte piétonne absente");
    switch (i.kind) {
    case Bench:
    case QuayBench:
    case Short:
    case Seat:
        require(hit(0, .462, 0) && !hit(0, .24, 0), "Assise ou passage sous le banc");
        if (i.kind != Seat)
            require(hit(0, .815, -.244), "Dossier absent");
        break;
    case Shelter:
    case Stop:
        require(hit(1.602, 1.66, -.591) && hit(0, 2.526, 0) && hit(-1.128, 1.62, -.51), "Abri incomplet");
        require(!hit(0, 1.24, .099) && !hit(0, 1.78, -.59), "Vide de l'abri obstrué");
        break;
    case Kiosk:
        require(hit(0, 1.21, .612) && hit(0, 3.396, 0), "Kiosque sans collision");
        require(!hit(1.24, 3.358, .749), "Coin du toit pyramidal obstrué");
        break;
    case Rack:
    case Cycle:
        require(hit(.789, .584, .366) && hit(0, .811, 0), "Arceau absent");
        require(!hit(-.416, .584, 0), "Espace entre arceaux occupé");
        require(hit(.124, .337, .544) == (i.kind == Cycle), "Vélo non synchronisé");
        break;
    default:
        require(hit(0, .59, 0), "Borne ou corbeille absente");
    }
}

void checkMap(bool paris, std::span<const Item> items, std::span<const Cell> cells) {
    Survey survey(paris);
    unsigned covered = 0;
    require(std::is_sorted(cells.begin(), cells.end(), [](auto &a, auto &b) { return a.x < b.x; }),
            "Index spatial non trié");
    std::array<unsigned, models> counts{};
    for (const Cell &c : cells) {
        require(c.first == covered && c.count > 0 && c.first + c.count <= items.size(),
                "Index de cellule invalide");
        for (const Item &i : items.subspan(c.first, c.count)) {
            require(std::abs(i.position.x - c.x) <= halfCell && std::abs(i.position.z - c.z) <= halfCell,
                    "Placement hors cellule");
            require(std::abs(glm::length(i.axis) - 1.f) < .00001f && i.axis.y == 0, "Orientation invalide");
            Item test = i;
            if (!survey.place(test, i.position.y + .16f) ||
                std::abs(i.position.y - test.position.y) > .001f) {
                std::cerr << i.position.x << ' ' << i.position.y << ' ' << i.position.z << '\n';
                throw std::runtime_error("Support, voie ou obstacle incompatible avec le mobilier");
            }
            visit(paris, i.position, 9.f, [&](const Item &other) {
                if (&other != &i)
                    require(!tooClose(i, other), "Mobilier superposé");
            });
            checkContact(paris, i);
            checkSign(paris, i);
            if (!counts[int(i.kind)]++) {
                for (int quality : {0, 1, 2})
                    for (bool close : {false, true}) {
                        Groups groups;
                        F eye = i.at(0, .86f, close ? 5.f : 93.f);
                        unsigned total = draw(paris, eye, -i.axis, quality, groups.data());
                        unsigned seen = 0, rendered = 0;
                        for (unsigned k = 0; k < groups.size(); ++k)
                            for (const auto &g : groups[k]) {
                                ++rendered;
                                if (F(g.pivot) == i.position) {
                                    ++seen;
                                    require(k == 2u * unsigned(i.kind) + close && g.axis.w == -1.f &&
                                                F(g.axis) == i.axis,
                                            "Instance/LOD invalide");
                                }
                            }
                        require(seen == 1 && rendered == total, "Instance absente ou double");
                    }
            }
            ++covered;
        }
    }
    require(covered == items.size() && covered >= (paris ? 750u : 245u), "Couverture de la base réduite");
    require(counts[int(paris ? Kind::Shelter : Kind::Stop)] >= 10 && counts[int(Kind::Cycle)] >= 25,
            "Mobilier de transport insuffisant");
    require(paris ? counts[int(Kind::Kiosk)] > 0 : counts[int(Kind::Kiosk)] == 0,
            "Provenance des kiosques invalide");
    Groups groups;
    require(draw(paris, {0, 1500, 0}, {0, -1, 0}, 2, groups.data()) == 0, "Mobilier chargé à haute altitude");
    std::cout << (paris ? "Paris" : "Perth") << " : " << covered << " emprises, " << cells.size()
              << " cellules\n";
}
} // namespace

int main() {
    auto bytes = checkModels();
    checkMap(true, parisItems, parisCells);
    checkMap(false, perthItems, perthCells);
    std::cout << models * 2 << " maillages, " << bytes << " octets\n";
}
