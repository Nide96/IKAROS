#pragma once
#include "city_trials.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <unistd.h>

// This format carries a reference flight, never a score to import. Only poses,
// the versioned course key and gate times cross the boundary between players.
namespace ik::trial {
// F4 returns to the selected circuit when it shares a pad with a sprint.
inline int atPad(int map, int site, int previous) {
    if (map == 0 && site == tunnelPad)
        site = louvrePad;
    if (previous >= 0 && previous < int(cityTrials.size()) &&
        cityTrials[previous].map == map && cityTrials[previous].site == site)
        return previous;
    return trialAt(map, site);
}

using Splits = std::array<double, 3>;
namespace fs = std::filesystem;
constexpr size_t maxFrames = 36000, maxBytes = 8 * 1024 * 1024;
struct Frame {
    double t;
    V p;
    Q q;
};

inline double total(const Splits &s) {
    return s[0] + s[1] + s[2];
}
struct Ghost {
    int course = -1;
    Splits split{};
    std::vector<Frame> frames;
    std::array<double, 4> gate{};
    double seconds() const { return total(split); }

    bool validate() {
        // Expose the alignment only once all gates and official splits agree.
        gate = {};
        std::array<double, 4> crossings{};
        if (course < 0 || course >= int(cityTrials.size()) || frames.size() < 4 ||
            frames.size() > maxFrames ||
            !std::all_of(split.begin(), split.end(), [](double s) { return s > 0. && s < 1200.; }))
            return false;
        TrialClock clock;
        clock.begin(course);
        const auto &track = clock.route();
        if (frames.front().t != 0. || glm::dot(frames.front().p - track.gates.front(), track.forward) >= 0.)
            return false;
        for (size_t i = 0; i < frames.size(); ++i) {
            auto &a = frames[i];
            const V offset = a.p - track.gates.front();
            if (!(a.t >= 0. && a.t <= 1200.) || !(std::abs(glm::length(a.q) - 1.) < .001) ||
                !(glm::length(offset) <= track.length() + 180.) || !(a.p.y >= 0. && a.p.y < 240.) ||
                track.outside(a.p) ||
                // A circuit can turn behind its starting plane on a later leg.
                (track.circuit() ? track.station(a.p) : glm::dot(offset, track.forward)) < -3.8)
                return false;
            a.q = glm::normalize(a.q);
            if (!i)
                continue;
            const auto &prev = frames[i - 1];
            double dt = a.t - prev.t;
            if (!(dt > 0. && dt <= .034) || glm::distance(prev.p, a.p) > 85. * dt + .001 || clock.complete())
                return false;
            const int next = clock.next;
            if (clock.advance(prev.p, a.p, a.t, dt))
                return false;
            if (next != clock.next)
                crossings[next] = clock.last;
        }
        if (!clock.complete())
            return false;
        // The Blackbox normally samples at 30 Hz. Allow small interpolation
        // differences in older logs, never replace official 480 Hz splits.
        for (int i = 0; i < 3; ++i)
            if (std::abs(clock.split[i] - split[i]) > .004)
                return false;
        gate = crossings;
        return true;
    }

    // Map race time onto each recorded segment, independently of the delay on
    // the launch pad. The silhouette and the HUD share this pose.
    std::optional<Frame> at(double t) const {
        if (frames.empty() || !(t >= 0. && t <= seconds()))
            return {};
        int sector = 0;
        double elapsed = t;
        while (sector < 2 && elapsed > split[sector])
            elapsed -= split[sector++];
        double time = glm::mix(gate[sector], gate[sector + 1], clamp(elapsed / split[sector], 0., 1.));
        auto b = std::lower_bound(frames.begin(), frames.end(), time,
                                  [](const Frame &f, double when) { return f.t < when; });
        if (b == frames.begin())
            return frames.front();
        if (b == frames.end())
            return frames.back();
        const auto &a = *(b - 1);
        double part = (time - a.t) / (b->t - a.t);
        return Frame{t, glm::mix(a.p, b->p, part), glm::slerp(a.q, b->q, part)};
    }
};

// Same sign and precision as the result card. Only the official crossings
// can give a time gap, never infer seconds from the drones' current speed.
inline double splitDelta(const TrialClock &clock, const Splits &reference) {
    double seconds = 0.;
    for (int i = clock.first; i < clock.cleared(); ++i)
        seconds += clock.split[i] - reference[i];
    return std::llround(seconds * 1000.) * .001;
}

struct Pace {
    enum Kind { Distance, Split, Finished } kind;
    double delta; // Negative when the player leads.

    const char *caption(bool imported) const {
        if (kind == Finished)
            return tr("FANTÔME ARRIVÉ", "GHOST FINISHED");
        if (kind == Split)
            return imported ? tr("CUMUL VS IMPORTÉ", "TOTAL VS IMPORTED")
                            : tr("CUMUL VS RECORD", "TOTAL VS BEST");
        return imported ? tr("FANTÔME IMPORTÉ", "IMPORTED GHOST")
                        : tr("FANTÔME PERSO", "PERSONAL GHOST");
    }
    template <size_t N> void describe(char (&value)[N]) const {
        if (!delta) {
            std::snprintf(value, N, "%s", kind == Distance ? tr("À hauteur", "Level")
                                                            : tr("Égalité   0.000 s", "Tied   0.000 s"));
            return;
        }
        const char *state = delta < 0. ? tr("Avance", "Ahead") : tr("Retard", "Behind");
        std::snprintf(value, N, kind == Distance ? "%s   %.1f m" : "%s   %.3f s", state, std::abs(delta));
    }
};

// A ghost loaded by read() or fromLog() has been checked against the entire
// course. Use its actual trajectory, never the independent sector records.
inline std::optional<Pace> pace(const TrialClock &clock, V position, double now, const Ghost *ghost,
                                bool assisted) {
    if (assisted || !clock.active || clock.first || clock.next < 1 || clock.complete() ||
        clock.start < 0. || now < clock.start || !ghost || ghost->course != clock.course ||
        ghost->frames.size() < 4 || !(ghost->gate[3] > ghost->gate[2]))
        return {};
    const double t = clock.elapsed(now);
    if (t >= ghost->seconds())
        return Pace{Pace::Finished, std::llround((t - ghost->seconds()) * 1000.) * .001};
    if (clock.cleared() && now - clock.last < 1.65)
        return Pace{Pace::Split, splitDelta(clock, ghost->split)};
    const auto pose = ghost->at(t);
    if (!pose)
        return {};
    // Project on the route so altitude, lane changes and blind corners do
    // not count as a lead. A small dead band keeps the cue stable.
    const auto &track = clock.route();
    const double metres = track.station(pose->p) - track.station(position);
    return Pace{Pace::Distance, std::abs(metres) < .5 ? 0. : std::round(metres * 10.) * .1};
}

inline const char *ghostSaved(const Splits &previous) {
    return total(previous) == 0.
               ? tr("Premier chrono validé. Repars face à ton fantôme.",
                    "First time set. Race your ghost on the next run.")
               : tr("Fantôme mis à jour avec ton record.", "Ghost updated with your new best.");
}

inline fs::path name(int id, bool personal) {
    auto base = std::string(cityTrials.at(id).key) + "-sport-clean";
    return personal ? fs::path("local/defis") / (base + ".ikpb")
                    : fs::path("local/fantomes") / (base + ".ikg");
}

inline std::string encode(const Ghost &ghost, const Splits *personal = nullptr) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(17) << (personal ? "IKAROS-PB" : "IKAROS-GHOST") << " 1 "
        << cityTrials.at(ghost.course).key << " SPORT clean\n";
    if (personal)
        out << (*personal)[0] << ' ' << (*personal)[1] << ' ' << (*personal)[2] << '\n';
    out << ghost.split[0] << ' ' << ghost.split[1] << ' ' << ghost.split[2] << ' ' << ghost.seconds() << ' '
        << ghost.frames.size() << '\n';
    for (const auto &f : ghost.frames)
        out << f.t << ' ' << f.p.x << ' ' << f.p.y << ' ' << f.p.z << ' ' << f.q.w << ' ' << f.q.x << ' '
            << f.q.y << ' ' << f.q.z << '\n';
    return out.str() + "END\n";
}

// Validate in a temporary object. A bad external file cannot replace the
// current opponent, and the personal file has a distinct mandatory header.
inline bool read(const fs::path &path, Ghost &destination, int course = -1, Splits *personal = nullptr) {
    std::error_code ec;
    if (!fs::is_regular_file(fs::symlink_status(path, ec)) || ec)
        return false;
    auto size = fs::file_size(path, ec);
    if (ec || size > maxBytes || size < 64)
        return false;
    std::ifstream file(path, std::ios::binary);
    std::string bytes(size, '\0');
    if (!file.read(bytes.data(), size) || file.peek() != EOF || !bytes.ends_with("\nEND\n"))
        return false;
    std::istringstream input(std::move(bytes));
    input.imbue(std::locale::classic());
    std::string magic, key, mode, assists, end;
    int version;
    if (!(input >> magic >> version >> key >> mode >> assists) || version != 1 || mode != "SPORT" ||
        assists != "clean" || magic != (personal ? "IKAROS-PB" : "IKAROS-GHOST"))
        return false;
    Ghost g;
    for (int i = 0; i < int(cityTrials.size()); ++i)
        if (key == cityTrials[i].key)
            g.course = i;
    if (g.course < 0 || (course >= 0 && course != g.course))
        return false;
    Splits best{};
    if (personal && !(input >> best[0] >> best[1] >> best[2]))
        return false;
    size_t count;
    double seconds;
    if (!(input >> g.split[0] >> g.split[1] >> g.split[2] >> seconds >> count) || count > maxFrames ||
        count > size / 16 || !(std::abs(g.seconds() - seconds) < 1.e-7))
        return false;
    g.frames.resize(count);
    for (auto &s : g.frames)
        if (!(input >> s.t >> s.p.x >> s.p.y >> s.p.z >> s.q.w >> s.q.x >> s.q.y >> s.q.z))
            return false;
    if (!(input >> end) || end != "END" || !(input >> std::ws).eof())
        return false;
    // The bridge survey shifted all four Iéna gates 14.58 m upstream
    // without changing the course key. The two start windows are disjoint.
    // Express the old run in the current frame to validate the entire path
    // and splits with the very same rules. Never rewrite a file on load.
    if (key == "iena-v1" && !g.frames.empty()) {
        const auto &track = cityTrials[g.course];
        const V span040 = V(95.98, 0., -375.43) + 77.90 * acrossIena;
        const V start040 = span040 - 100. * track.forward + 8. * up;
        const double start = glm::dot(g.frames.front().p - start040, track.forward);
        if (start >= -3.8 && start < 0.) {
            // Anchor the finish exactly. A rounded delta alone can leave a
            // last sample on the old gate a fraction short of the new one.
            const V finish040 = span040 + 50. * track.forward + 7. * up;
            for (auto &frame : g.frames)
                frame.p = track.gates.back() + (frame.p - finish040);
        }
    }
    if (!g.validate())
        return false;
    if (personal) {
        for (int i = 0; i < 3; ++i)
            if (!(best[i] > 0. && best[i] <= g.split[i]))
                return false;
        *personal = best;
    }
    destination = std::move(g);
    return true;
}

// Write a sibling exclusively, then publish it with one filesystem operation.
// Exports use a fresh name, so re-exporting never truncates the previous file.
inline bool publish(const fs::path &path, const std::string &bytes, bool replace = true) {
    std::error_code ec;
    if (!path.parent_path().empty())
        fs::create_directories(path.parent_path(), ec);
    if (ec || bytes.size() > maxBytes)
        return false;
    auto tmp = path;
    tmp += "." + std::to_string(getpid()) + ".tmp";
    FILE *f = std::fopen(tmp.c_str(), "wbx");
    if (!f)
        return false;
    bool ok = std::fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
    if (std::fclose(f) == 0 && ok) {
        if (replace)
            fs::rename(tmp, path, ec);
        else
            fs::create_hard_link(tmp, path, ec);
        if (!ec && replace)
            return true;
        ok = !ec;
    } else
        ok = false;
    fs::remove(tmp, ec);
    return ok;
}

inline bool importFile(const fs::path &file, int &course) {
    Ghost g;
    if (file.extension() != ".ikg" || !read(file, g) || !publish(name(g.course, false), encode(g)))
        return false;
    course = g.course;
    return true;
}

struct Personal {
    Ghost best;
    Splits sectors{};
    // Frozen for the result screen only. The selected ghost may belong to
    // another pilot and 'sectors' can combine three different flights.
    Splits previous{};
    void load(int id) {
        *this = {};
        read(name(id, true), best, id, &sectors);
        previous = best.split;
    }
    bool consider(Ghost run, bool persist) {
        previous = best.split;
        bool better = best.frames.empty() || run.seconds() < best.seconds();
        bool changed = better;
        for (int i = 0; i < 3; ++i)
            if (sectors[i] == 0 || run.split[i] < sectors[i]) {
                sectors[i] = run.split[i];
                changed = true;
            }
        if (better)
            best = std::move(run);
        return !changed || !persist || publish(name(best.course, true), encode(best, &sectors));
    }
};

// Follow the local centreline before a blind turn. A direct bearing to
// the timing plane would point straight through the wall at Jouffroy.
struct CircuitCue {
    V target;
    int index;
    const char *name;
    double gap, height, turn;
    bool waypoint, street = false;
    int bend = 0; // Anticipated change of heading, independent of the pilot's yaw.
    CircuitCue(const TrialClock &clock, V position, V forward, double speed = 0.) {
        const auto &track = clock.route();
        index = clock.nextMark();
        name = track.markName(index);
        target = track.circuitGuidance(position, index);
        waypoint = target != track.mark(index);
        const V offset = target - position;
        height = offset.y;
        gap = glm::length(glm::dvec2(offset.x, offset.z));
        turn = glm::degrees(std::atan2(glm::dot(offset, glm::cross(forward, up)), glm::dot(offset, forward)));
        // The two street crossings are raised intermediate points, not turns.
        street = waypoint && std::string_view(track.key) == "verrieres-sport-v1" &&
                 (index == 2 || index == 5);
        // Look through a blind waypoint, or through the current gate when
        // the bend coincides with it. Warn early enough to brake in Sport.
        if (track.circuit() && !street && index > 0 && (waypoint || index + 1 < track.markCount()) &&
            gap <= std::clamp(2.2 * speed, 8., 36.) && std::abs(turn) <= 125.) {
            const double s = track.station(target);
            const bool alongPath = track.layout != CityTrial::Route::Verrieres;
            const V incoming = target - (alongPath ? track.circuitPoint(s - 1.) : track.mark(index - 1));
            const V outgoing = (alongPath ? track.circuitPoint(s + 1.) :
                                track.mark(waypoint ? index : index + 1)) - target;
            const double yaw = glm::degrees(std::atan2(glm::dot(outgoing, glm::cross(incoming, up)),
                                                        incoming.x * outgoing.x + incoming.z * outgoing.z));
            if (std::abs(yaw) > 32.)
                bend = yaw > 0. ? 1 : -1;
        }
    }
    bool crossing() const { return street; }
    const char *steering() const {
        if (std::abs(turn) > 125.)
            return tr("Demi-tour", "Turn around");
        if (bend)
            return bend < 0 ? tr("Freine, puis gauche", "Brake, then left")
                            : tr("Freine, puis droite", "Brake, then right");
        if (std::abs(turn) > 6.)
            return turn > 0. ? tr("À droite", "Turn right") : tr("À gauche", "Turn left");
        if (crossing())
            return tr("Survole la rue", "Cross the street");
        return tr("Dans l’axe", "On course");
    }
};

struct Debrief {
    int sector = -1; // Zero-based practice target, or no sector to single out.
    bool compared = false;
    double totalDelta = 0.;
    Splits delta{};
    std::string text, checkpoint;

    // An interrupted trial also singles out one sector, but has no gap.
    // Use the same wording and precision on both result cards.
    std::string gap(int i) const {
        if (!compared)
            return {};
        char value[48];
        std::snprintf(value, sizeof value, "%s%+.3f s",
                      i == sector ? tr("Plus lent   ", "Slower   ") : "", delta[i]);
        return value;
    }
};

// A time difference identifies a sector, not the cause of the delay. Suggest
// a manoeuvre based on the gates, without claiming to have detected a mistake.
inline const char *sectorTip(const CityTrial &track, int sector) {
    if (track.cathedral()) {
        if (sector == 0)
            return tr("Reste dans l’axe des fresques.", "Hold the line between the murals.");
        if (sector == 1)
            return tr("Ralentis au Louvre avant la pointe de la Cité.",
                      "Slow down at the Louvre before the turn.");
        return tr("Remonte dès la sortie du Petit-Pont.", "Climb as soon as you clear Petit-Pont.");
    }
    if (track.tunnel()) {
        if (sector == 0)
            return tr("Suis la pente dès les fresques.", "Follow the slope from the murals.");
        if (sector == 1)
            return tr("Garde le centre dans la courbe.", "Stay centred through the bend.");
        return tr("Remonte après le porche.", "Climb after clearing the portal.");
    }
    if (track.sentier()) {
        if (sector == 0)
            return tr("Freine avant la sortie du Grand-Cerf.", "Brake before leaving Grand-Cerf.");
        if (sector == 1)
            return tr("Garde l’axe sous Bourg-l’Abbé.", "Hold the centre line in Bourg-l’Abbé.");
        return tr("Anticipe la sortie place du Caire.", "Prepare for the exit onto Place du Caire.");
    }
    if (track.ventre()) {
        if (sector == 0)
            return tr("Descends dès le jardin Mandela.", "Start descending over Mandela Garden.");
        if (sector == 1)
            return tr("Reste bas sous les passerelles.", "Stay low below the footbridges.");
        return tr("Anticipe la traversée de Rivoli.", "Line up early to cross Rivoli.");
    }
    if (std::string_view(track.key) == "verrieres-sport-v1") {
        if (sector == 0)
            return tr("Vise le porche de Jouffroy en sortie.", "Line up with the Jouffroy entrance.");
        if (sector == 1)
            return tr("Freine avant de descendre l’escalier.", "Brake before descending the stairs.");
        return tr("Anticipe le coude de Verdeau.", "Set up early for the Verdeau bend.");
    }
    if (std::string_view(track.key) == "iena-v1") {
        if (sector == 0)
            return tr("Descends avant le pont.", "Start descending before the bridge.");
        if (sector == 1)
            return tr("Vise le centre de l’arche.", "Aim for the centre of the arch.");
        return tr("Remonte à la sortie du pont.", "Climb after clearing the bridge.");
    }
    if (track.bent() && sector == 1)
        return tr("Freine avant le virage à gauche.", "Brake before the left turn.");
    const V shift = track.gates[sector + 1] - track.gates[sector];
    const double side = glm::dot(shift, track.right(sector));
    if (std::abs(side) > std::max(.35, std::abs(shift.y)))
        return side > 0. ? tr("Décale-toi à droite dès la porte.", "Move right as you clear the gate.")
                         : tr("Décale-toi à gauche dès la porte.", "Move left as you clear the gate.");
    if (std::abs(shift.y) < .35)
        return tr("Garde une hauteur stable.", "Hold a steady height.");
    return shift.y > 0. ? tr("Monte dès la sortie de la porte.", "Climb as you clear the gate.")
                        : tr("Amorce la descente dès la porte.", "Start descending at the gate.");
}

inline Debrief debrief(const TrialClock &clock, const Personal &personal, bool assisted) {
    Debrief out;
    if (!clock.active)
        return out;
    if (!clock.complete()) {
        out.sector = clock.cleared();
        // next is zero-based. Skipped sectors in a practice run don't
        // count as gates cleared by this pilot.
        if (clock.route().circuit() && clock.nextMark() > clock.route().markForGate(clock.first)) {
            const int last = clock.nextMark() - 1;
            out.checkpoint = std::to_string(last + 1) + " / " + std::to_string(clock.route().markCount()) +
                             "   " + clock.route().markName(last);
        } else if (clock.next == clock.first)
            out.checkpoint = tr("Aucune porte franchie", "No gate cleared");
        else {
            char gate[64];
            std::snprintf(gate, sizeof gate, tr("Dernière porte franchie   %d / 4",
                                                "Last gate cleared   %d / 4"), clock.next);
            out.checkpoint = gate;
        }
        const char *tip = clock.next == clock.first
                              ? tr("Vise le centre de la porte turquoise.", "Aim for the turquoise gate centre.")
                              : sectorTip(clock.route(), out.sector);
        out.text = "S" + std::to_string(out.sector + 1) + "   " + tip;
        return out;
    }
    if (assisted || clock.first) {
        out.text = clock.first ? tr("Repars du début pour valider un temps.",
                                    "Restart from the first gate to set a ranked time.")
                               : tr("Parcours terminé hors classement.", "Unranked course complete.");
        return out;
    }
    const auto valid = [](double s) { return s > 0. && s < 1200.; };
    if (personal.best.course != clock.course ||
        !std::all_of(personal.previous.begin(), personal.previous.end(), valid) ||
        !std::all_of(clock.split.begin(), clock.split.end(), valid)) {
        out.text = tr("Toutes les portes franchies.", "All gates cleared.");
        return out;
    }
    out.compared = true;
    // Round the full flight once, independently of the three displayed gaps.
    out.totalDelta = splitDelta(clock, personal.previous);
    for (int i = 0; i < 3; ++i) {
        // Compare at HUD precision. Tiny timing differences must not prompt
        // a retry for an apparent +0.000 s, or display a negative zero.
        const double ms = std::round((clock.split[i] - personal.previous[i]) * 1000.);
        out.delta[i] = ms == 0. ? 0. : ms / 1000.;
        if (ms > 0. && (out.sector < 0 || out.delta[i] > out.delta[out.sector]))
            out.sector = i;
    }
    if (out.sector < 0) {
        out.text = tr("Plus rapide ou à égalité sur les trois secteurs.",
                      "Matched or faster in all three sectors.");
    } else {
        char prefix[32];
        std::snprintf(prefix, sizeof prefix, "S%d  %+.3f s   ", out.sector + 1, out.delta[out.sector]);
        out.text = std::string(prefix) + sectorTip(clock.route(), out.sector);
    }
    return out;
}

// R / West only. A complete restart and practising sector one share the
// same spawn, but only the former can replace a personal best.
struct Retry {
    int sector = 0;
    bool practice = false;
};

inline Retry retry(const TrialClock &clock, const Personal &personal, bool assisted, bool atResult) {
    if (atResult) {
        const int sector = debrief(clock, personal, assisted).sector;
        if (sector >= 0)
            return {sector, true};
    } else if (!clock.complete()) {
        const int sector = clock.cleared();
        return {sector, assisted || sector != 0};
    }
    return {};
}
} // namespace ik::trial
