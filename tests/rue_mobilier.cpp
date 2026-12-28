#include "quais_rambuteau.hpp"
#include "furniture.hpp"
#include "../tools/furniture_survey.hpp"
#include <iostream>

using namespace ik;
namespace f = furniture;
void check(bool valid, const char* message) {
    if (!valid)
        throw std::runtime_error(message);
}

int main() {
    struct Pose { glm::vec4 pivot, axis; };
    std::array<std::vector<Pose>, f::models * 2> groups;
    f::Survey survey(true);
    int bikes = 0, bins = 0, probes = 0, near = 0, far = 0, oldNear = 0, oldFar = 0;
    double walkGap = 1e5, tableGap = 1e5;
    for (const auto &i : f::parisItems) {
        if (i.finish == f::Finish::Standard)
            continue;
        const auto kind = i.modelKind();
        auto anchor = i;
        check(survey.place(anchor, i.position.y + .16f), "Incompatible placement");
        check(std::abs(anchor.position.y - i.position.y) < .001f, "Ground mismatch");
        for (auto &t : cafe::rambuteauTables)
            tableGap = std::min(tableGap, i.planDistance(V(t.center)));
        f::visit(true, i.position, 9.f, [&](const f::Item &other) {
            check(&i == &other || !f::tooClose(i, other), "Duplicated furniture");
        });
        auto hit = [&](F point) {
            return f::contact(true, V(point), V(.047, .035, .047)).cause != nullptr;
        };
        check(!hit(i.at(0, i.extent().y + .12f, 0)), "Phantom obstacle above item");
        if (kind == f::Kind::Courier) {
            check(hit(i.at(.124f, .875f, .57f)), "No basket contact");
            check(hit(i.at(.124f, .337f, .544f)), "Wheel missed");
            check(!hit(i.at(-.42f, .57f, 0)), "Aisle blocked");
            ++bikes;
        } else {
            check(kind == f::Kind::Tulipe && hit(i.at(0, .915f, .192f)), "No bin rim");
            check(!hit(i.at(0, 1.075f, -.214f)), "Old post still collidable");
            ++bins;
        }
        for (int level : {0, 1}) {
            const int index = 2 * int(kind) + level;
            const auto tris = f::model(index).idx.size() / 3;
            const auto old = f::model(2 * int(kind == f::Kind::Courier ? f::Kind::Rack : f::Kind::Bin) + level).idx.size() / 3;
            (level ? near : far) += tris;
            (level ? oldNear : oldFar) += old;
            for (auto &g : groups)
                g.clear();
            f::draw(true, i.at(0, 1.2f, level ? 6.f : 90.f), -i.axis, 2, groups.data());
            int seen = 0;
            for (int j = 0; j < int(groups.size()); ++j)
                for (auto &v : groups[j])
                    if (F(v.pivot) == i.position) {
                        ++seen;
                        check(index == j && F(v.axis) == i.axis, "Incorrect model or LOD");
                    }
            check(seen == 1, "Missing or double instance");
        }
        for (const auto &w : rambuteau::ways) {
            const auto &c = w.route;
            for (int j = 0; j <= int(std::lround((c.length + 2. * c.width) * 10.)); ++j)
                for (int k = -3; k <= 3; ++k) {
                    const auto p = city_walks::ground(c, {.1f * j - c.width, k * c.width / 3.f, 1, 0},
                                                      rambuteau::grades).point;
                    walkGap = std::min(walkGap, i.planDistance(V(p)));
                    ++probes;
                }
        }
    }
    check(bikes == 2 && bins == 1 && walkGap > .5 && tableGap > 2.1, "Coverage or clearance");
    check(near - oldNear < 2200 && far - oldFar < 700, "Street furniture budget");
    for (auto &i : f::perthItems)
        check(i.finish == f::Finish::Standard, "Perth changed");
    std::cout << "Bikes " << bikes << " bin " << bins << " probes " << probes << " walk gap " << walkGap
              << " table gap " << tableGap << " near " << oldNear << " -> " << near << " far "
              << oldFar << " -> " << far << "\n";
}
