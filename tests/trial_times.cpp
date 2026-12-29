// Local, CPU-only gate timing, medal calibration and ghost exchange.
#include "trial_reference.hpp"
#include "menu/control.hpp"
#include "trial_log.hpp"
#include <cstring>
namespace fs = std::filesystem;
using namespace ik;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void checkCathedral() {
    const auto &track = cityTrials.at(20);
    const auto &map = perthMap(true);
    require(track.cathedral() && track.markCount() == 12 && track.length() > 2000., "Missing long trial");
    for (int i = 0; i < track.markCount(); ++i) {
        const auto p = track.mark(i), side = glm::cross(track.markNormal(i), up);
        // Include the outer pointers, not just the centre flown by the reference pilot.
        for (int j = 0; j < 72; ++j) {
            const double a = 2. * pi * j / 72.;
            const V edge = p + 1.25 * track.markRadius(i) * (std::cos(a) * side + std::sin(a) * up);
            require(edge.y > .10 && !map.intersects(p, edge, V(.0625)), "Obstructed cathedral hoop");
        }
        if (i == 7 || i == 9 || i == 10)
            require(map.intersects(p, p + 13. * up), "Missing bridge above river gate");
    }
    require(!map.intersects(track.mark(11), track.mark(11) + 13. * up), "Covered finish at Notre-Dame");
}

struct Run {
    Record race;
    Log log;
};

// Commands at 60 Hz, dynamics and contacts at 480 Hz. Keep the same
// controllers as the reference flights in rivoli.cpp. Only vary pitch.
Run lap(int id, double pitch, const Params &settings) {
    Flight f;
    f.c = settings;
    f.launchTrial(id);
    const auto &track = f.rush.route();
    Sticks u{};
    Run run;
    for (int i = 0; i < 240 * 480 && !f.done && !f.crashed && !f.drillMiss; ++i) {
        if (i % 8 == 0) {
            V delta = track.gates[f.rush.next] - f.a.p;
            double lateral = glm::dot(delta, track.right()), drift = glm::dot(f.a.v, track.right());
            u = id == 0 ? Sticks{clamp(.24 * delta.y - .074 * f.a.v.y, -.32, .32), 0., 0., pitch}
                        : Sticks{clamp(.38 * delta.y - .077 * f.a.v.y, -.75, .75), 0.,
                                 clamp(.12 * lateral - .035 * drift, -.65, .65), pitch};
            if (track.circuit())
                u = referenceCircuit(f, pitch);
            else if (track.bent())
                u = referenceTurn(f, pitch);
        }
        f.tick(u);
        run.log.push(f, u);
    }
    require(f.done && !f.crashed && !f.drillMiss && f.rush.complete() && !run.log.assisted &&
                f.mode == SPORT && f.rush.first == 0,
            "Invalid reference flight");
    Record &r = run.race;
    r.trial = id;
    r.perth = r.free = r.unlimited = true;
    r.paris = f.paris;
    r.result = "passed";
    r.split = f.rush.split;
    r.raceSeconds = f.rush.elapsed(f.flying);
    require(trial::eligible(r) && !r.validGhost(), "Wrong classification");
    auto ghost = trial::fromLog(run.log, id, r.split);
    require(ghost && ghost->gate[0] <= step + 1.e-7, "Missing sample just before the start line");
    double t = 0;
    for (int i = 0; i < 4; ++i) {
        if (i)
            t += r.split[i - 1];
        auto pose = ghost->at(t);
        require(pose && std::abs(glm::dot(pose->p - track.gates[i], track.normal(i))) < 1.e-6 &&
                    glm::length(pose->p - track.gates[i]) <= track.radius + 1.e-6,
                "Ghost drifted off the gate");
    }
    require(!ghost->at(-.001) && !ghost->at(t + .001), "Ghost outside timed course");
    return run;
}

void corrupt(const fs::path &file, const trial::Ghost &clean) {
    const auto good = trial::encode(clean);
    const auto saved = trial::name(clean.course, false);
    auto contents = [&] {
        std::ifstream in(saved);
        return std::string(std::istreambuf_iterator<char>(in), {});
    };
    const auto before = contents();
    auto reject = [&](std::string text) {
        require(trial::publish(file, text), "Bad fixture failed");
        int selected = -1;
        require(!trial::importFile(file, selected) && selected == -1 && contents() == before,
                "Invalid import replaced the visiting ghost");
    };
    reject(good.substr(0, good.size() - 1));
    reject(good.substr(0, good.size() / 2));
    reject(good + "END\n");
    for (const auto &[from, to] :
         {std::pair{"GHOST 1", "GHOST 8"}, {"-v1", "-v8"}, {"SPORT", "GPS"}, {"clean", "assisted"}}) {
        std::string s = good;
        reject(s.replace(s.find(from), std::strlen(from), to));
    }
    auto invalid = [&](auto damage) {
        trial::Ghost copy = clean;
        damage(copy);
        reject(trial::encode(copy));
    };
    invalid([](auto &copy) { copy.frames[2].p.x = std::numeric_limits<double>::quiet_NaN(); });
    invalid([](auto &copy) { copy.frames[2].q.x = std::numeric_limits<double>::infinity(); });
    invalid([](auto &copy) { copy.frames[2].q = Q(0., 0., 0., 0.); });
    invalid([](auto &copy) { copy.frames[2].t = copy.frames[1].t; });
    invalid([](auto &copy) { copy.frames[2].p.x += 8.; });
    invalid([](auto &copy) { copy.split[1] += .15; });
    invalid([](auto &copy) { std::reverse(copy.frames.begin(), copy.frames.end()); });
    invalid([](auto &copy) { copy.frames.pop_back(); });
    // Preserve all time steps and valid speeds, but shift the trajectory
    // above the rings. Pure monotonicity checks cannot catch this case.
    invalid([](auto &copy) {
        for (auto &frame : copy.frames)
            frame.p.y += 6.;
    });
    fs::resize_file(file, trial::maxBytes + 1);
    trial::Ghost previous = clean;
    require(!trial::read(file, previous) && previous.split == clean.split, "Oversize import passed");
}

void checkDebrief() {
    TrialClock clock;
    trial::Personal p;
    require(trial::debrief(clock, p, false).text.empty(), "Free flight showed trial advice");
    const int id = trialAt(0, 0);
    clock.begin(id);
    clock.next = 4;
    clock.split = {3.04, 3.42, 2.85};
    p.best.course = id;
    p.previous = {3., 3., 2.91};
    p.sectors = {2., 2.99, 2.8}; // Using these would incorrectly flag sector 1.
    auto advice = trial::debrief(clock, p, false);
    require(advice.compared && advice.sector == 1 && advice.delta == trial::Splits{.04, .42, -.06} &&
                advice.text.starts_with("S2") && advice.text.find("+0.420") != std::string::npos,
            "Debrief must compare against one complete personal flight");
    bool wasEnglish = english;
    english = true;
    auto en = trial::debrief(clock, p, false);
    english = false;
    auto fr = trial::debrief(clock, p, false);
    english = wasEnglish;
    require(en.text.find("arch") != std::string::npos && fr.text.find("arche") != std::string::npos &&
                en.text != fr.text && en.sector == fr.sector && en.delta == fr.delta,
            "Debrief lost its localized flying advice");

    clock.split = {2.65, 3.1, 2.49}; // New overall record with room for improvement in sector 2.
    p.best.split = clock.split;
    require(trial::debrief(clock, p, false).sector == 1, "New record compared to itself");
    clock.split = {2.65, 3.0004, 2.9096};
    advice = trial::debrief(clock, p, false);
    require(advice.compared && advice.sector == -1 && advice.delta == trial::Splits{-.35, 0., 0.} &&
                !std::signbit(advice.delta[2]) && !advice.text.empty(),
            "A sub-millisecond fluctuation triggered a retry");
    clock.split = {3.2, 3.2, 2.8};
    require(trial::debrief(clock, p, false).sector == 0, "Equal delays should target the first sector");
    require(!trial::debrief(clock, p, true).compared, "Assisted full flight was ranked");
    clock.first = 1;
    require(!trial::debrief(clock, p, false).compared, "Partial practice was ranked");
    clock.first = 0;
    for (int next = 0; next < 4; ++next) {
        clock.next = next;
        advice = trial::debrief(clock, p, false);
        require(!advice.compared && advice.sector == clock.cleared() && !advice.text.empty(),
                "Interrupted flight should target its current sector");
        require(!advice.checkpoint.empty() && (!next ||
                    advice.checkpoint.ends_with(std::to_string(next) + " / 4")),
                "Incorrect last gate on an interrupted flight");
    }
    clock.begin(id, 2);
    require(trial::debrief(clock, p, true).checkpoint == tr("Aucune porte franchie", "No gate cleared"),
            "Practice counted skipped gates");
    clock.next = 4;
    require(trial::debrief(clock, p, true).checkpoint.empty(), "Last gate on completed practice");
}

void checkIena040(const trial::Ghost &clean, const trial::Ghost &slow) {
    const int id = clean.course;
    auto old = clean;
    for (auto &frame : old.frames)
        frame.p -= 14.58 * upstream;
    require(!old.validate(), "The surveyed Iena gates must reject untranslated poses");
    const auto file = trial::name(id, true);
    auto sectors = old.split;
    sectors[1] -= .01;
    const auto bytes = trial::encode(old, &sectors);
    require(trial::publish(file, bytes), "Write 0.40 personal best");
    trial::Personal personal;
    personal.load(id);
    require(personal.best.split == clean.split && personal.sectors == sectors &&
                personal.previous == clean.split && personal.best.frames.size() == clean.frames.size(),
            "0.40 Iena record and best sectors must survive the bridge survey");
    require(personal.consider(slow, false) && personal.best.split == clean.split &&
                personal.previous == clean.split, "Compare a slower new run with the old record");
    std::ifstream saved(file);
    require(std::string(std::istreambuf_iterator<char>(saved), {}) == bytes, "Reading rewrote the old record");
    int selected = -1;
    trial::Ghost replay;
    require(trial::publish("iena-040.ikg", trial::encode(old)) && trial::importFile("iena-040.ikg", selected) &&
                selected == id && trial::read(trial::name(id, false), replay, id) &&
                replay.frames.size() == clean.frames.size(), "Load the translated visitor a second time");
    for (size_t i = 0; i < clean.frames.size(); ++i)
        require(glm::distance(replay.frames[i].p, clean.frames[i].p) < 1.e-7 &&
                    glm::distance(personal.best.frames[i].p, clean.frames[i].p) < 1.e-7,
                "Iena migration must translate each pose exactly once");
    old.split[1] += .15;
    require(trial::publish("iena-040.ikg", trial::encode(old)) && !trial::importFile("iena-040.ikg", selected),
            "An old Iena start must not bypass timing validation");
}

void exercise(int id, const Params &settings, const fs::path &root) {
    const auto &track = cityTrials[id];
    auto times = track.medals;
    require(times.bronze == 0. ? times.award(40.) == Medal::None :
                times.award(times.gold) == Medal::Gold && times.award(times.silver) == Medal::Silver &&
                times.award(times.bronze) == Medal::Bronze &&
                times.award(times.bronze + .001) == Medal::None &&
                times.award(times.gold + .001) == Medal::Silver && times.award(0.) == Medal::None &&
                times.award(std::numeric_limits<double>::quiet_NaN()) == Medal::None,
            "Medal boundary");
    fs::current_path(root / "pilot-a");
    auto bronze = lap(id, .5, settings), silver = lap(id, .74, settings), gold = lap(id, .94, settings);
    for (const auto &[ref, limit] : {std::pair{bronze.race.raceSeconds, times.bronze},
                                     {silver.race.raceSeconds, times.silver},
                                     {gold.race.raceSeconds, times.gold}})
        require(times.bronze == 0. ? times.award(ref) == Medal::None : std::ceil(ref * 10.) / 10. == limit, "Medals do not match the calibration flights");
    auto &r = gold.race;
    auto &log = gold.log;
    r.assisted = true;
    require(trial::exportFile(log, r).empty(), "Assisted flight exported");
    r.assisted = false;
    r.firstSector = 1;
    require(trial::exportFile(log, r).empty(), "Sector restart exported");
    r.firstSector = 0;
    log.frames.back().mode = ACRO;
    require(trial::exportFile(log, r).empty(), "Wrong mode exported");
    log.frames.back().mode = SPORT;
    auto shared = fs::absolute(trial::exportFile(log, r));
    trial::Ghost clean;
    require(trial::read(shared, clean, id) && clean.split == r.split &&
                !trial::read(shared, clean, (id + 1) % int(cityTrials.size())),
            "Wrong route, invalid file or lost sector");
    std::ifstream in(shared);
    std::string text(std::istreambuf_iterator<char>(in), {});
    require(text.find(root.string()) == std::string::npos && text.find("gas") == std::string::npos &&
                text.find("roll") == std::string::npos,
            "Private fields in shared data");

    fs::current_path(root / "pilot-b");
    menu::Settings prefs;
    prefs.language = track.map;
    menu::Controls controls(prefs, true);
    controls.dropGhost(shared);
    const auto &plan = controls.m.s;
    require(controls.result == menu::Stay && plan.engine == menu::Settings::vulkan && plan.activity == 3 &&
                plan.trial == id && plan.trialGhost == trial::Imported && controls.m.recordTime == 0 &&
                controls.m.importedTime == clean.seconds() && !fs::exists(trial::name(id, true)),
            "A ghost may be selected but must not set a record on a blank profile");
    require(plan.save() && menu::Settings::load().trialGhost == trial::Imported, "Ghost preference lost");
    for (bool vulkanAvailable : {false, true}) {
        auto configured = prefs;
        configured.renderer = menu::Settings::gl;
        menu::Controls classic(configured, vulkanAvailable);
        classic.dropGhost(shared);
        require(classic.m.s.activity == 3 && classic.m.s.trial == id && classic.m.s.map == track.map &&
                    classic.m.s.engine == menu::Settings::gl && classic.m.s.trialGhost == trial::Imported &&
                    classic.m.importedTime == clean.seconds(),
                "Imported ghost ignored explicit OpenGL");
    }
    trial::Ghost away;
    require(trial::read(trial::name(id, false), away, id) && away.split == r.split &&
                away.frames.size() == clean.frames.size(),
            "Lost split on another profile");
    for (double t = 0; t < clean.seconds(); t += .071) {
        const auto a = clean.at(t), b = away.at(t);
        require(a && b && glm::distance(a->p, b->p) < 1.e-7 && std::abs(glm::dot(a->q, b->q)) > .99999,
                "Ghost path changed after import");
    }

    trial::Personal p;
    auto local = trial::fromLog(silver.log, id, silver.race.split);
    require(local && p.consider(*local, true), "Cannot save local time");
    TrialClock clock;
    clock.begin(id);
    clock.next = 4;
    clock.split = local->split;
    auto first = trial::debrief(clock, p, false);
    require(!first.compared && first.sector == -1 && !first.text.empty() && p.previous == trial::Splits{},
            "First personal finish compared to itself or an imported ghost");
    auto slow = trial::fromLog(bronze.log, id, bronze.race.split);
    require(slow && p.consider(*slow, true) && p.best.seconds() == local->seconds(), "Slower record");
    clock.split = slow->split;
    require(p.previous == local->split && trial::debrief(clock, p, false).sector >= 0,
            "Slower flight lost its reference");
    controls.dropGhost(shared);
    corrupt("incorrect.ikg", clean);
    p.load(id);
    require(p.best.seconds() == local->seconds() && p.best.split == silver.race.split &&
                p.previous == silver.race.split && p.sectors == silver.race.split &&
                controls.m.recordTime == local->seconds(),
            "Visitor displaced the personal best");
    require(p.consider(clean, false) && p.best.split == clean.split && p.previous == local->split,
            "New record overwrote the previous reference in the result screen");
    clock.split = clean.split;
    require(trial::debrief(clock, p, false).compared, "New personal record not compared");
    require(!trial::read(trial::name(id, true), away), "Personal file accepted as an imported ghost");
    if (std::string_view(track.key) == "iena-v1")
        checkIena040(clean, *slow);
    std::cout << track.key << " • " << bronze.race.raceSeconds << " / " << silver.race.raceSeconds << " / "
              << gold.race.raceSeconds << " s, " << clean.frames.size() << " poses\n";
}
} // namespace

int main(int argc, char **argv) {
    checkDebrief();
    Params settings;
    std::ifstream cfg("flight.cfg");
    require(cfg && settings.load(cfg), "flight.cfg");
    Flight warm;
    warm.launchTrial(0);
    warm.launchTrial(3);
    checkCathedral();
    auto root = fs::absolute(argc > 1 ? argv[1] : ".work/trials-qa") /
                std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    fs::create_directories(root / "pilot-a");
    fs::create_directories(root / "pilot-b");
    for (int id = 0; id < int(cityTrials.size()); ++id)
        exercise(id, settings, root);
}
