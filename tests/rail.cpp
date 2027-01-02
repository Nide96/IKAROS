#include "perth.hpp"
#include "rail_render.hpp"
#include "gpu/rail_visibility.hpp"
#include <iostream>

using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

void schedule(const rail::Service &s) {
    if (s.parked()) {
        for (double t : {-1., 0., 4., 6840.}) {
            auto a = s.motion(t);
            require(a.start == 0. && a.speed == 0. && a.doors == 0. && a.head == 0, "Rame au garage mobile");
        }
        return;
    }
    const double t0 = -s.phase;
    require(s.travel() > 10. && s.run > 0., "Pas de course libre");
    require(s.motion(t0 + 4.).doors == (s.platform ? 1. : 0.), "Ouverture hors quai");
    require(s.motion(t0 + s.dwell + s.run + 1.).start == s.travel(), "Manœuvre sans arrêt");
    constexpr double dt = .025;
    auto prev = s.motion(t0 - dt);
    for (double t = t0; t <= t0 + s.period() + dt; t += dt) {
        const auto a = s.motion(t), b = s.motion(t + s.period());
        require(abs(a.start - b.start) < 1.e-9 && abs(a.doors - b.doors) < 1.e-9,
                "Saut entre deux cycles ou en relecture");
        require(a.start >= -1.e-8 && a.start <= s.travel() + 1.e-8, "Extrémité de voie franchie");
        require(abs(a.speed - prev.speed) < 1.2 * dt && abs(a.speed) < 11., "Accélération excessive");
        require(abs((a.start - prev.start) / dt - .5 * (prev.speed + a.speed)) < .0003,
                "Position de la rame discontinue");
        require(!a.doors || (s.platform && !a.speed && (!a.start || (s.stock == rail::Stock::M2 && a.start == s.travel()))), "Départ portes ouvertes");
        require(!a.speed || (a.speed * a.head > 0.), "Signal de tête inversé");
        prev = a;
    }
}

void contacts(const rail::Service &s) {
    const auto q = rail::profile(s.stock);
    const V r(.093, .054, .093);
    const double t = s.dwell + .5 * s.run - s.phase;
    auto sample = [&](double time) { return s.car(s.motion(time).start, 0); };
    const auto c = sample(t);
    const V p = c.at(q.width + .025, 1.57, 0.);
    const auto hit = rail::contact(p, r, t);
    require(hit.cause && glm::dot(hit.normal, c.lateral()) > .99, "Flanc de train non détecté");
    const V derivative =
        (sample(t + .001).at(q.width + .025, 1.57, 0) - sample(t - .001).at(q.width + .025, 1.57, 0)) / .002;
    require(glm::length(hit.velocity - derivative) < .04, "Vitesse de choc non synchrone");
    require(rail::contact(c.at(0., q.top + .168, -.5 * q.cab), r, t).cause, "Climatisation sans contact");
    require(!rail::contact(c.at(0., q.top + .31, -.5 * q.cab), r, t).cause,
            "Obstacle fictif au-dessus de la rame");
    require(!rail::contact(c.at(0., q.top - .07, q.end() - .075), r, t).cause,
            "Obstacle fictif sur le capot");
    if (s.platform) {
        const auto stopped = s.car(0., 0);
        const double side = stopped.sign * s.platform;
        V entrance = stopped.at(side * q.width, q.floor + .95, q.door(true, 1));
        require(rail::contact(entrance, r, -s.phase).cause, "Porte fermée traversable");
        require(!rail::contact(entrance, r, 4. - s.phase).cause, "Porte ouverte bloquée");
        const double z = q.door(true, 1);
        auto indoors = stopped.at(side * .55, q.floor + .95, z);
        require(!rail::contact(indoors, r, -s.phase).cause, "Vestibule rempli à la fermeture");
        const double t = 1.425 - s.phase, opening = s.motion(t).doors;
        const double face = side * rail::doorX(q, opening);
        require(!rail::contact(stopped.at(face, q.floor + 1., z), r, t).cause,
                "Espace entre les vantaux bloqué");
        for (double offset : {-q.leaf, q.leaf})
            require(rail::contact(stopped.at(face, q.floor + 1., z + offset), r, t).cause,
                    "Vantail coulissant sans contact");
        // A 186 mm wide drone also touches the closed leaf on the 135 mm M2 gap.
        // Probe the short lip in isolation using a 20 mm feeler of the same height.
        const bool narrow = s.stock == rail::Stock::M2;
        const V feeler = narrow ? V(.01, r.y, .01) : r;
        const double x = rail::stepX(s, 1.) - (narrow ? .012 : .054);
        const double top = rail::stepHeight(s, 1., x);
        const auto ramp = rail::contact(stopped.at(side * x, top + .027, z), feeler, 4. - s.phase);
        require(ramp.cause && glm::dot(ramp.normal, stopped.lateral()) * side > .02,
                "Pente du marchepied absente");
        require(!rail::contact(stopped.at(side * x, top + .027, z), feeler, -s.phase).cause,
                "Marchepied encore déployé au départ");
        require(rail::contact(stopped.at(side * x, top, z), feeler, 4. - s.phase).cause,
                "Marchepied sans contact");
        require(!rail::contact(stopped.at(side * x, top + .09, z), feeler, 4. - s.phase).cause,
                "Marchepied trop haut");
    }
}

void checkMesh(const Mesh &m) {
    require(!m.idx.empty() && m.idx.size() % 3 == 0, "Rame sans faces");
    for (size_t j = 0; j < m.idx.size(); j += 3) {
        const auto &p = m.v.at(m.idx[j]), &q = m.v.at(m.idx[j + 1]), &u = m.v.at(m.idx[j + 2]);
        require(glm::length(glm::cross(q.p - p.p, u.p - p.p)) > 1.e-7f, "Face dégénérée");
    }
    for (const auto &v : m.v)
        require(abs(glm::length(v.n) - 1.f) < .001f && std::isfinite(glm::length(v.p)),
                "Sommet ferroviaire invalide");
}

void visibility(const Mesh &m) {
    const gpu::RailBounds bounds(m);
    // Test both directions on a slope, at actual city-scale coordinates.
    for (float sign : {-1.f, 1.f}) {
        const F pivot(4780.f, 22.f, -2520.f), axis = sign * F(.6f, .045f, .8f);
        const F side(axis.z, 0.f, -axis.x);
        struct {
            glm::vec4 pivot, axis;
        } pose{{pivot, 0.f}, {axis, 0.f}};
        require(!bounds.visible(gpu::railView(M(1.f)), pose), "Rame hors champ retenue");
        for (const auto &v : m.v) {
            const F p = pivot + side * v.p.x + U * v.p.y + axis * v.p.z;
            // Even a narrow clip volume touching one vertex must keep the whole instance.
            const auto view = gpu::railView(glm::translate(M(1.f), -p));
            require(bounds.visible(view, pose), "Rame partiellement visible écartée");
        }
    }
}

size_t rendering() {
    size_t bytes = 0, m2Bytes = 0;
    for (int id = 0; id < rail::models; ++id) {
        auto simple = rail::model(2 * id), near = rail::model(2 * id + 1);
        require(simple.idx.size() < near.idx.size(), "Niveau de détail sans effet");
        for (const auto &v : near.v)
            require(v.mat >= 0.f && v.mat <= 4.f, "Matériau incompatible avec la prépasse des trains");
        for (const auto *m : {&simple, &near}) {
            checkMesh(*m);
            visibility(*m);
            // The coach, cab car and moving leaf must light in both LODs.
            // Their fractional codes still round to the original daylight
            // and shadow material. Leave the driver's windscreen dark.
            const bool m2 = id / 3 == int(rail::Stock::M2);
            const bool insert = m == &simple && id % 3 == 2;
            size_t lit = 0;
            for (const auto &v : m->v) {
                if (v.mat == float(int(v.mat)))
                    continue;
                require(m2 && v.mat == (insert ? .375f : .875f), "Code de vitrage hors ligne 2");
                require(int(v.mat + .5f) == (insert ? 0 : 1), "Matériau de jour du vitrage modifié");
                require(abs(v.n.x) > .99f && v.p.y > 1.5f && v.p.y < 2.71f,
                        "Vitrage M2 hors cabine voyageurs");
                ++lit;
            }
            require((lit > 0) == m2 && lit % 8 == 0, "Vitre M2 manquante ou incomplète");
            const auto size = m->v.size() * sizeof(Vertex) + m->idx.size() * sizeof(unsigned);
            if (id / 3 == int(rail::Stock::M2))
                m2Bytes += size;
            else
                bytes += size;
        }
    }
    struct Instance {
        glm::vec4 pivot, axis;
    };
    using Batch = std::vector<Instance>;
    for (auto &s : rail::services()) {
        const auto a = s.car(0, 0);
        for (int quality : {0, 2}) {
            Mesh extras;
            std::array<Batch, 2 * rail::models> groups;
            require(rail::draw(extras, F(a.pivot), -F(a.axis), 4. - s.phase, quality, groups.data()) > 0,
                    "Aucune rame à quai");
            checkMesh(extras);
            const auto &batch = groups[6 * int(s.stock) + 3];
            auto first = std::find_if(batch.begin(), batch.end(), [&](const auto &v) {
                return glm::length(V(v.pivot) - a.pivot) < .001;
            });
            require(first != batch.end() && glm::length(V(first->axis) - a.axis) < .00001,
                    "Pose de rendu déplacée");
            size_t cars = 0, doors = 0;
            for (unsigned k = 0; k < groups.size(); ++k) {
                if (k % 2)
                    for (const auto &pose : groups[k])
                        require(pose.pivot.w >= 0.f, "Fondu dans la prépasse des trains");
                if (k % 6 / 2 == 2)
                    doors += groups[k].size();
                else
                    cars += groups[k].size() * 4 * rail::profile(rail::Stock(k / 6)).doors();
            }
            require(cars == doors, "Portes sans rame ou rame sans portes");
        }
    }
    Mesh extras;
    std::array<Batch, 2 * rail::models> groups;
    require(!rail::draw(extras, F(2810, 7, -901), X, 4., 2, groups.data()) && extras.v.empty(),
            "Convois chargés à Rivoli");
    require(bytes <= 1024 * 1024, "Les modèles ferroviaires dépassent 1 Mio");
    require(m2Bytes > 0 && m2Bytes <= 384 * 1024, "Les modèles partagés de la ligne 2 dépassent 384 Kio");
    return bytes + m2Bytes;
}

// Sparse side probes missed the pillars inside two parked Austerlitz
// trains. Sweep the body too, including the space between the bogies.
void bodyClearance(const Perth &map, const rail::Service &s) {
    if (s.stock == rail::Stock::Metro || s.stock == rail::Stock::M2)
        return;
    const double length = s.parked() ? s.length() : s.strip;
    const V lateral = glm::cross(up, s.direction);
    for (double offset : {-1.08, -.54, 0., .54, 1.08}) {
        const V delta = offset * lateral + 2. * up;
        for (double d = 0.; d < length; d += 10.)
            require(!map.intersects(s.point(d) + delta, s.point(min(d + 10., length)) + delta, V(.32, 1.4, .32)),
                    "Structure dans le volume d’une rame");
    }
}

void platforms(const Perth &map) {
    constexpr int counts[]{9, 13, 12, 10, 3};
    for (const auto &yard : rail::yards::all)
        for (int i = 0; i < counts[int(yard.site)]; ++i)
            for (int side : {-1, 1}) {
                const auto s = yard.line(i, side, rail::Stock::Express, 1, 0.);
                const V toPlatform = double(side) * glm::cross(up, s.direction);
                require(s.edge > 1.55 && s.edge < 1.72, "Distance train-quai excessive ou insuffisante");
                for (double d = .5; d < s.strip; d += 2.) {
                    const V p = s.point(d) + s.edge * toPlatform + .7 * up;
                    const auto floor = map.below(p + .06 * toPlatform, .2);
                    require(floor.supports() && abs(floor.point.y - s.origin.y - rail::platformHeight(s)) < .01,
                            "Bord de quai manquant");
                    require(!map.below(p - .06 * toPlatform, .2), "Quai trop proche du train");
                }
            }
}

// A clear track alone would also pass if the viaduct supports disappeared.
void austerlitzSupports(const Perth &map) {
    const auto &yard = rail::yards::auster;
    for (int i = 0; i < 3; ++i) {
        const auto left = yard.line(i, -1, rail::Stock::Express, 1, 0.);
        const auto right = yard.line(i, 1, rail::Stock::Express, 1, 0.);
        const V axis = glm::cross(left.direction, up);
        for (double d : {71.66, 81.25}) {
            const V center = (left.point(d) + right.point(d)) * .5;
            for (double h : {1., 4., 7.}) {
                const V p = center + h * up;
                require(map.intersects(p - axis, p + axis, V(.06)), "Appui manquant sous le métro à Austerlitz");
            }
        }
    }
}

size_t clearance(const Perth &map, const rail::Service &s) {
    const auto q = rail::profile(s.stock);
    const bool bend = s.site == rail::Site::Bastille;
    // Both metro routes bend. The viaduct also climbs over the riverbanks.
    const auto stride = bend || s.viaduct ? .123 : 1.55;
    const int steps = s.parked() ? 0 : int(ceil(s.travel() / stride));
    size_t count = 0;
    for (int st = 0; st <= steps; ++st) {
        const double d = steps ? s.travel() * st / steps : 0.;
        for (int i = 0; i < s.count; ++i) {
            auto c = s.car(d, i);
            for (double side : {-1., 1.}) {
                if (i) {
                    auto prev = s.car(d, i - 1);
                    const V a = prev.at(q.width * side * prev.sign, 0, q.end() * prev.sign);
                    const V b = c.at(q.width * side * c.sign, 0, -q.end() * c.sign);
                    require(glm::dot(b - a, c.axis) > .19, "Intercirculation écrasée dans le virage");
                }
                for (double z : {-q.bogie(), q.bogie()}) {
                    V p = c.at((s.track && s.stock != rail::Stock::M2 ? .751 : bend ? .8105 : .7175) * side, 0, z);
                    auto ground = map.below(p + .11 * up, .20);
                    require(ground && abs(ground.point.y - p.y) < .013, "Bogie à côté du rail");
                }
                for (int k = 0; k <= 9; ++k) {
                    const double z = std::lerp(-q.end(), q.end(), k / 9.);
                    for (double h : {q.floor - .135, q.top * .58, q.top - .19}) {
                        V p = c.at(side * (q.width + .013), h, z);
                        require(!map.intersects(p, p, V(.035)),
                                "Flanc contre un pilier ou une rame préexistante");
                        ++count;
                    }
                }
            }
            if (s.platform && (!st || (s.stock == rail::Stock::M2 && st == steps))) {
                const int side = c.sign * s.platform;
                for (int k = 0; k < q.doors(); ++k) {
                    const double z = q.door(c.cab, k);
                    V p = c.at(side * (s.edge + .183), 0, z);
                    auto step = map.below(p + up, 1.8);
                    require(step && abs(step.point.y - p.y - rail::platformHeight(s)) < .055, "Porte hors quai");
                    for (double u : {-q.leaf, 0., q.leaf}) {
                        V a = c.at(side * rail::stepX(s, 1.), q.floor - .02, z + u);
                        V b = c.at(side * rail::doorX(q, 1.), q.floor - .02, z + u);
                        require(!map.intersects(a, b, V(.014)), "Marchepied dans un support");
                    }
                }
            }
        }
    }
    return count;
}
} // namespace

int main() {
    const auto &map = perthMap(true);
    platforms(map);
    austerlitzSupports(map);
    // Two roof slivers in the first block, nine in the second. Check the
    // shared render/contact loader, including the remaining building faces.
    for (unsigned block : {14754u, 14804u}) {
        const auto mesh = map.metro.load(block);
        require(mesh.size() == (block == 14754 ? 10u : 654u) * 3, "Toitures voisines de Saint-Lazare");
        for (size_t j = 0; j < mesh.size(); j += 3)
            require(!rail::detachedLazareRoof(mesh.data() + j), "Pan de toiture au-dessus des voies");
    }
    size_t probes = 0, active = 0, metro = 0;
    for (const auto &s : rail::fleet()) {
        if (!s.parked() && s.stock != rail::Stock::Metro && s.stock != rail::Stock::M2) {
            require(s.travel() >= s.junction(), "La rame ne libère jamais le quai");
            const auto out = s.motion(s.dwell + s.run * .5 - s.phase);
            const auto in = s.motion(s.period() - s.run * .5 - s.phase);
            require(out.speed > 0. && in.speed < 0. && abs(out.start - in.start) < 1.e-7,
                    "Trajets aller et retour désaccordés");
        }
        schedule(s);
        contacts(s);
        bodyClearance(map, s);
        probes += clearance(map, s);
        active += !s.parked();
        metro += s.stock == rail::Stock::Metro || s.stock == rail::Stock::M2;
    }
    require(active == 32 && metro == 6 && rail::parked().size() == 14, "Inventaire ferroviaire");
    std::array<unsigned, unsigned(rail::Site::Count)> passengerLines{};
    for (const auto &s : rail::services()) {
        require(!s.parked(), "Rame au garage comptée dans les circulations");
        if (s.platform)
            ++passengerLines[unsigned(s.site)];
    }
    require(passengerLines == decltype(passengerLines){5, 5, 3, 2, 2, 2, 2, 7},
            "Une gare a perdu une desserte à quai");
    // A long wait at one platform is fine, an entirely frozen terminal isn't.
    for (double t = 0.; t < 300.; t += .25) {
        bool moving = false;
        for (const auto &s : rail::services())
            if (s.site == rail::Site::Lyon && abs(s.motion(t).speed) > .25)
                moving = true;
        require(moving, "Aucune circulation à Paris-Lyon");
    }
    for (unsigned id : {13511, 13512, 13520, 13521, 13522, 13537, 13538}) {
        const auto vertices = map.metro.load(id);
        require(!vertices.empty(), "Secteur de gare vide");
        for (size_t i = 0; i < vertices.size(); i += 3)
            require(!rail::detachedRoof(vertices.data() + i), "Ancienne lucarne au-dessus des voies");
    }
    auto bytes = rendering();
    std::cout << active << " rames mobiles dont " << metro << " métros, " << probes
              << " contrôles de gabarit et " << bytes << " octets de modèles\n";
}
