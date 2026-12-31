// CPU only. Exercise the real record formats in an isolated profile.
#include "passport.hpp"
#include "gpu/mystery_session.hpp"
#include "gpu/train_session.hpp"
#include <barrier>
#include <future>
#include <iostream>
#include <thread>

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
    require(p.races == int(p.trials.size()) && p.completed == p.total - 1 && p.next == 0 && p.rank == 5 &&
                p.lastTrain.score == -1 && !fs::exists(passport::lastTrainPath), "Original passport");
    require(reward.promoted && !reward.next && reward.rank == 5 && reward.completed == p.total - 1 &&
            std::string(reward.title()) == p.title() && !passport::earned(false, Medal::Gold).promoted,
            "Final promotion and replay");
    passport::LastTrain run, best;
    run.score = 89;
    for (size_t i = 0; i < run.count; ++i) {
        double t = (i + 1 == run.count ? 86.3625 : double(i) / run.hz);
        run.frames.push_back({t, V(4430. + t * 9., 44., -2960.), Q(1., 0., 0., 0.)});
    }
    require(passport::saveLastTrain(run, best, reward) && reward.first && !reward.promoted &&
                reward.rank == 5 && reward.medal == Medal::Silver && reward.completed == p.total,
            "Extra M2 medal must not change the original ace title");
    const auto saved = best.encode();
    for (int score : {89, 73, 12}) {
        run.score = score;
        run.frames[700].p.y += .25;
        require(passport::saveLastTrain(run, best, reward) && !reward.first && !reward.promoted &&
                    best.encode() == saved && passport::LastTrain::load().encode() == saved,
                "Lower and tied attempts keep the record and replay together");
    }
    run.score = 94;
    require(passport::saveLastTrain(run, best, reward) && !reward.first && !reward.promoted &&
                reward.medal == Medal::Gold && passport::LastTrain::load().encode() == run.encode(),
            "Better M2 score updates only M2");
    p = passport::load();
    require(p.completed == p.total && p.lastTrain.score == 94 && p.train.score == 90 && p.rank == 5 &&
                p.blue.score == 89 && !p.next, "Saint-Lazare, blue hour and all trials survive the upgrade");
    run.score = 98;
    run.frames[1000].p.x += 500.;
    require(!passport::saveLastTrain(run, best, reward) && !reward.active() &&
                passport::readLastTrain().score == 94, "Impossible jump cannot replace a live take");
    const auto text = best.encode();
    for (auto corrupt : {std::string("IKAROS-M2 1 98 2592\n"), text.substr(0, text.size() - 3),
                         text + "trailing", std::string("IKAROS-M2 1 97 1000000000\n"), run.encode()}) {
        std::ofstream(passport::lastTrainPath) << corrupt;
        require(passport::readLastTrain().score == -1 && !passport::saveLastTrain(best, run, reward) &&
                    passport::load().completed == p.total - 1 &&
                    fs::file_size(passport::lastTrainPath) == corrupt.size(),
                "Damaged file cannot award points or be overwritten");
    }
    std::ofstream(passport::lastTrainPath) << text;
    require(passport::load().completed == p.total && passport::readLastTrain().score == 94,
            "The original replay works again after restoration");
    // This game opened before another pilot set the same score. Keep the
    // earlier replay without announcing that this attempt broke the record.
    gpu::TrainSession tied;
    tied.start(true, true);
    tied.waiting = false;
    tied.mission.done = true;
    tied.mission.score = {40, 25, 20, 9};
    tied.current.frames = best.frames;
    tied.current.frames[700].p.y += .25;
    require(tied.finish(true) && !tied.improved && !tied.reward.first && tied.best.encode() == text,
            "A record tied in another session must not be announced as new");

    std::array<bool, 4> success{};
    std::barrier ready(4);
    {
        std::array<std::jthread, 4> sessions;
        for (size_t i = 0; i < sessions.size(); ++i)
            sessions[i] = std::jthread([&, i] {
                auto attempt = best;
                attempt.score = 99 - int(i);
                attempt.frames[700].p.y += .125 * i;
                passport::LastTrain winner;
                passport::Reward result;
                ready.arrive_and_wait();
                success[i] = passport::saveLastTrain(attempt, winner, result) && winner.score >= attempt.score;
            });
    }
    auto expected = best;
    expected.score = 99;
    require(std::all_of(success.begin(), success.end(), [](bool ok) { return ok; }) &&
                passport::LastTrain::load().encode() == expected.encode(),
            "Concurrent M2 results preserve the highest score and its own replay");

    // Simulate a second instance suspended during publication. The test
    // releases its lock even if a future regression blocks the game.
    const int held = ::open("local/derniere-rame.lock", O_RDWR | O_CLOEXEC);
    require(held >= 0 && ::flock(held, LOCK_EX | LOCK_NB) == 0, "Hold the M2 record lock");
    gpu::TrainSession blocked;
    blocked.start(true, true);
    blocked.waiting = false;
    blocked.mission.done = true;
    blocked.mission.score = {40, 25, 20, 15};
    blocked.current.frames = expected.frames;
    blocked.best = expected;
    auto publish = std::async(std::launch::async, [&] { return blocked.finish(true); });
    const auto status = publish.wait_for(std::chrono::seconds(2));
    ::close(held);
    require(!publish.get() && status == std::future_status::ready && blocked.recordError &&
                !blocked.improved && !blocked.reward.active() && blocked.reviewable() &&
                blocked.best.encode() == expected.encode() &&
                passport::LastTrain::load().encode() == expected.encode(),
            "Suspended M2 writer must not block the debrief or replace the saved replay");
    fs::remove(passport::lastTrainPath);
    fs::create_symlink("saint-lazare.txt", passport::lastTrainPath);
    require(!passport::saveLastTrain(best, run, reward) && passport::readLastTrain().score == -1 &&
                passport::readMission(false).score == 90, "Symlink cannot redirect a record");
    std::cout << p.title() << " • " << p.completed << '/' << p.total << '\n';
}
