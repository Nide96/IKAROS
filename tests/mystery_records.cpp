#include "gpu/mystery_session.hpp"
#include "sound.hpp"
#include <png.h>
#include <chrono>
#include <stdexcept>
using namespace ik::mystery;
int main() {
    namespace fs = std::filesystem;
    const auto old = fs::current_path();
    const auto tmp =
        fs::temp_directory_path() /
        ("ik-myst-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    auto check = [](bool ok) {
        if (!ok)
            throw std::runtime_error("Mystery album test");
    };
    check(fs::create_directory(tmp));
    fs::current_path(tmp);
    fs::create_directory("captures");
    std::string a = "captures/paris-mystere-123.png", b = "captures/paris-mystere-456.png";
    std::ofstream(a) << "photo";
    std::ofstream(b) << "photo";
    bool changed = false;
    check(!discovered(1) && save(1, 2, 95, 1, a, changed) && changed && discovered(1));
    check(save(1, 2, 72, 3, b, changed) && !changed && best(1, 2) == 95 && picture(1, 2) == a &&
          stars(1, 2) == 3);
    check(save(1, 2, 98, 2, b, changed) && changed && stars(1, 2) == 3 && picture(1, 2) == b);
    check(!best(1, 0) && !best(1, 1) && !discovered(2));
    check(!save(1, 1, 95, 3, a, changed) && !save(1, 2, 105, 1, a, changed));
    std::ofstream(recordPath(1, 2)) << "100 3 captures/paris-mystere-1/../../abc.png";
    check(!discovered(1) && picture(1, 2).empty());
    // Confirm an actual off-centre Grand-Cerf PNG in an isolated journal.
    const std::string file = "captures/paris-mystere-789.png";
    png_image img{};
    img.version = PNG_IMAGE_VERSION;
    img.width = img.height = 1;
    img.format = PNG_FORMAT_RGB;
    const unsigned char rgb[] = {85, 140, 50};
    check(png_image_write_to_file(&img, file.c_str(), false, rgb, 0, nullptr));
    png_image_free(&img);
    fs::current_path(old);
    ik::Flight f;
    const auto &p = places[14];
    f.launchParis(p.site);
    f.grounded = false;
    f.a.p = p.eye;
    const auto delta = p.target - p.eye;
    f.a.q = glm::angleAxis(std::atan2(-delta.x, -delta.z) + glm::radians(20.), ik::up);
    ik::F eye, dir, top;
    float fov;
    aim(f, 14, eye, dir, top, fov);
    ik::gpu::MysterySession session;
    fs::current_path(tmp);
    session.start(14, 0);
    check(session.progress() == 0);
    fs::current_path(old);
    session.mission.sample(f, eye, -dir, top, fov, 1.6f, true);
    fs::current_path(tmp);
    session.record(file);
    check(!discovered(14) && fs::is_regular_file(file));
    fs::current_path(old);
    session.mission.sample(f, eye, dir, top, fov, 1.6f, true);
    fs::current_path(tmp);
    session.record(file);
    session.finish(f.a.p);
    check(session.progress() == 1 && session.visited[14] && session.suggested == 15);
    check(session.credited() && session.improved && best(14,0) == session.mission.score.total() &&
          best(14,0) > 0 && best(14,0) < 80 && stars(14,0) == 1 && picture(14,0) == file);
    std::cout << "Grand-Cerf 20 deg: " << best(14,0) << "/100, journal OK" << std::endl;
    fs::current_path(old);
    // A frontal view taken from the street also earns a discovery.
    f.a.p = {4304., 10.1, -867.6};
    const auto toDoor = ik::parisSites[ik::passage_site::grandCerf].target - f.a.p;
    f.a.q = glm::angleAxis(std::atan2(-toDoor.x, -toDoor.z), ik::up);
    aim(f, 14, eye, dir, top, fov);
    fs::current_path(tmp);
    session.start(14, 1);
    check(session.progress() == 1 && session.visited[14]);
    fs::current_path(old);
    session.mission.sample(f, eye, dir, top, fov, 1.6f, true);
    fs::current_path(tmp);
    session.record(file);
    session.result = true;
    check(session.mission.entrance && session.credited() && session.improved &&
          best(14, 1) == session.mission.score.total() && stars(14, 1) == 2 && picture(14, 1) == file);
    check(session.progress() == 1);
    session.visited[15] = true;
    session.finish(f.a.p);
    check(session.suggested >= 0 && !session.visited[session.suggested]);
    session.visited.fill(true);
    session.finish(f.a.p);
    check(session.credited() && session.progress() == session.count && session.suggested < 0);
    session.visited.fill(false);
    session.record("captures/paris-mystere-404.png");
    session.finish(f.a.p);
    check(session.recordError && !session.credited() && !session.progress() && session.suggested < 0);
    // Chain all locations, starting from a blank profile. Use the same tiny fixture
    // image for each successful write, without creating any real flight captures.
    const auto tour = tmp / "tour";
    fs::create_directories(tour / "captures");
    fs::copy_file(file, tour / file);
    fs::current_path(tour);
    session.start(0, 0);
    for (int step = 1; step <= session.count; ++step) {
        const int id = session.mission.id;
        check(!session.visited[id]);
        fs::current_path(old);
        f.a.p = places[id].eye;
        const auto v = places[id].target - f.a.p;
        f.a.q = glm::angleAxis(std::atan2(-v.x, -v.z), ik::up);
        aim(f, id, eye, dir, top, fov);
        session.mission.sample(f, eye, dir, top, fov, 1.6f, true);
        fs::current_path(tour);
        session.record(file);
        session.finish(f.a.p);
        check(session.credited() && session.progress() == step && discovered(id));
        if (step < session.count) {
            check(session.suggested >= 0 && !session.visited[session.suggested]);
            session.select(session.suggested);
        }
    }
    check(session.suggested == -1);
    session.start(0, 2);
    check(session.progress() == session.count);
    fs::current_path(old);
    // Standalone SDL stream, no playback device or audio driver.
    ik::Sound sound;
    SDL_AudioSpec spec{SDL_AUDIO_F32, 2, 48000};
    sound.stream = SDL_CreateAudioStream(&spec, &spec);
    check(sound.stream);
    sound.shutter(0.);
    check(SDL_GetAudioStreamAvailable(sound.stream) == 0);
    std::array<float, 13440> samples{};
    sound.shutter(1.);
    check(SDL_GetAudioStreamData(sound.stream, samples.data(), sizeof(samples)) == int(sizeof(samples)));
    float first = 0, second = 0;
    for (size_t i = 0; i < samples.size(); i += 2) {
        check(std::isfinite(samples[i]) && samples[i] == samples[i+1] && std::abs(samples[i]) < 1.f);
        auto &peak = i < 5568 ? first : second;
        peak = std::max(peak, std::abs(samples[i]));
    }
    check(first > .1f && second > .1f && std::abs(samples.back()) < .002f);
    sound.shutter(.5);
    std::array<float, 13440> half{};
    check(SDL_GetAudioStreamData(sound.stream, half.data(), sizeof(half)) == int(sizeof(half)));
    for (size_t i = 0; i < samples.size(); ++i)
        check(half[i] == samples[i] * .5f);
    SDL_DestroyAudioStream(sound.stream);
    sound.stream = nullptr;
    std::cout << "Shutter peaks " << first << ", " << second << " • 140 ms" << std::endl;
    fs::remove_all(tmp);
}
