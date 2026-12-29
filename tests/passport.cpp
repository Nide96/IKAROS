// CPU only. Exercise the real record formats in an isolated profile.
#include "passport.hpp"
#include "gpu/mystery_session.hpp"
#include <iostream>

using namespace ik;
namespace fs = std::filesystem;

namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
struct Sandbox {
    fs::path home = fs::current_path();
    fs::path temp = fs::temp_directory_path() / ("ik-passport-" + std::to_string(getpid()));
    Sandbox() {
        require(fs::create_directory(temp), "Fresh test profile");
        fs::current_path(temp);
    }
    ~Sandbox() {
        fs::current_path(home);
        fs::remove_all(temp);
    }
};

// Synthetic poses checked by the actual gate clock and personal-best reader.
trial::Ghost fixture(int id) {
    TrialClock clock;
    clock.begin(id);
    const auto &track = clock.route();
    trial::Ghost g;
    g.course = id;
    auto sample = [&](V p) {
        constexpr double dt = 1. / 30.;
        const double t = dt * g.frames.size();
        if (!g.frames.empty())
            require(!clock.advance(g.frames.back().p, p, t, dt), track.key);
        g.frames.push_back({t, p, Q(1., 0., 0., 0.)});
    };
    sample(track.startPosition());
    if (track.circuit()) {
        for (double s = track.markStation(0) - 2.5; s <= track.markStation(track.markCount() - 1) + 1. &&
             !clock.complete(); s += .5)
            sample(track.circuitPoint(s));
    } else {
        auto segment = [&](V target) {
            const V start = g.frames.back().p;
            const int steps = int(std::ceil(glm::distance(start, target) / .5));
            for (int i = 1; i <= steps; ++i)
                sample(glm::mix(start, target, double(i) / steps));
        };
        for (int i = 0; i < 4; ++i) {
            if (i == 2 && track.bent())
                segment(track.corner + 11. * up);
            segment(track.gates[i]);
        }
    }
    g.split = clock.split;
    require(clock.complete() && g.validate(), track.key);
    return g;
}
} // namespace

int main() {
    Sandbox profile;
    auto p = passport::load();
    require(p.completed == 0 && p.rank == 0 && p.next == 1 && fs::is_empty("."), "Empty profile");
    fs::create_directory("captures");
    const std::string a = "captures/paris-mystere-123.png", b = "captures/paris-mystere-456.png";
    const std::string blue = "captures/heure-bleue-789.png";
    for (const auto &file : {a, b, blue})
        std::ofstream(file) << "photo";
    gpu::MysterySession session;
    session.start(14, 0);
    session.record(a);
    require(!session.reward.active() && !passport::load().completed, "Unframed shot");
    session.mission.inZone = session.mission.framed = true;
    session.mission.score.visibility = 10;
    session.record(blue);
    require(session.recordError && !session.reward.active(), "Failed photo storage");
    session.record(a);
    require(session.reward.promoted && session.reward.rank == 1 && session.reward.first &&
            session.reward.completed == 1 && session.reward.medal == Medal::None,
            "Discovery without a medal earns the first rank");
    session.mission.score = {30, 25, 20, 15, 8};
    session.record(a);
    require(session.reward.medal == Medal::Gold && !session.reward.first && !session.reward.promoted,
            "Better picture at the same place is not a second promotion");
    session.retry();
    require(!session.reward.active(), "No stale reward on retry");
    bool better;
    require(mystery::save(14, 0, 98, 1, a, better) && mystery::save(14, 2, 70, 3, b, better),
            "Two difficulties, one discovery");
    p = passport::load();
    require(p.completed == 1 && p.found == 1 && p.gold == 1 && p.rank == 1 && p.next == 5,
            "No double counting");
    require(p.photos[14].level == 0 && p.photos[14].file == a && p.photos[14].autonomy == 3 &&
            p.photos[14].highestLevel == 2, "Best composition independent of autonomy");
    require(mystery::save(14, 2, 98, 3, b, better) && mystery::save(24, 1, 45, 1, b, better),
            "Tied scores and low-scoring valid discovery");
    require(!passport::saveBlue(88, a) && !passport::saveBlue(88, "captures/heure-bleue-1/../456.png") &&
            !passport::saveTrain(-1) && !passport::saveTrain(101), "Invalid input");
    passport::Reward reward;
    require(passport::saveBlue(59, blue, &reward) && !reward.active() &&
            passport::saveTrain(59, &reward) && !reward.active(), "Unmedalled attempts");
    p = passport::load();
    require(p.completed == 2 && p.photos[14].file == b && p.photos[14].level == 2 && p.train.score == 59 &&
            !p.train.completed() && !p.blue.completed(), "Try again below bronze");
    require(passport::saveBlue(75, blue, &reward) && reward.first && reward.medal == Medal::Silver &&
            reward.completed == 3 && !reward.promoted && passport::saveBlue(20, blue, &reward) &&
            !reward.active(), "Blue Hour reward and retry");
    require(passport::saveTrain(60, &reward) && reward.first && reward.medal == Medal::Bronze &&
            reward.completed == 4 && !reward.promoted && passport::saveTrain(30, &reward) &&
            !reward.active(), "Train reward and retry");
    fs::remove(blue);
    p = passport::load();
    require(p.completed == 4 && p.blue.score == 75 && p.blue.file == blue && p.train.score == 60 &&
            p.gold == 1 && p.silver == 1 && p.bronze == 1, "Missing picture preserves score");
    std::ofstream(passport::trainPath) << "90 bad";
    std::ofstream(passport::bluePath) << "95 ../../wrong.png";
    require(passport::load().completed == 2, "Invalid records");
    std::ofstream(blue) << "photo";
    require(passport::saveTrain(90) && passport::saveBlue(89, blue), "Repair invalid scores");
    int promotions = 0;
    for (int id = 0; id < int(p.photos.size()); ++id) {
        const bool first = !mystery::discovered(id);
        require(mystery::save(id, 0, 90, 1, a, better), "Populate journal");
        reward = passport::earned(first, Medal::Gold);
        if (reward.promoted) {
            require(first && reward.rank == promotions + 2 &&
                    reward.completed == passport::Profile::thresholds[reward.rank], "Rank thresholds");
            ++promotions;
        }
    }
    require(promotions == 3, "Intermediate promotions");
    const auto foreign = trial::encode(fixture(0));
    require(trial::publish(trial::name(0, false), foreign) && trial::publish(trial::name(0, true), foreign)
            && !passport::load().races, "Imported ghost never earns a personal best");
    auto finish = [&](int id) {
        auto g = fixture(id);
        require(trial::publish(trial::name(id, true), trial::encode(g, &g.split)), "Publish personal best");
        const auto result = passport::load();
        return passport::earned(true, result.trials[id].medal, passport::aceRoute(id));
    };
    for (int i = 0; i < 18; ++i)
        require(!finish(i).promoted, "No early promotion");
    const auto expert = passport::load();
    require(expert.completed == 70 && expert.rank == 4 && expert.next == 71, "One original race left");
    reward = finish(18);
    require(reward.promoted && reward.completed == 71 && !reward.next && reward.rank == 5,
            "Original collection earns the permanent title");
    for (int i : {19, 20}) {
        reward = finish(i);
        require(!reward.promoted && reward.rank == 5 && reward.completed == 52 + i + 1 && !reward.next,
                "Extra course does not award the title again");
    }
    for (int i : {17, 18})
        require(fs::remove(trial::name(i, true)), "Remove two old records");
    p = passport::load();
    require(p.completed == 71 && p.rank == 4 && p.next == 73, "Two extras cannot replace original races");
    reward = finish(17);
    require(!reward.promoted && reward.completed == 72 && reward.rank == 4 && reward.next == 73,
            "One original race missing at 72");
    reward = finish(18);
    p = passport::load();
    for (int id = 0; id < int(p.trials.size()); ++id)
        require(p.trials[id].seconds > 0. &&
                p.trials[id].medal == cityTrials[id].medals.award(p.trials[id].seconds), cityTrials[id].key);
    require(p.races == int(p.trials.size()) && p.completed == p.total && p.next == 0 && p.rank == 5,
            "Complete passport");
    require(reward.promoted && !reward.next && reward.rank == 5 && reward.completed == p.total &&
            std::string(reward.title()) == p.title() && !passport::earned(false, Medal::Gold).promoted,
            "Final promotion and replay");
    std::cout << p.title() << " • " << p.completed << '/' << p.total << '\n';
}
