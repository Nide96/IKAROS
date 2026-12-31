#pragma once
#include <ctime>
namespace ik::menu {
inline void View::passportView(const PassportPage &page) {
    using Page = PassportPage;
    const auto &p = page.profile;
    const float y = top, w = right - left, section = y + 196;
    constexpr Color paper = 0x112536, gold = 0xffc571, silver = 0xd1dfef, bronze = 0xe59a71;
    c.emblem(left + 23, y + 53);
    c.label(tr("Passeport du pilote", "Pilot passport"), left + 62, y + 64, 34, text, Bold);
    c.label("IKAROS    /    0.70.0-rc.1", right - 238, y + 59, 16, mint, Mono, 1);
    mysteryButton({right - 210, y + 29, 210, 47}, SDLK_ESCAPE,
                  std::string(backKey()) + tr("    Retour", "    Back"), text);
    c.rule(left, y + 99, w);
    const char *names[]{tr("Profil", "Profile"), tr("Palmarès", "Records"), tr("Album", "Album"),
                        tr("Carte de Paris", "Paris map")};
    const float step = (w + 10) / 4;
    for (int i = 0; i < 4; i++) {
        Rect r{left + i * step, y + 120, step - 10, 52};
        bool hot = button(r, PassportTab, i), on = page.tab == i;
        c.box(r, mint, on ? 1.f : hot ? .21f : .07f, 7);
        c.label(names[i], r.x + r.w / 2, r.y + 33, 19, on ? ink : text, Bold, .5);
    }
    const bool preferVulkan = m.preferVulkan();
    const int id = page.selected(preferVulkan);
    const auto &e = page.entry(id);
    const bool timed = id >= Page::firstTrial;
    auto title = [&](int n) -> std::string {
        if (n < Page::photos)
            return page.entry(n).completed() ? mystery::places[n].name() : mysteryTitle(n);
        if (n == Page::photos)
            return activity(Settings::blueHour);
        if (n == Page::train)
            return activity(Settings::trainFollow);
        if (n == Page::lastTrain)
            return activity(Settings::lastTrain);
        return cityTrials.at(n - Page::firstTrial).name();
    };
    auto score = [&](const passport::Entry &e) {
        if (e.seconds > 0)
            return fpvValue(e.seconds, 3) + " s";
        if (e.score >= 0)
            return std::to_string(e.score) + " / 100";
        return std::string(tr("À tenter", "Unplayed"));
    };
    auto metal = [&](Medal medal) {
        return medal == Medal::Gold     ? gold
               : medal == Medal::Silver ? silver
               : medal == Medal::Bronze ? bronze
                                        : muted;
    };
    auto metric = [&](float x, float row, float width, const std::string &value, const char *label,
                      Color color) {
        c.label(value, x, row, 27, color, Bold, 0, 0, width - 10);
        c.label(label, x, row + 30, 16, muted, Regular, 0, 0, width - 10);
    };
    auto count = [](int a, int b) { return std::to_string(a) + " / " + std::to_string(b); };
    auto next = [&](float x, float width) {
        const Rect preview{x, section + 55, width, 286};
        const char *heading = tr("PROCHAINE ÉNIGME", "NEXT MYSTERY");
        std::string detail;
        if (timed) {
            const auto &course = cityTrials[id - Page::firstTrial];
            heading = e.completed() ? tr("RECORD À BATTRE", "TIME TO BEAT")
                                    : tr("PROCHAIN CHRONO", "NEXT TIME TRIAL");
            auto [lo, hi] = Chart::routeBounds(course, 0);
            // Reserve a strip outside the route for the attribution, even
            // when the takeoff beacon sits at the southern end of the course.
            const Rect area{x, preview.y, width, preview.h - 28};
            const float scale = std::max({.9f, float(hi.x - lo.x) / (area.w - 60),
                                          float(hi.z - lo.z) / (area.h - 60)});
            Chart map(area, (lo + hi) * .5, scale);
            map.paint(c, course.map);
            map.route(c, course, 0);
            beacon(c, map.project(course.startPosition()), course.site, true, true);
            c.box({x, preview.y + preview.h - 28, width, 28}, paper);
            c.label(course.map ? "© OpenStreetMap contributors · City of Perth" : "© IGN · BD TOPO",
                    x + 10, preview.y + preview.h - 9, 14, muted, Regular, 0, 0, width - 20);
            detail = course.map ? "Perth" : "Paris";
            detail += "    /    Sport FPV    /    ";
            detail += e.completed() ? score(e) : "Bronze   " + fpvValue(course.medals.bronze, 1) + " s";
        } else if (id == Page::lastTrain) {
            heading = tr("PROCHAINE MISSION", "NEXT MISSION");
            metroChart(preview, false, true);
            detail = tr("Suis la ligne 2 jusqu’à La Chapelle.", "Follow line 2 to La Chapelle.");
        } else if (id == Page::train) {
            heading = tr("PROCHAINE MISSION", "NEXT MISSION");
            const auto cab = [](double t) { return train::tail(train::line().motion(t)); };
            const V a = cab(0.), b = cab(train::duration);
            Chart map(preview, (a + b) * .5, float(glm::distance(a, b)) / (preview.h - 84));
            map.paint(c, 0);
            const auto start = map.project(a), finish = map.project(b);
            c.line(start.x + 15, start.y + 15, finish.x + 15, finish.y + 15, 3, mint);
            for (const auto point : {start, finish})
                c.box({point.x + 9, point.y + 9, 12, 12}, amber, 1, 6);
            c.label("© IGN · BD TOPO", x + 10, preview.y + preview.h - 9, 14, text);
            detail = tr("Suis le train pendant 25 secondes.", "Follow the train for 25 seconds.");
        } else if (id == Page::photos) {
            heading = tr("PROCHAINE MISSION", "NEXT MISSION");
            c.image(0, preview, false);
            detail = tr("Cadre la tour et reste stable 3 s.", "Frame the tower and hold steady for 3 s.");
        } else {
            printShot(preview, false, id, true);
            detail = mysteryDifficulty(m.s.mysteryLevel);
        }
        c.label(heading, x, section + 32, 15, mint, Bold, 0, 1.5, width);
        c.label(title(id), x, section + 386, 24, text, Bold, 0, 0, width);
        c.label(detail, x, section + 420, 18, muted, Regular, 0, 0, width);
    };
    const float split = std::round(w * .565f), side = left + split + 26, sw = right - side;
    const bool overview = page.tab == Page::Overview;
    const bool empty =
        (page.tab == Page::Album && page.pictures.empty()) || (page.tab == Page::Map && page.pins.empty());
    const bool canOpen = m.available || timed;
    const auto go = std::string(confirmKey()) +
                    (preferVulkan ? tr("    Préparer le défi", "    Set up challenge")
                     : timed      ? tr("    Préparer le chrono en OpenGL", "    Set up time trial in OpenGL")
                                  : tr("    Préparer avec Vulkan", "    Set up with Vulkan"));
    if (overview) {
        c.box({left, section, split, 305}, paper, 1, 13);
        const float x = left + 30, rw = split - 60;
        constexpr int grades = int(passport::Profile::thresholds.size());
        const Color badge = p.insignia[p.rank];
        c.label(tr("GRADE", "RANK") + std::string("    ") + count(p.rank + 1, grades), x,
                section + 43, 16, badge, Mono);
        for (int i = 0; i < grades; ++i) {
            const float dx = x + rw - 121 + 21 * i;
            const Color accent = i <= p.rank ? badge : 0x314858;
            c.line(dx, section + 50, dx + 11, section + 28, 7, accent);
        }
        c.label(p.title(), x, section + 101, 39, text, Bold);
        c.label(count(p.completed, p.total) + tr(" défis réussis", " challenges completed"), x, section + 147,
                18, mint, Bold);
        const bool needsVulkan = !preferVulkan && (p.rank + 1 == passport::Profile::ace
            ? p.missingOther > 0 : p.next > p.completed + int(p.trials.size()) - p.races);
        c.label(!p.next       ? tr("Grade maximal", "Highest rank")
                : p.rank + 1 == passport::Profile::ace
                    ? std::to_string(p.next - p.completed) + tr(" à finir · collection 0.54", " to go · 0.54 collection")
                : needsVulkan ? tr("Grade suivant avec Vulkan", "Next rank needs Vulkan")
                              : std::to_string(p.next - p.completed) +
                                    tr(" avant le grade suivant", " until next rank"),
                x + rw, section + 147, 16, needsVulkan ? amber : muted, Regular, 1, 0, rw * .5f);
        c.box({x, section + 164, rw, 9}, 0x243f4e, 1, 4);
        if (p.completed)
            c.box({x, section + 164, rw * p.completed / p.total, 9}, mint, 1, 4);
        for (int i = 0; i < 3; i++) {
            const auto medal = Medal(3 - i);
            const float bx = x + i * rw / 3 + 18, by = section + 241;
            const Color tone = metal(medal);
            for (float sign : {-1.f, 1.f})
                c.line(bx + sign * 10, by - 17, bx + sign * 4, by - 3, 6, tone);
            c.box({bx - 16, by - 7, 32, 32}, tone, 1, 16);
            c.box({bx - 11, by - 2, 22, 22}, paper, .23f, 11);
            metric(bx + 32, by + 3, rw / 3 - 38,
                   std::to_string(i == 0   ? p.gold
                                  : i == 1 ? p.silver
                                           : p.bronze),
                   medalName(medal), tone);
        }
        c.label(tr("JOURNAL DE VOL", "FLIGHT LOG"), x, section + 354, 15, mint, Bold, 0, 1.5);
        c.label(tr("Depuis la 0.50", "Since 0.50"), x + rw, section + 354, 15, muted, Regular, 1);
        const auto &v = page.stats;
        int mins = int(std::min(v.seconds / 60., 1.e8));
        std::string time = mins >= 60 ? std::to_string(mins / 60) + " h " + std::to_string(mins % 60)
                                      : std::to_string(mins) + " min " +
                                            std::to_string(int(std::fmod(v.seconds, 60))) + " s";
        const float space = rw / 4;
        metric(x, section + 406, space, std::to_string(v.flights), tr("Vols", "Flights"), text);
        metric(x + space, section + 406, space, time, tr("En vol", "Airborne"), text);
        metric(x + space * 2, section + 406, space,
               v.meters >= 1000 ? fpvValue(v.meters / 1000., 1) + " km" : fpvValue(v.meters, 0) + " m",
               tr("Distance", "Distance"), text);
        metric(x + space * 3, section + 406, space, fpvValue(v.peakSpeed * 3.6, 1) + " km/h",
               tr("Pointe", "Top speed"), text);
        c.rule(x, section + 461, rw);
        c.label(count(p.found, Page::photos) + tr(" lieux découverts", " places found"), x, section + 497, 18,
                mint, Bold);
        const bool finished = p.races == int(p.trials.size());
        c.label(count(p.races, int(p.trials.size())) +
                    (finished ? tr(" chronos réussis !", " time trials complete!") : tr(" chronos", " time trials")),
                x + rw, section + 497, 18, finished ? gold : mint, Bold, 1, 0, rw * .5f);
        next(side, sw);
    } else if (page.tab == Page::Records) {
        const int start = std::clamp(id - 4, 0, p.total - 9);
        for (int i = start; i < start + 9; i++) {
            Rect r{left, section + (i - start) * 56, split, 51};
            bool hot = button(r, PassportItem, i);
            const auto &row = page.entry(i);
            c.box(r, mint, i == id ? .20f : hot ? .11f : .045f, 6);
            c.label(mysteryNumber(i), left + 16, r.y + 33, 16, muted, Mono);
            c.label(title(i), left + 62, r.y + 33, 18, i == id ? mint : text, Bold, 0, 0, split - 225);
            c.label(score(row), left + split - 15, r.y + 33, 16, metal(row.medal), Mono, 1);
        }
        c.label(count(id + 1, p.total), side, section + 32, 18, muted, Mono);
        mysteryButton({right - 248, section, 119, 42}, SDLK_PAGEUP, tr("Préc.", "Prev"), muted);
        mysteryButton({right - 119, section, 119, 42}, SDLK_PAGEDOWN, tr("Suiv.", "Next"), muted);
        c.label(title(id), side, section + 92, 29, text, Bold, 0, 0, sw);
        c.label(score(e), side, section + 163, 39, metal(e.medal), Bold);
        c.label(e.completed()  ? medalName(e.medal)
                : e.score >= 0 ? tr("À refaire", "Try again")
                               : tr("Aucun record", "No record yet"),
                side, section + 204, 20, muted);
        c.rule(side, section + 239, sw);
        for (int i = 0; i < 3; i++) {
            auto medal = Medal(3 - i);
            c.label(medalName(medal), side, section + 282 + i * 46, 19, metal(medal), Bold);
            std::string mark;
            if (id < Page::firstTrial)
                mark = i == 0 ? "90 / 100" : i == 1 ? "75 / 100" : "60 / 100";
            else {
                const auto &t = cityTrials[id - Page::firstTrial].medals;
                mark = fpvValue(i == 0 ? t.gold : i == 1 ? t.silver : t.bronze, 1) + " s";
            }
            c.label(mark, right, section + 282 + i * 46, 18, text, Mono, 1);
        }
        if (id < Page::photos && e.highestLevel >= 0)
            c.label(mysteryDifficulty(e.highestLevel), side, section + 425, 18, mint, Bold);
    } else if (page.tab == Page::Album) {
        if (empty) {
            c.box({left, section, split, 504}, paper, 1, 10);
            c.label(tr("Ton premier cliché", "Your first photo"), left + 34, section + 205, 31, text, Bold);
            c.label(
                tr("Valide une photo pour la retrouver ici.", "Complete a photo challenge to see it here."),
                left + 34, section + 255, 20, muted);
            next(side, sw);
        } else {
            printShot({left, section, split, 504}, true, -1, false, &e.file);
            c.label(tr("MEILLEURS CLICHÉS", "BEST PHOTOS"), side, section + 50, 15, mint, Bold, 0, 1.5);
            c.label(count(page.image + 1, int(page.pictures.size())), right, section + 50, 16, muted, Mono,
                    1);
            c.label(title(id), side, section + 123, 28, text, Bold, 0, 0, sw);
            c.label(score(e), side, section + 191, 38, metal(e.medal), Bold);
            if (e.level >= 0)
                c.label(mysteryDifficulty(e.level), side, section + 230, 19, muted);
            // The numeric suffix comes from the game's millisecond timestamp.
            const auto digits = e.file.substr(e.file.find_last_of('-') + 1);
            if (digits.size() == 17) {
                const std::time_t when = std::strtoll(digits.c_str(), nullptr, 10) / 1000;
                std::tm local{};
                char taken[64]{};
                if (localtime_r(&when, &local) &&
                    std::strftime(taken, sizeof taken, tr("%d/%m/%Y   %H:%M", "%Y-%m-%d   %H:%M"), &local))
                    c.label(taken, side, section + 277, 17, muted, Mono);
            }
            mysteryButton({side, section + 342, sw / 2 - 5, 49}, SDLK_UP, tr("Précédente", "Previous"), mint);
            mysteryButton({side + sw / 2 + 5, section + 342, sw / 2 - 5, 49}, SDLK_DOWN,
                          tr("Suivante", "Next"), mint);
        }
    } else {
        Rect frame{left, section, split, 504};
        Chart map(frame, V(2450, 0, -905), std::max(7100.f / frame.w, 5400.f / frame.h));
        map.paint(c, 0);
        std::vector<Rect> markers;
        for (int n : page.pins) {
            Rect dot = map.project(mystery::places[n].eye), r = dot;
            for (int j = 0; j < 320; j++) {
                float a = j * 2.4f, radius = 8.f * std::sqrt(j);
                r.x = std::clamp(dot.x + radius * std::cos(a), frame.x, frame.x + frame.w - 30);
                r.y = std::clamp(dot.y + radius * std::sin(a), frame.y, frame.y + frame.h - 30);
                if (std::none_of(markers.begin(), markers.end(),
                                 [&](Rect b) { return std::hypot(r.x - b.x, r.y - b.y) < 33; }))
                    break;
            }
            markers.push_back(r);
            c.line(dot.x + 15, dot.y + 15, r.x + 15, r.y + 15, 1.4f, muted);
        }
        for (int i = 0; i < int(markers.size()); i++) {
            auto r = markers[i];
            int n = page.pins[i];
            bool hot = button(r, PassportItem, i);
            Color tone = hot || n == id ? gold : page.entry(n).completed() ? mint : muted;
            c.box(r, tone, 1, 15);
            c.label(mysteryNumber(n), r.x + 15, r.y + 20, 14, ink, Mono, .5);
        }
        c.label("© IGN · BD TOPO", left + 12, section + 490, 14, text, Regular);
        c.label(count(p.found, Page::photos) + tr(" lieux découverts", " places found"), side, section + 30,
                20, mint, Bold);
        if (empty)
            c.label(tr("Aucune découverte", "No discoveries yet"), side, section + 149, 24, text, Bold);
        else
            printShot({side, section + 52, sw, 211}, false, id, true);
        c.label(title(id), side, section + 312, 24, text, Bold, 0, 0, sw);
        const auto toggle = std::string(!pad ? "X" : sony ? "Carré / X" : "X") + "    ";
        mysteryButton({side, section + 355, sw, 52}, SDLK_X,
                      toggle + (page.reveal ? tr("Masquer les solutions", "Hide solutions")
                                            : tr("Révéler tous les lieux", "Reveal all places")),
                      muted);
    }
    if (canOpen)
        mysteryButton({side, section + 447, sw, 57}, SDLK_RETURN, go, mint, true);
    else
        c.label(tr("Vulkan est indisponible", "Vulkan unavailable"), side, section + 483, 18, amber);
    c.rule(left, y + 727, w);
    c.label(pad ? (sony ? "L1/R1 · Tab" : "LB/RB · Tab") : "Tab", left, y + 768, 16, mint, Bold);
    c.label(tr("Changer d’onglet", "Switch tab"), left + (pad ? 137 : 52), y + 768, 16, muted);
    if (overview && !preferVulkan)
        c.label(std::to_string(Page::firstTrial) + tr(" défis nécessitent Vulkan", " challenges require Vulkan"),
                right, y + 768, 16, amber, Bold, 1);
    else if (!overview)
        c.label(tr("Haut / Bas    Parcourir", "Up / Down    Browse"), right, y + 768, 16, muted, Bold, 1);
}
} // namespace ik::menu
