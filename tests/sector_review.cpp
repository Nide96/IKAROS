// CPU only. Compare the finish card to complete, validated flights held in
// memory. No renderer, controller, recording or player profile is opened.
#include "gpu/trial_draw.hpp"
#include "gpu/hud.hpp"
#include <iostream>

using namespace ik;
namespace {
void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

trial::Ghost iena(int s1, int s2, int s3) {
    trial::Ghost g;
    g.course = trialAt(0, 0);
    g.split = {.01 * s1, .01 * s2, .01 * s3};
    const auto &track = cityTrials[g.course];
    const Q orientation(1., 0., 0., 0.);
    g.frames.push_back({0., track.startPosition(), orientation});
    int gate = 0;
    for (int ticks : {30, s1, s2, s3}) {
        const auto start = g.frames.back().p, end = track.gates[gate++];
        for (int i = 1; i <= ticks; ++i)
            g.frames.push_back({.01 * g.frames.size(), glm::mix(start, end, double(i) / ticks), orientation});
    }
    check(g.validate(), "Invalid Iena reference");
    return g;
}

using Card = std::vector<gpu::HudLayout::Point>;
bool same(const Card &a, const Card &b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const auto &p, const auto &q) {
        return p.position == q.position && p.uv == q.uv && p.tint == q.tint;
    });
}

void review(gpu::HudLayout &hud, int pad) {
    const auto old = iena(300, 300, 300), local = iena(180, 420, 430);
    const auto guest = iena(120, 500, 500), current = iena(250, 320, 250);
    Flight f;
    f.mode = SPORT;
    f.done = true;
    auto &clock = f.rush;
    clock.begin(old.course);
    clock.next = 4;
    clock.start = .3;
    clock.last = f.flying = clock.start + current.seconds();
    clock.split = current.split;
    gpu::TrialSession race;
    race.ghost = trial::Imported;
    race.imported = guest;
    race.reference = guest.split;
    auto &p = race.personal;
    auto card = [&]() {
        hud.vertices.clear();
        hud.trialCard(f, race, pad != 0, pad == 2, false);
        for (const auto &point : hud.vertices)
            if (point.uv != gpu::HudLayout::solid)
                check(std::abs(point.position.x - hud.extent.x * .5f) < 290.f &&
                          point.position.y > 0 && point.position.y < hud.extent.y,
                      "Finish text outside card");
        return hud.vertices;
    };
    auto noGap = [&](bool assisted) {
        const auto d = trial::debrief(clock, p, assisted);
        check(!d.compared && d.totalDelta == 0. && d.gap(0).empty() && d.gap(1).empty() &&
                  d.gap(2).empty(), "Gap without a comparable complete personal flight");
    };

    p.consider(current, false);
    race.record = true;
    noGap(false);
    const Card first = card();
    race.reference = {};
    check(same(first, card()), "First finish measured against the visitor");

    p = {};
    p.consider(old, false);
    p.consider(local, false); // Faster S1, slower overall. Keep the original lap as the reference.
    p.consider(current, false);
    race.reference = guest.split;
    const auto d = trial::debrief(clock, p, false);
    check(p.previous == old.split && p.best.split == current.split && p.sectors[0] == local.split[0],
          "Invalid personal history");
    check(d.compared && d.sector == 1 && d.delta == trial::Splits{-.5, .2, -.5} &&
              std::abs(d.totalDelta + .8) < 1.e-9 && d.gap(1) == tr("Plus lent   +0.200 s", "Slower   +0.200 s"),
          "A personal record can include a slower sector");
    check(d.checkpoint.empty() && d.gap(0) == "-0.500 s", "A slower split was labelled as a gate miss");
    const auto retry = trial::retry(clock, p, false, true);
    check(retry.practice && retry.sector == 1, "Wrong practice target");
    const Card ranked = card();
    race.ghost = trial::Off;
    check(!same(first, ranked) && same(ranked, card()), "Imported rival changed the debrief");
    race.ghost = trial::Own;
    race.reference = old.split;
    card();
    race.ghost = trial::Imported;
    race.reference = guest.split;
    race.record = false;
    race.log.assisted = true;
    noGap(true);
    const Card assisted = card();
    p.sectors = {};
    check(same(assisted, card()), "Practice displayed unrelated sector records");
    race.log.assisted = false;
    clock.first = 1;
    noGap(false);
    clock.first = 0;
    f.done = false;
    f.drillMiss = true;
    f.cause = "Porte manquée";
    clock.next = 2;
    noGap(false);
    const auto miss = trial::debrief(clock, p, false);
    check(!miss.checkpoint.empty() && miss.sector == 1, "Missing checkpoint after a real interruption");
    card();
}
} // namespace

int main() {
    gpu::HudLayout hud;
    hud.rasterize();
    for (bool en : {false, true}) {
        english = en;
        for (const F2 size : {F2(800, 600), F2(1280, 800), F2(1920, 1200)}) {
            const float scale = std::min(size.x / 982.f, size.y / 660.f);
            hud.extent = {size / scale, 0.f, 0.f};
            for (int pad = 0; pad < 3; ++pad)
                review(hud, pad);
        }
    }
    std::cout << "Sector review and personal reference, 18 layouts in FR/EN (CPU) OK\n";
}
