#pragma once
#include "trial_ghost.hpp"

namespace ik::passport {
// One file pairs the M2 score with the matching take. No reference flight,
// trial ghost or legacy Saint-Lazare score is a valid substitute.
inline constexpr auto lastTrainPath = "local/derniere-rame.txt";
struct LastTrain {
    int score = -1;
    std::vector<trial::Frame> frames;
    // Version 1 covers the complete Barbès to La Chapelle run, including
    // the three seconds before departure. Keep the final 480 Hz tick too.
    static constexpr int hz = 30;
    static constexpr size_t count = 2592;
    bool valid() const {
        if (score < 0 || score > 100 || frames.size() != count ||
            !(frames.back().t >= 86.35 && frames.back().t <= 86.37) ||
            !(glm::distance(frames.front().p, V(4473., 40., -2962.41)) < 60.))
            return false;
        for (size_t i = 0; i < frames.size(); ++i) {
            const auto &f = frames[i];
            if (!(std::abs(glm::length(f.q) - 1.) < .001) ||
                (i + 1 < count && !(std::abs(f.t - double(i) / hz) < .00001)) ||
                (i && !(glm::distance(f.p, frames[i - 1].p) <= 3.)))
                return false;
        }
        return true;
    }

    std::string encode() const {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << "IKAROS-M2 1 " << score << ' ' << frames.size() << '\n' << std::setprecision(17);
        for (const auto &f : frames)
            out << f.t << ' ' << f.p.x << ' ' << f.p.y << ' ' << f.p.z << ' ' << f.q.w << ' '
                << f.q.x << ' ' << f.q.y << ' ' << f.q.z << '\n';
        return out.str() + "END\n";
    }

    static LastTrain load() {
        namespace fs = std::filesystem;
        std::error_code ec;
        if (!fs::is_regular_file(fs::symlink_status(lastTrainPath, ec)) || ec ||
            fs::file_size(lastTrainPath, ec) > 1024 * 1024 || ec)
            return {};
        std::ifstream in(lastTrainPath);
        in.imbue(std::locale::classic());
        LastTrain take;
        std::string magic;
        int version;
        size_t n;
        if (!(in >> magic >> version >> take.score >> n) || magic != "IKAROS-M2" || version != 1 || n != count)
            return {};
        take.frames.resize(n);
        for (auto &f : take.frames)
            if (!(in >> f.t >> f.p.x >> f.p.y >> f.p.z >> f.q.w >> f.q.x >> f.q.y >> f.q.z))
                return {};
        if (!(in >> magic) || magic != "END" || !(in >> std::ws).eof() || !take.valid())
            return {};
        return take;
    }
};
} // namespace ik::passport
