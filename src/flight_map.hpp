#pragma once
#include "sim.hpp"
#include "flight_destination.hpp"
#include "paris_outline.hpp"
#include "i18n.hpp"
#include <optional>
#include <cstdio>

namespace ik::nav {
struct FlightMap : FlightDestination {
    bool enabled = false;
    struct Stroke {
        F2 a, b;
        float length;
    };
    struct Label {
        F2 point;
        std::string name;
        bool landmark;
    };
    std::vector<Label> labels;
    std::vector<Stroke> roads, border;
    F2 anchor{}, centre{}, half{};
    float metres = 1;
    int street = -1;
    bool large = false;
    std::optional<V> customHome;
    V homePosition(const Flight &f) const {
        if (customHome)
            return *customHome;
        return f.departure ? f.sites()[f.departure].probe : f.port();
    }
    void reset() {
        customHome.reset();
        closeMap();
        returning = false;
    }
    void configure(bool active, int target) {
        reset();
        enabled = active;
        destination = enabled && target >= 0 && target < int(places().size()) ? target : -1;
    }
    bool available(const Flight &f, bool automatic) const {
        return enabled && f.paris && f.perth && f.freeFly && !automatic && !f.rush.active && !f.crashed;
    }
    void toggleHome() {
        returning = !returning;
        stamp = -1;
    }
    static int bearing(F2 delta) {
        if (glm::length(delta) < .01f)
            return 0;
        return (360 + int(std::lround(glm::degrees(std::atan2(delta.x, -delta.y))))) % 360;
    }
    static std::string shorten(std::string_view s, size_t count) {
        size_t i = 0;
        while (i < s.size() && count--) {
            ++i;
            while (i < s.size() && (s[i] & 0xc0) == 0x80)
                ++i;
        }
        return i == s.size() ? std::string(s) : std::string(s.substr(0, i)) + "...";
    }
    // Clip on the CPU. Neither backend needs a new scissor or an extra draw.
    void stroke(F2 a, F2 b) {
        a = (a - centre) / metres;
        b = (b - centre) / metres;
        F2 v = b - a;
        float start = 0, end = 1;
        for (int i = 0; i < 2; ++i) {
            if (std::abs(v[i]) < .0001f) {
                if (std::abs(a[i]) > half[i])
                    return;
                continue;
            }
            float l = (-half[i] - a[i]) / v[i], r = (half[i] - a[i]) / v[i];
            start = std::max(start, std::min(l, r));
            end = std::min(end, std::max(l, r));
            if (end <= start)
                return;
        }
        float length = glm::length(v) * (end - start);
        if (length >= .75f)
            roads.push_back({a + v * start, a + v * end, length});
    }
    void refresh(double now, F2 pos, F2 target, F2 size) {
        if (large == expanded && size == half && stamp >= 0 && now >= stamp && now - stamp < .2 &&
            glm::distance(anchor, pos) < 20)
            return;
        large = expanded;
        half = size;
        stamp = now;
        anchor = pos;
        street = nearest(pos.x, pos.y, 24);
        centre = large ? (pos + target) * .5f : pos;
        auto d = glm::abs(target - pos);
        metres = large ? std::max({1.3f, d.x / (2 * half.x - 80), d.y / (2 * half.y - 80)}) : 1.65f;
        border.clear();
        parisBorder(centre, half - F2(1), metres, [&](F2 a, F2 b) {
            // Merge short, nearly collinear strokes at city-wide scales.
            // Never join distinct arcs clipped by the side of the panel.
            if (!border.empty() && glm::distance(border.back().b, a) < .001f) {
                auto &tail = border.back();
                const auto u = b - tail.a, v = a - tail.a;
                const float length = glm::length(u);
                if (length < 12.f && std::abs(u.x * v.y - u.y * v.x) < .05f * length) {
                    tail.b = b;
                    tail.length = length;
                    return;
                }
            }
            if (const float length = glm::distance(a, b); length > .001f)
                border.push_back({a, b, length});
        });
        roads.clear();
        nearby(centre.x, centre.y, glm::length(half) * metres,
               [&](double x, double z, double X, double Z) { stroke(F2(x, z), F2(X, Z)); });
        // The contour and roads share the same fixed HUD vertex buffer.
        const size_t budget = !large ? 280 : editing ? 1700 : 2400;
        const size_t limit = budget - std::min(budget, border.size());
        if (roads.size() > limit) {
            std::nth_element(roads.begin(), roads.begin() + limit, roads.end(),
                             [](auto &a, auto &b) { return a.length > b.length; });
            roads.resize(limit);
        }
        labels.clear();
        if (!large)
            return;
        // Reserve the course line, compass, and margins. Landmarks take priority.
        F2 a = (pos - centre) / metres, v = (target - pos) / metres;
        for (bool landmark : {true, false}) {
            for (const auto &place : places()) {
                if (labels.size() >= (editing ? 8u : 14u))
                    return;
                if (place.landmark != landmark)
                    continue;
                F2 q = (F2(place.x, place.z) - centre) / metres;
                if (std::abs(q.x) > half.x - 114 || std::abs(q.y) > half.y - 30)
                    continue;
                auto along = std::clamp(glm::dot(q - a, v) / std::max(.01f, glm::dot(v, v)), 0.f, 1.f);
                if (glm::distance(q, a + along * v) < 114)
                    continue;
                if (std::any_of(labels.begin(), labels.end(), [&](const Label &other) {
                        auto gap = glm::abs(q - other.point);
                        return gap.x < 220 && gap.y < 62;
                    }))
                    continue;
                if (!landmark && !place.name.starts_with("Rue ") && !place.name.starts_with("Avenue ") &&
                    !place.name.starts_with("Boulevard ") && !place.name.starts_with("Place "))
                    continue;
                labels.push_back({q, shorten(place.name, 23), landmark});
            }
        }
    }
    template <class Painter> void draw(Painter &d, const Flight &f, float w, float h) {
        using Color = glm::vec4;
        const Color ink{.025f, .064f, .094f, .94f}, slate{.07f, .145f, .19f, 1},
            streetInk{.29f, .42f, .48f, 1}, mint{.32f, 1, .81f, 1}, amber{1, .74f, .27f, 1},
            white{.95f, .97f, 1, 1};
        auto text = [&](std::string s, float x, float y, float pt, Color c, float align = 0) {
            if constexpr (requires { d.v; })
                d.label(s, x, y, pt, c, 1, 0, align);
            else
                d.label(s, x, y, pt, c, 1, align);
        };
        const int shown = editing ? selected() : destination;
        const bool returningHome = !editing && returning;
        const bool guiding = returningHome || shown >= 0;
        const V home = homePosition(f);
        F2 pos(f.a.p.x, f.a.p.z), goal = pos;
        std::string_view name = tr("Vol libre", "Free flight");
        nearX = pos.x;
        nearZ = pos.y;
        if (returningHome) {
            goal = F2(home.x, home.z);
            name = tr("Retour au départ", "Launch point");
        } else if (guiding) {
            auto &p = places()[shown];
            goal = F2(p.x, p.z);
            name = p.name;
        }
        constexpr float panel = 376;
        float x = 24, y = expanded ? 24 : 128, width = expanded ? w - 48 - (editing ? panel + 8 : 0) : 222,
              height = expanded ? h - 48 : 200;
        float top = expanded ? 60 : 29, bottom = expanded ? 94 : 49;
        F2 size(width - 16, height - top - bottom), origin(x + width / 2, y + top + size.y / 2);
        refresh(f.flying, pos, goal, size / 2.f);
        d.box(x, y, width, height, ink);
        d.box(x + 8, y + top, size.x, size.y, slate);
        for (auto &r : roads)
            d.line(origin + r.a, origin + r.b, expanded ? 1.6f : 1.15f, streetInk);
        for (const auto &r : border)
            d.line(origin + r.a, origin + r.b, expanded ? 2.3f : 1.8f, Color{1.f, .60f, .52f, 1.f});
        for (const auto &label : labels) {
            F2 q = origin + label.point;
            text(label.name, q.x + 1, q.y + 1, 13, ink, .5f);
            text(label.name, q.x, q.y, 13, label.landmark ? mint : white, .5f);
        }
        F2 here = origin + (pos - centre) / metres;
        F2 delta = goal - pos;
        float dist = glm::length(delta);
        bool arrived = guiding && dist <= 15;
        if (guiding) {
            auto v = (goal - centre) / metres;
            auto edge = half - F2(7);
            auto end = origin + v / std::max({1.f, std::abs(v.x) / edge.x, std::abs(v.y) / edge.y});
            if (glm::distance(end, here) > 3)
                d.line(here, end, 2.f, amber);
            d.box(end.x - 5, end.y - 5, 10, 10, amber);
            d.box(end.x - 2, end.y - 2, 4, 4, ink);
        }
        auto nose = Flight::flatForward(f.a.q);
        F2 n(nose.x, nose.z), side(-n.y, n.x);
        for (float sign : {-1.f, 1.f}) {
            F2 wing = here - 6.f * n + sign * 6.f * side;
            d.line(wing, here + 9.f * n, 4, ink);
            d.line(wing, here + 9.f * n, 2.4f, mint);
            d.line(wing, here - 3.f * n, 2.4f, mint);
        }
        d.box(x + 12, y + top + 4, 20, 20, ink);
        text("N", x + 22, y + top + 19, 13, white, .5f);
        auto current = street < 0 ? std::string_view("Paris") : places()[street].name;
        char status[96];
        if (arrived)
            std::snprintf(status, sizeof status, "%s", tr("Sur zone", "Arrived"));
        else if (guiding)
            std::snprintf(status, sizeof status, "%03d°    %.0f m", bearing(delta), dist);
        else
            std::snprintf(status, sizeof status, tr("Cap %03d°", "Heading %03d°"), bearing(n));
        if (expanded) {
            text(tr("PARIS · 62,85 km²    /    VOL EN PAUSE", "PARIS · 62.85 km²    /    FLIGHT PAUSED"), x + 18, y + 23, 13, mint);
            text(shorten(current, editing ? 29 : 40), x + 18, y + 47, 17, white);
            text("© OpenStreetMap", x + width - 22, y + height - bottom - 8, 11, white, 1);
            text(status, x + width - 18, y + 41, 20, amber, 1);
            const bool starred = !returningHome && shown >= 0 && favorites.contains(shown);
            const auto title = editing && !guiding ? tr("Aucune sélection", "No selection") : name;
            text(shorten(title, editing ? 37 : 54), x + 18, y + height - 64, 17, guiding ? amber : white);
            if (editing) {
                text(tr("APERÇU    /    À vol d'oiseau", "PREVIEW    /    Straight line"), x + 18,
                     y + height - 37, 13, mint);
                text(tr("Le vol reste en pause jusqu'à la fermeture de la carte.",
                        "Flight stays paused until the map closes."),
                     x + 18, y + height - 15, 13, white);
                const float left = x + width + 8, x0 = left + 16, x1 = left + panel - 16;
                d.box(left, y, panel, height, ink);
                text(favoriteOnly ? tr("MES FAVORIS", "MY FAVORITES") : tr("DESTINATION", "DESTINATION"), x0,
                     y + 30, 17, mint);
                const int total = int(results.size());
                const int page = cursor / pageSize;
                const int pages = (total + pageSize - 1) / pageSize;
                if (total)
                    text(std::to_string(page + 1) + " / " + std::to_string(pages), x1, y + 30, 14, white, 1);
                d.box(x0, y + 46, panel - 32, 40, slate);
                auto value = std::string_view(query);
                if (value.size() > 32) {
                    value.remove_prefix(value.size() - 32);
                    while (!value.empty() && (value.front() & 0xc0) == 0x80)
                        value.remove_prefix(1);
                }
                text(query.empty() ? tr("Saisir une rue ou un lieu...", "Type a street or landmark...")
                                   : std::string(value) + "|",
                     x0 + 10, y + 72, 15, white);
                const auto message = favoriteError      ? tr("Favoris indisponibles", "Favorites unavailable")
                                     : !query.empty()   ? tr("Résultats", "Results")
                                     : favoriteOnly     ? tr("Lieux enregistrés", "Saved places")
                                     : destination >= 0 ? tr("Cible actuelle, puis par distance",
                                                             "Current target, then by distance")
                                                        : tr("Par distance", "By distance");
                text(message, x0, y + 112, 13, favoriteError ? amber : white);
                text(std::to_string(total), x1, y + 112, 13, mint, 1);
                if (!total) {
                    text(favoriteOnly && query.empty() ? tr("Aucun favori", "No favorites yet")
                                                       : tr("Aucun résultat", "No results"),
                         x0, y + 156, 16, white);
                    if (favoriteOnly && query.empty()) {
                        text(tr("Tab / X ou Carré   Voir les lieux", "Tab / X or Square   Show places"), x0,
                             y + 187, 14, mint);
                        text(tr("F2 / Y ou Triangle   Ajouter", "F2 / Y or Triangle   Add"), x0, y + 211, 14,
                             mint);
                    }
                }
                const float row = std::min(57.f, (height - 291) / pageSize);
                for (int i = page * pageSize; i < std::min(total, (page + 1) * pageSize); ++i) {
                    const int id = results[i];
                    const auto &place = places()[id];
                    const float ty = y + 126 + (i % pageSize) * row;
                    const bool focus = i == cursor;
                    d.box(x0, ty, panel - 32, row - 3, focus ? mint : slate);
                    if (favorites.contains(id)) {
                        d.box(x0 + 9, ty + row * .5f - 6, 9, 9, focus ? ink : amber);
                    }
                    text(shorten(place.name, 28), x0 + 25, ty + row * .5f + 3, 14, focus ? ink : white);
                    const int distance = int(std::lround(std::hypot(place.x - pos.x, place.z - pos.y)));
                    text(std::to_string(distance) + " m", x1 - 9, ty + row * .5f + 3, 12, focus ? ink : mint,
                         1);
                }
                const float foot = y + height - 141;
                text(tr("Flèches / Croix    Haut, bas    G/D par page",
                        "Arrows / D-pad    Up, down    L/R for pages"),
                     x0, foot, 13, white);
                text(favoriteOnly
                         ? tr("Tab / X ou Carré    Tous les lieux", "Tab / X or Square    All places")
                         : tr("Tab / X ou Carré    Mes favoris", "Tab / X or Square    My favorites"),
                     x0, foot + 24, 13, white);
                text(starred
                         ? tr("F2 / Y ou Triangle    Retirer des favoris", "F2 / Y or Triangle    Unfavorite")
                         : tr("F2 / Y ou Triangle    Ajouter aux favoris",
                              "F2 / Y or Triangle    Add favorite"),
                     x0, foot + 48, 13, amber);
                text(tr("Suppr / R3    Effacer la destination", "Del / R3    Clear destination"), x0,
                     foot + 72, 13, white);
                text(tr("Échap / B ou Rond    Annuler", "Esc / B or Circle    Cancel"), x0, foot + 96, 13,
                     white);
                text(tr("Entrée / A ou Croix    Confirmer", "Enter / A or Cross    Confirm"), x0, foot + 122,
                     15, mint);
            } else {
                text(tr("N / X ou Carré   Destination       Début / Y ou Triangle   Retour au départ",
                        "N / X or Square   Destination       Home / Y or Triangle   Launch point"),
                     x + 18, y + height - 39, 14, mint);
                text(tr("M / B ou Rond   Reprendre      Guidage à vol d'oiseau",
                        "M / B or Circle   Resume      Straight-line guidance"),
                     x + 18, y + height - 15, 14, white);
                if (favoriteError)
                    text(tr("Favoris indisponibles", "Favorites unavailable"), x + width - 148,
                         y + height - 15, 14, amber, 1);
                else if (guiding && !returning)
                    text(starred ? tr("F2   Retirer des favoris", "F2   Unfavorite")
                                 : tr("F2   Ajouter aux favoris", "F2   Add favorite"),
                         x + width - 148, y + height - 15, 14, amber, 1);
            }
            float bar = metres < 2 ? 100 : metres < 6 ? 250 : 500;
            float right = x + width - 20;
            d.line({right - bar / metres, y + height - 36}, {right, y + height - 36}, 2, white);
            text(std::to_string(int(bar)) + " m", right, y + height - 15, 13, white, 1);
        } else {
            text(shorten(current, 21), x + 11, y + 20, 13, white);
            text(shorten(name, 22), x + 11, y + height - 29, 13, guiding ? amber : white);
            text(status, x + 11, y + height - 10, 12, arrived ? mint : white);
            text(tr("M  Carte", "M  Map"), x + width - 11, y + height - 10, 12, mint, 1);
        }
    }
};
} // namespace ik::nav
