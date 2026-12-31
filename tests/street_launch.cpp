#include "menu/street_plan.hpp"
#include <iostream>

using namespace ik;
namespace sl = ik::street_launch;

namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}

int street(std::string_view name) {
    auto ids = nav::search(name);
    require(!ids.empty() && sl::validStreet(ids.front()) && nav::places()[ids.front()].name == name,
            "Missing test street");
    return ids.front();
}

// Exercise the decimetre and integer degree values handed to the game.
sl::Request plan(int id) {
    auto r = sl::target(id);
    r.x = std::round(r.x * 10.) / 10.;
    r.z = std::round(r.z * 10.) / 10.;
    r.heading = std::fmod(std::round(r.heading), 360.);
    return r;
}

void departure() {
    const int id = street("Rue Montorgueil");
    Flight f;
    std::ifstream config("flight.cfg");
    require(config && f.c.load(config), "Invalid aircraft configuration");
    f.env.breeze = 0;
    auto r = plan(id);
    const auto preview = sl::inspect(id, r);
    require(preview.ok && preview.fallback >= 0, "Montorgueil unavailable");
    require(sl::nearStreet(id, r) && sl::inspect(r).ok, "Invalid closest segment");
    require(!sl::validStreet(-1) && !sl::validStreet(int(nav::places().size())) &&
                !sl::validStreet(int(nav::places().size()) - 1),
            "Invalid street ID accepted");
    auto result = sl::launch(f, id, r);
    require(result.ok && result.position == preview.position && f.a.p == preview.position &&
                result.fallback == preview.fallback,
            "Launch moved after preview");
    require(f.started && f.paris && f.perth && f.unlimited && f.freeFly && f.mode == GPS && !f.grounded &&
                !f.crashed && !f.rush.active && f.a.rpm > 0 && f.anchor == f.a.p,
            "Invalid hover state");
    const auto surface = f.groundBelow(6);
    require(surface.supports() && std::abs(f.a.p.y - surface.point.y - r.height) < .001,
            "Incorrect height above local ground");
    for (int i = 0; i < 480; ++i)
        f.tick({});
    require(!f.grounded && !f.crashed && glm::distance(f.a.p, result.position) < .05, "Unstable takeoff");
    for (int i = 0; i < 240; ++i)
        f.tick({.40});
    require(!f.grounded && !f.crashed && f.a.p.y > result.position.y + .2, "Blocked ascent");
    for (int heading : {0, 90, 180, 270, 359}) {
        r.heading = heading;
        r.height = heading ? 2 : 30;
        require(sl::launch(f, id, r).ok && f.streetTime() == 0. && glm::length(f.a.v) == 0., "Bad restart");
        const auto angle = glm::radians(double(heading));
        require(glm::distance(Flight::flatForward(f.a.q), V(sin(angle), 0., -cos(angle))) < 1.e-9,
                "Invalid compass orientation");
    }
}

void refusals() {
    const int id = street("Passage des Panoramas");
    auto r = plan(id);
    Flight f;
    require(sl::launch(f, id, r).ok, "Low takeoff in gallery");
    const auto before = f.a.p;
    r.height = 15.;
    const auto roof = sl::launch(f, id, r);
    require(!roof.ok && roof.issue == sl::Issue::Obstacle && roof.fallback >= 0 && f.a.p == before,
            "Crossed a canopy or silently moved the aircraft");
    Flight pad;
    pad.launchParis(unsigned(roof.fallback));
    require(pad.grounded && !pad.crashed, "Bad fallback");
    auto bad = [&](sl::Request attempt, sl::Issue issue) {
        const auto check = sl::launch(f, id, attempt);
        require(!check.ok && check.issue == issue && f.a.p == before, "Invalid launch or changed flight");
    };
    bad({r.x, r.z, 1.}, sl::Issue::Invalid);
    bad({r.x, r.z, 31.}, sl::Issue::Invalid);
    bad({r.x, r.z, 5., 360.}, sl::Issue::Invalid);
    bad({NAN, r.z}, sl::Issue::Invalid);
    bad({r.x, r.z, INFINITY}, sl::Issue::Invalid);
    bad({10000., -10000.}, sl::Issue::Outside);
    bad(plan(street("Rue de Rivoli")), sl::Issue::OffStreet);
    const auto edge = street("Accès Parking Bergson");
    require(sl::inspect(edge, plan(edge)).issue == sl::Issue::Ground, "Unsafe ground accepted");
    // Search a few real streets, keeping this independent of traffic flow presets.
    bool occupied = false;
    for (int n = 0; n < int(nav::places().size()) && !occupied; ++n) {
        if (!sl::validStreet(n))
            continue;
        auto check = sl::launch(f, n, plan(n));
        if (check.issue == sl::Issue::Traffic) {
            occupied = true;
            require(!check.ok && check.fallback >= 0, "No alternative for moving obstacle");
        }
    }
    require(occupied, "No moving obstacles detected in Paris");
}

void easternDepartures() {
    for (auto name : {"Chemin Denon", "Chemin des Chèvres", "Passage Moulin",
                      "Passage Ormeaux Grands Champs", "Rue Fernand Raynaud"}) {
        int id = street(name);
        menu::StreetPlan suggestion;
        suggestion.select(id);
        const auto r = suggestion.point;
        const auto centre = plan(id);
        require(suggestion.validation.ok && r.height == 5. && sl::nearStreet(id, r) &&
                    std::hypot(r.x - centre.x, r.z - centre.z) <= 30., "Invalid eastern street proposal");
        Flight f;
        f.env.breeze = false;
        const auto launch = sl::launch(f, id, r);
        require(launch.ok && launch.position == suggestion.validation.position, "Eastern takeoff rejected");
        for (int tick = 0; tick < 960; ++tick)
            f.tick({});
        require(!f.done && !f.crashed && !f.grounded && glm::distance(f.a.p, launch.position) < .05,
                "Unstable hover above eastern street");
    }
}

void audit() {
    std::array<int, 8> counts{};
    int recovered = 0;
    double farthest = 0.;
    for (int id = 0; id < int(nav::places().size()); ++id) {
        if (!sl::validStreet(id))
            continue;
        const auto r = plan(id);
        require(sl::nearStreet(id, r), "Not on selected street");
        const auto result = sl::inspect(id, r);
        ++counts[size_t(result.issue)];
        if (!result.ok) {
            menu::StreetPlan suggestion;
            suggestion.select(id);
            const auto draft = suggestion.point;
            const double moved = std::hypot(r.x - draft.x, r.z - draft.z);
            require(suggestion.id == id && sl::nearStreet(id, draft) && draft.height == r.height &&
                        moved <= 30., "Suggestion outside selected street");
            if (suggestion.validation.ok) {
                ++recovered;
                farthest = std::max(moved, farthest);
                Flight flight;
                require(sl::launch(flight, id, draft).ok, "Suggestion rejected by flight");
                suggestion.point = r;
                suggestion.check();
                require(!suggestion.validation.ok && suggestion.point.x == r.x &&
                            suggestion.point.z == r.z, "Manual selection overwritten");
            } else {
                require(moved == 0., "Failed proposal moved the marker");
                const auto proposal = suggestion.nearby;
                if (proposal.street >= 0) {
                    require(proposal.street != id && proposal.metres <= suggestion.siteDistance() &&
                            proposal.metres <= 120., "Nearby takeoff outside search area");
                    require(suggestion.previewNearby() && suggestion.validation.ok &&
                            suggestion.id == proposal.street && !suggestion.previewNearby(),
                            "Nearby preview did not match the proposal");
                    Flight flight;
                    require(sl::launch(flight, suggestion.id, suggestion.point).ok, "Nearby launch failed");
                    suggestion.id = id;
                    suggestion.point = r;
                    suggestion.check();
                    require(!suggestion.validation.ok && !suggestion.previewNearby(),
                            "Manual pin kept a stale alternative");
                } else {
                    require(std::isfinite(suggestion.siteDistance()), "Missing alternative site");
                }
            }
        }
        require(result.fallback >= 0 && size_t(result.fallback) < parisSites.size(), "Missing fallback");
        require(result.ok == (result.issue == sl::Issue::None), "Inconsistent assessment");
    }
    std::cout << "Recovered suggestions: " << recovered << ", accepted after search " << counts[0]+recovered
              << ", maximum adjustment " << farthest << " m" << std::endl;
    std::cout << "Street centres checked: " << std::accumulate(counts.begin(), counts.end(), 0)
              << ", accepted " << counts[0] << ", ground " << counts[4] << ", overhead " << counts[5]
              << ", traffic " << counts[6] << std::endl;
}
} // namespace

int main(int argc, char **argv) try {
    departure();
    refusals();
    easternDepartures();
    if (argc == 2 && std::string_view(argv[1]) == "--all-streets")
        audit();
    std::cout << "Street launch: hover, heading, ascent, geometry, traffic and fallback verified\n";
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
