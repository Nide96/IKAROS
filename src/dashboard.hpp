#pragma once
#include "i18n.hpp"
namespace ik {
inline const char *profileLabel(int rig) {
    constexpr const char *names[] = {"Trainer", "Freestyle", "Racing", "Cinema"};
    static_assert(std::size(names) == std::size(profiles));
    return english ? names[rig] : profiles[rig];
}
inline void Session::workshop() {
    auto &d = ui;
    float x = d.w * .5f - 485, y = d.h * .5f;
    d.label(tr("TECHNIQUE    /    IKAROS  03", "SETUP    /    IKAROS  03"), x, y - 305, 13, gold, 2, 2);
    d.label(tr("Atelier de vol", "Flight workshop"), x - 2, y - 253, 40, white, 1);
    d.label(tr("F10    Test de performances depuis l’accueil", "F10    Benchmark from the main menu"),
            x + 970, y - 257, 14, dim, 0, .2, 1);
    d.box(x, y - 227, 970, 1, fade(dim, .4));
    const char *labels[] = {tr("Châssis", "Frame"),
                            tr("Masse batterie", "Battery weight"),
                            tr("Température", "Temperature"),
                            tr("Ligne idéale", "Racing line"),
                            tr("Fantôme personnel", "Personal ghost"),
                            tr("Reprise école", "Lesson rewind"),
                            tr("Dégâts en vol libre", "Keep free-flight damage"),
                            tr("Échelle adaptative", "Dynamic resolution"),
                            tr("Bilan Qwen4 auto", "Auto Qwen4 review"),
                            tr("Heure de départ", "Start time")};
    auto yes = [](bool v) { return v ? tr("Activé", "On") : tr("Non", "Off"); };
    int minutes = 347 + int(solarTime / 60);
    std::string values[] = {profileLabel(rig),
                            fmt("%.0f g", 1000 * tuning.pack),
                            fmt("%.0f °C", tuning.ambient),
                            yes(guide),
                            ghost ? (bestScore >= 0 ? fmt("%d pts", bestScore) : tr("En attente", "Pending"))
                                  : tr("Non", "Off"),
                            yes(rewind),
                            yes(inherit),
                            yes(pacing.automatic),
                            yes(studioAuto),
                            fmt("%02d:%02d", minutes / 60, minutes % 60)};
    for (int i = 0; i < 10; i++) {
        float a = y - 185 + 40 * i;
        bool pick = dial == i;
        if (pick)
            d.box(x - 7, a - 25, 442, 36, white);
        d.label(labels[i], x + 8, a, 16, pick ? dark : white);
        d.label(values[i], x + 418, a, 15, pick ? dark : aqua, 1, 0, 1);
    }
    float z = x + 503;
    d.label(tr("RÉGULATION    /    PID", "CONTROLLER    /    PID"), z, y - 185, 13, gold, 2, 1);
    const char *axes[] = {tr("Tangage", "Pitch"), tr("Lacet", "Yaw"), tr("Roulis", "Roll")};
    for (int i = 0; i < 3; i++) {
        d.label(axes[i], z, y - 91 + i * 50, 16, white);
        for (int j = 0; j < 3; j++) {
            float a = z + 167 + 117 * j, b = y - 91 + i * 50;
            if (!i)
                d.label(std::string(1, "PID"[j]), a, y - 137, 15, dim, 2, 0, .5);
            bool pick = dial == 10 + i * 3 + j;
            if (pick)
                d.box(a - 51, b - 25, 102, 36, white);
            d.label(fmt(j == 2 ? "%.5f" : "%.3f", (j == 0   ? tuning.kp
                                                   : j == 1 ? tuning.ki
                                                            : tuning.kd)[i]),
                    a, b, 15, pick ? dark : aqua, 2, 0, .5);
        }
    }
    d.box(z, y + 53, 465, 116, glass);
    d.label(
        fmt(tr("%.0f g   /   %.0f mAh   /   %.0f m/s en GPS", "%.0f g   /   %.0f mAh   /   %.0f m/s in GPS"),
            tuning.totalMass() * 1000, tuning.capacity, tuning.speed),
        z + 18, y + 85, 16, white, 1);
    d.label(tr("Le châssis et les gains changent au prochain départ.",
               "Frame and gain changes apply to your next flight."),
            z + 18, y + 118, 14, dim);
    d.label(
        tr("Qwen4 utilise uniquement Studio sur cet ordinateur.", "Qwen4 only uses Studio on this computer."),
        z + 18, y + 145, 14, dim);
    d.box(x, y + 239, 970, 1, fade(dim, .3));
    d.key(radio.xbox ? "B" : "ESC", tr("Retour", "Back"), x, y + 282);
    d.key(radio.xbox ? "X" : "R", tr("Réparer et restaurer le profil", "Repair and reset preset"), x + 175,
          y + 282);
    d.label(radio.xbox
                ? tr("Haut / Bas   Sélection    Gauche / Droite   Réglage",
                     "Up / Down   Select    Left / Right   Adjust")
                : tr("Flèches pour régler   /   Clic sur une valeur", "Use the arrow keys or click a value"),
            x + 965, y + 282, 14, dim, 0, 0, 1);
}
inline void Session::graph() {
    auto &d = ui;
    float x = d.w - 316;
    d.box(x, 124, 285, 112, fade(dark, .94));
    d.label(pacing.low > 0 ? fmt(tr("1 %% bas  %.1f FPS", "1 %% low  %.1f FPS"), pacing.low)
                           : tr("1 % bas   Mesure…", "1 % low   Sampling…"),
            x + 11, 147, 14, aqua, 1);
    d.label(fmt("%d %%", int(r.scale * 100 + .5)), x + 273, 147, 13, white, 2, 0, 1);
    bool legacy = f.perth && !pacing.city60;
    if (f.perth)
        d.label(!pacing.riverAuto      ? tr("FIXE", "FIXED")
                : legacy               ? "A25"
                : pacing.economyMirror ? "A60/R"
                                       : "A60",
                x + 207, 147, 11, gold, 2, 0, 1);
    d.box(x + 12, 193, 261, 1, fade(gold, .6));
    for (size_t i = 1; i < pacing.times.size(); ++i) {
        auto p = [&](size_t j) {
            return F2(x + 272 - (pacing.times.size() - 1 - j) * 1.08f,
                      218 - min(57., pacing.times[j] * (legacy ? .625 : 1.5)));
        };
        d.line(p(i - 1), p(i), 1.4, pacing.times[i] > (legacy ? 40. : 1000. / 60) ? warn : aqua);
    }
    d.label(legacy ? "40 ms" : tr("16,7 ms", "16.7 ms"), x + 10, 186, 12, gold, 2);
}
inline void Session::blackbox() {
    auto &d = ui;
    float x = d.w * .5f - 490, y = d.h * .5f;
    d.label(tr("IKAROS    /    JOURNAL DES VOLS", "IKAROS    /    FLIGHT LOG"), x, y - 312, 13, gold, 2, 1.5);
    d.label("Blackbox", x - 3, y - 258, 42, white, 1);
    if (beforeBox == Page::Title && !files.empty())
        d.label(fmt(tr("↑ ↓     VOL   %02d   /   %02d", "↑ ↓     FLIGHT   %02d   /   %02d"), listIndex + 1,
                    int(files.size())),
                x + 980, y - 267, 15, dim, 2, 1, 1);
    if (archive.frames.empty()) {
        d.label(
            tr("Aucun vol lisible. Décolle pour commencer.", "No readable flights. Take off to record one."),
            x, y - 135, 22, dim);
        d.key(radio.xbox ? "B" : "ESC", tr("Retour", "Back"), x, y + 279);
        return;
    }
    auto &v = archive.frames;
    double duration = max(.001, archive.duration());
    auto &sample = v[archive.cursor(boxTime)];
    d.label(fmt("%.1f s   /   %s   /   %s   /   %d pts", duration, modes[sample.mode],
                archive.assisted ? tr("Assisté", "Assisted") : tr("Manuel", "Manual"), selected.score),
            x + 238, y - 263, 15, dim, 2, .5);
    if (beforeBox == Page::Title && !selected.base.empty()) {
        auto code = std::filesystem::path(selected.base).filename().string().substr(4);
        if (code.size() == 13 && code.find_first_not_of("0123456789") == std::string::npos) {
            std::time_t stamp = std::stoll(code) / 1000;
            if (auto tm = std::localtime(&stamp)) {
                char date[48];
                std::strftime(date, sizeof date, "%d / %m / %Y     %H:%M:%S", tm);
                d.label(date, x + 980, y - 312, 13, dim, 2, 1, 1);
            }
        }
    }
    d.box(x, y - 227, 980, 1, fade(dim, .4));
    d.box(x, y - 204, 534, 233, fade(dark, .68));
    d.label(selected.paris   ? tr("TRAJECTOIRE   /   PARIS", "FLIGHT PATH   /   PARIS")
            : selected.perth ? tr("TRAJECTOIRE   /   PERTH", "FLIGHT PATH   /   PERTH")
                             : tr("TRAJECTOIRE", "FLIGHT PATH"),
            x + 17, y - 178, 12, dim, 2, 1);
    d.label(fmt("%.2f s", boxTime), x + 516, y - 178, 14, aqua, 2, 0, 1);
    const auto *track = selected.trial < 0 ? nullptr : &cityTrials[selected.trial];
    bool course = !track && !selected.free &&
                  (selected.exercise == 0 || selected.exercise == 6 || selected.exercise == 8);
    // Projection axonométrique. Les dimensions du graphe s'adaptent au vol.
    auto iso = [](V p) { return F2(-p.z + p.x * .54, -p.y * 1.65 + p.x * .62 + .12 * p.z); };
    F2 lo = iso(v.front().a.p), hi = lo;
    auto grow = [&](V p) {
        lo = glm::min(lo, iso(p));
        hi = glm::max(hi, iso(p));
    };
    if (course) {
        grow(start);
        grow(finish);
        for (V p : gate)
            grow(p);
    }
    if (track)
        for (int i = selected.firstSector; i < 4; ++i)
            grow(track->gates[i]);
    double maxAlt = 1, maxSpeed = 1, maxMah = .1;
    size_t skip = max(size_t(1), v.size() / 820);
    for (auto &a : v) {
        grow(a.a.p);
        maxAlt = max(maxAlt, a.a.p.y);
        maxSpeed = max(maxSpeed, glm::length(a.a.v));
        maxMah = max(maxMah, a.mah);
    }
    float ratio = min(467.f / max(1.f, hi.x - lo.x), 124.f / max(1.f, hi.y - lo.y));
    auto map = [&](V p) { return F2(x + 267, y - 88) + (iso(p) - (hi + lo) * .5f) * ratio; };
    if (course) {
        for (int i = 1; i <= 84; i++)
            d.line(map(linePoint((i - 1) / 12.)), map(linePoint(i / 12.)), 1.6f, fade(gold, .84));
        for (auto g : gate)
            d.circle(map(g), 9, fade(gold, .8), 1.1);
    }
    if (track) {
        for (int i = selected.firstSector; i < 4; ++i) {
            F2 p = map(track->gates[i]);
            if (i > selected.firstSector)
                d.line(map(track->gates[i - 1]), p, 1.5f, fade(gold, .65));
            d.circle(p, 7, i == selected.firstSector ? aqua : gold, 1.5f);
        }
    }
    for (size_t i = skip; i < v.size(); i += skip)
        d.line(map(v[i - skip].a.p), map(v[i].a.p), 2.25,
               v[i].t - v.front().t <= boxTime ? aqua : fade(dim, .64));
    d.circle(map(sample.a.p), 8, fade(aqua, .26));
    d.circle(map(sample.a.p), 3.7, white);
    d.box(x + 18, y + 9, 17, 2, aqua);
    d.label(tr("Vol enregistré", "Recorded flight"), x + 44, y + 14, 12, dim);
    if (course || track) {
        d.box(x + 171, y + 9, 17, 2, gold);
        d.label(track ? tr("Portes du défi", "Trial gates") : tr("Ligne idéale", "Racing line"),
                x + 197, y + 14, 12, dim);
    }
    float z = x + 562;
    std::lock_guard lock(coach.guard);
    auto &ai = coach.answer;
    int next = ai.next < 0 ? review.next : ai.next;
    d.label(coach.status.empty() ? tr("ANALYSE LOCALE", "LOCAL REVIEW") : coach.status, z, y - 180, 13, gold,
            2, .6);
    d.label(review.headline, z, y - 145, track ? 19 : 23, white, 1);
    std::string tip = ai.text.empty() ? radio.labels(review.tip) : ai.text;
    std::istringstream words(tip);
    std::string word, line;
    int lineN = 0;
    while (words >> word) {
        if (word.size() > 50) {
            word.resize(46);
            while (!word.empty() && ((unsigned char)word.back() >= 128))
                word.pop_back();
            word += "…";
        }
        if (line.size() + word.size() > 50 && !line.empty()) {
            d.label(line, z, y - 114 + lineN * 20, 14, dim);
            line.clear();
            if (++lineN == 3)
                break;
        }
        if (!line.empty())
            line += ' ';
        line += word;
    }
    if (!line.empty())
        d.label(line, z, y - 114 + lineN * 20, 14, dim);
    if (track) {
        for (int i = 0; i < 3; ++i)
            d.label(selected.split[i] > 0 ? fmt("S%d %.3f s", i + 1, selected.split[i])
                                          : fmt("S%d  ·", i + 1),
                    z + i * 139, y - 43, 13, selected.split[i] > 0 ? gold : dim, 2);
    } else if (selected.landing > 1.65)
        d.label(fmt(tr("Contact   %.2f m/s    •    Limite   1,65 m/s",
                       "Impact   %.2f m/s    •    Limit   1.65 m/s"),
                    selected.landing),
                z, y - 43, 14, warn, 2);
    else if (review.weak >= 0)
        d.label(fmt(tr("Écart au centre    %.2f m    /    %.2f s", "Off centre    %.2f m    /    %.2f s"),
                    review.offset[review.weak], review.time[review.weak]),
                z, y - 43, 13, gold, 2);
    const bool share = trial::eligible(selected);
    d.box(z, y - 19, share ? 214 : 418, 47, fade(aqua, .1));
    if (share) {
        d.box(z + 222, y - 19, 196, 47, fade(gold, .12));
        auto key = radio.dev ? radio.labels("R1") : std::string("E");
        d.label(key + tr("    Exporter .ikg", "    Export .ikg"), z + 236, y + 11, 15, gold, 1);
    }
    auto action = track ? tr("Relancer le défi", "Restart trial")
                  : next == 5 && review.weak >= 0
                      ? fmt(tr("Cible   /   Cercle %d", "Target   /   Ring %d"), review.weak + 1)
                  : next == 0 && review.descent > .95 ? tr("Posé de précision", "Precision landing")
                                                      : fmt("%02d    %s", next + 1, lesson(next).name);
    d.label((radio.dev ? radio.labels("Carré / N    ") : "N    ") + action, z + 14, y + 11, 15, aqua, 1);
    C cl[] = {aqua, gold, C(.61, .72, 1, 1)};
    auto curve = [&](const Sample &s, int i) {
        return i == 0 ? s.a.p.y / maxAlt : i == 1 ? glm::length(s.a.v) / maxSpeed : s.mah / maxMah;
    };
    d.box(x, y + 57, 980, 144, fade(dark, .86));
    for (int j = 0; j < 5; j++)
        d.box(x, y + 57 + j * 36, 980, 1, fade(dim, .14));
    for (int j = 0; j < 3; j++) {
        auto p = [&](const Sample &a) {
            return F2(x + 980 * (a.t - v.front().t) / duration, y + 197 - 134 * sat(curve(a, j)));
        };
        for (size_t k = 0; k + 1 < v.size(); k += skip)
            d.line(p(v[k]), p(v[min(k + skip, v.size() - 1)]), 1.7, cl[j]);
    }
    for (int j = 0; j < 3; j++)
        if (review.offset[j] >= 0) {
            float px = x + 980 * review.time[j] / duration;
            d.box(px, y + 57, 1, 144, fade(white, .4));
            d.circle({px, y + 58}, 3.4, gold);
        }
    d.box(x + 980 * boxTime / duration, y + 52, 1.8, 154, white);
    d.label(fmt("Altitude   %.1f m", sample.a.p.y), x, y + 234, 15, cl[0], 1);
    d.label(fmt(tr("Vitesse   %.1f km/h", "Speed   %.1f km/h"), glm::length(sample.a.v) * 3.6), x + 224,
            y + 234, 15, cl[1], 1);
    d.label(fmt(archive.unlimited ? tr("Consommation théorique   %.1f mAh", "Estimated usage   %.1f mAh")
                                  : tr("Charge utilisée   %.1f mAh", "Charge used   %.1f mAh"),
                sample.mah),
            x + 490, y + 234, 15, cl[2], 1);
    d.label(track               ? fmt("%.3f s", selected.raceSeconds)
            : archive.unlimited ? tr("VOL LIBRE", "FREE FLIGHT")
                                : fmt("%.1f V", sample.volts),
            x + 979, y + 234, 14, dim, 2, 0, 1);
    d.key(radio.xbox ? "B" : "ESC", tr("Retour", "Back"), x, y + 307);
    d.key(radio.xbox ? "A" : "P", tr("Revoir", "Replay"), x + 142, y + 307);
    d.key("← →", tr("Parcourir", "Scrub"), x + 264, y + 307);
    d.key(radio.dev ? radio.labels("Triangle") : "Q", "Qwen4", x + 456, y + 307);
    d.key(radio.dev ? radio.labels("Carré / N") : "N", track ? tr("Relancer le défi", "Restart trial") : tr("Exercice conseillé", "Suggested lesson"), x + 710,
          y + 307);
}
inline void Session::overlays(const Flight &a) {
    auto &d = ui;
    if (page == Page::Replay) {
        auto &l = playback();
        auto &s = l.frames[l.cursor(l.play)];
        const auto sticks = radio.physical({s.u.yaw, -s.u.gas, s.u.roll, -s.u.pitch});
        for (int i = 0; i < 2; ++i) {
            F2 center(d.w * .5f + (i ? 66 : -66), d.h - (reviewingIncident ? 193 : 157));
            d.circle(center, 48, glass);
            d.circle(center, 45, fade(dim, .75), 1.2);
            d.line(center - F2(38, 0), center + F2(38, 0), 1, fade(dim, .4));
            d.line(center - F2(0, 38), center + F2(0, 38), 1, fade(dim, .4));
            d.circle(center + F2(sticks[2 * i], sticks[2 * i + 1]) * 34.f, 6, i ? gold : aqua);
        }
        d.label(fmt("%.2f s", reviewingIncident ? l.play - l.duration() : l.play),
                d.w * .5, d.h - (reviewingIncident ? 254 : 218), 14, white, 2, 0, .5);
    }
    if (r.phantom && page == Page::Fly) {
        auto clip = r.cam.vp * glm::vec4(F(r.ghost.p), 1);
        if (clip.w > .4) {
            F2 at(d.w * .5 * (1 + clip.x / clip.w), d.h * .5 * (1 - clip.y / clip.w));
            float radius = clamp(d.h * .21f / clip.w, 10.f, 58.f);
            d.circle(at, radius, fade(aqua, .68), 1.2);
            d.label(a.rush.active && trialGhost == trial::Imported ? tr("IMPORTÉ", "IMPORTED")
                                                                   : tr("RECORD", "BEST"),
                    at.x, at.y - radius - 8, 11, aqua, 2, .4, .5);
        }
        d.box(31, 83, 238, 25, glass);
        if (auto pace = rival(); a.rush.active && pace)
            d.label(fmt(trialGhost == trial::Imported ? tr("Fantôme importé   %.3f s", "Imported ghost   %.3f s")
                                                      : tr("Fantôme perso   %.3f s", "Personal ghost   %.3f s"),
                        pace->seconds()), 46, 100, 12, aqua, 2);
        else
            d.label(fmt(tr("Fantôme    %d pts    %.1f m", "Ghost    %d pts    %.1f m"), bestScore,
                        glm::distance(a.a.p, r.ghost.p)), 46, 100, 12, aqua, 2);
    }
    if (page == Page::Fly && !testing && !autoFly && (a.freeFly || school.id >= 0)) {
        const char *notice = radio.notice();
        if (notice || (a.grounded && radio.armRequired())) {
            const float top = d.h - (timer < noteUntil ? 193 : 149);
            d.box(d.w * .5 - 222, top, 444, 33, glass);
            d.label(notice ? notice : tr("Drone armé", "Drone armed"), d.w * .5, top + 22, 14,
                    notice ? gold : aqua, 1, 0, .5);
        }
    }
    if (manual && page == Page::Fly && !instruments && radio.active()) {
        float left = 31;
        float top = 121;
        d.box(left, top, 160, 103, glass);
        d.label(radio.needCentre ? (radio.lowThrottle() ? tr("GAZ EN BAS", "THROTTLE LOW")
                                                        : tr("RELÂCHE LES STICKS", "CENTRE STICKS"))
                                 : fmt(tr("MODE %d    /    ACTIF", "MODE %d    /    ACTIVE"), radio.layout()),
                left + 12, top + 22, 11, radio.needCentre ? gold : aqua, 2);
        const auto sticks =
            radio.physical(radio.needCentre ? radio.raw : Axes{u.yaw, -u.gas, u.roll, -u.pitch});
        for (int i = 0; i < 2; ++i) {
            F2 origin(left + 44 + 72 * i, top + 62);
            d.circle(origin, 27, fade(dim, .54), 1);
            d.line(origin - F2(26, 0), origin + F2(26, 0), .8f, fade(dim, .4));
            d.line(origin - F2(0, 26), origin + F2(0, 26), .8f, fade(dim, .4));
            F2 delta(sticks[i * 2], sticks[i * 2 + 1]);
            d.circle(origin + 21.f * delta, 4, radio.needCentre ? gold : aqua);
        }
    }
    if (testing) {
        d.box(d.w * .5 - 172, 90, 344, 32, glass);
        d.label(benchBlur    ? tr("EN ATTENTE DU PREMIER PLAN", "WAITING FOR FOCUS")
                : radio.xbox ? tr("BENCHMARK    /    B pour annuler", "BENCHMARK    /    B to cancel")
                             : tr("BENCHMARK    /    Échap pour annuler", "BENCHMARK    /    Esc to cancel"),
                d.w * .5, 111, 13, gold, 2, 0, .5);
    }
    if (!a.perth && camera != 2 && !instruments && page == Page::Fly && a.flying > 0) {
        int minutes = 347 + int(73 * r.dawn);
        d.label(fmt("%02d:%02d", minutes / 60, minutes % 60), d.w - 48, d.h - 140, 12, white, 2, .75, 1);
    }
    if (instruments && page == Page::Fly) {
        d.box(31, d.h * .5 + 120, 212, 51, glass);
        d.label(a.unlimited ? fmt(tr("Alt. max   %.1f m", "Max alt.   %.1f m"), a.maxHeight)
                            : fmt(tr("Batterie     %.1f °C", "Battery     %.1f °C"), a.temperature),
                47, d.h * .5 + 141, 13, white, 2);
        d.label(fmt("%s   %.0f g", profileLabel(flightRig), a.c.totalMass() * 1000), 47, d.h * .5 + 162, 13,
                aqua, 2);
    }
    if (page == Page::Fly && !a.freeFly && a.passed == 3 && horiz(a.a.p - finish) < 6 && a.a.v.y < -1.65 &&
        a.a.p.y < 6.2) {
        d.box(d.w * .5 - 150, d.h * .5 + 58, 300, 32, fade(dark, .9));
        d.label(fmt(tr("RALENTIS    %.2f m/s", "SLOW DOWN    %.2f m/s"), -a.a.v.y), d.w * .5, d.h * .5 + 80,
                16, warn, 1, 0, .5);
    }
}
} // namespace ik
