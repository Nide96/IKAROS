#pragma once
#include "gpu/endurance_flight.hpp"
#include "gpu/flight_recording.hpp"
#include "gpu/ground_inspection.hpp"
#include "gpu/review_inspection.hpp"
#include "gpu/railway_survey.hpp"
#include "gpu/frame_trace.hpp"

namespace ik::gpu::long_flight {
// Dedicated offscreen validation. Do not mix video readback or encoding
// with the timings. Each timed frame is complete at the GPU fence.
template <class Game> void urban(Game &g, const std::string &stamp, bool ground = false, bool railTest = false) {
    auto &p = g.pilot;
    auto &d = g.d;
    auto &draw = g.draw;
    if (!d.offscreen || d.window || !draw.medium || !draw.taa || draw.samples != SDL_GPU_SAMPLECOUNT_4 ||
        draw.budget.profile != Budget::Extreme110 || !p.traffic || p.demo ||
        d.color != SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM ||
        d.renderer.find("AMD Radeon 780M Graphics") == std::string::npos)
        throw std::runtime_error("Le contrôle 0.56 nécessite la Radeon 780M hors écran");
    const auto id = (railTest ? "rails-paris-" : ground ? "sols-paris-" : "urbain-paris-") + stamp, out = "runs/" + id, pictures = "captures/" + id + "-";
    std::filesystem::create_directories("runs");
    std::filesystem::create_directories("captures");
    auto verify = [&] {
        if (draw.activeExtents() != std::array<unsigned, 4>{2112, 1320, 2112, 1320} ||
            draw.activeShadowSide() != 3072 || d.window || !d.offscreen)
            throw std::runtime_error("Cible hors écran modifiée");
    };
    auto render = [&](const std::string &path = {}) {
        if (!g.frame(true, path, false))
            throw std::runtime_error("Image manquante");
        verify();
    };
    p.startFree(0, GPS);
    p.f.streetOffset = 0.;
    p.f.actorWeather = p.weather = 0;
    p.selectCamera(1);
    p.hud = false;
    auto look = [&](V eye, V target, double t, int light) {
        p.f.actorLight = p.lighting = light;
        V dir = glm::normalize(target - eye);
        Pose a{};
        a.p = eye;
        a.rpm = 10800.;
        a.q = glm::angleAxis(atan2(-dir.x, -dir.z), up) * glm::angleAxis(asin(dir.y) - .113, right);
        p.observePose(a, t, false);
    };
    if (railTest) {
        railwaySurvey(d, look, render, out, pictures);
        return;
    }
    if (ground) {
        parisGround(g, out, pictures, look, render);
    } else {
        auto photo = [&](const char *name, V eye, V target, double t = 0., int light = 1) {
            look(eye, target, t, light);
            for (int i = 0; i < 32; ++i)
                render();
            render(pictures + name + ".png");
        };
        using tuileries::point;
        photo("joggeurs", point(66, 0, 1.5), point(89, 0, 1.3));
        photo("velos", point(548, 0, 1.52), point(566, 0, 1.28));
        photo("velos-nuit", point(548, 0, 1.52), point(566, 0, 1.28), .75, 2);
        photo("jazz", {245.365, 3.83, -491.093}, {239.831, 2.85, -493.619}, 3.5, 2);
        photo("escale", {1868.372, 3.99, -711.388}, {1870.222, 3.01, -705.593}, 3.5, 2);
        photo("service", {155.583, 3.53, -272.078}, {153.595, 2.49, -268.221}, 5.76);
        photo("hirondelles", {252.181, 9.82, -402.396}, {255.552, 3.42, -377.006}, 5., 2);
        photo("jour", {252.181, 9.82, -402.396}, {255.552, 3.42, -377.006}, 5., 1);

        // Independent moving camera sweeps, including a reference with
        // the outdoor passes forced on. Keep the identical city, sky and clock.
        std::ofstream timings(out + ".csv");
        timings << "scene,frame,ns,hidden,walkers,boats\n";
        auto sample = [&](const char *name, auto path, bool optimize = true) {
            draw.tunnelCulling = optimize;
            path(0.);
            for (int i = 0; i < 48; i++)
                render();
            for (int i = 0; i < 240; i++) {
                auto start = SDL_GetTicksNS();
                path(i / 60.);
                render();
                auto ns = SDL_GetTicksNS() - start;
                auto stats = draw.activity();
                timings << name << ',' << i << ',' << ns << ',' << draw.insideGallery << ',' << stats.walkers
                        << ',' << stats.boats << '\n';
            }
        };
        auto tunnel = [&](double t) {
            double u = 510. + 13. * t;
            look(point(u, 0., 1.72), point(u + 18., 0., 1.55), t, 1);
        };
        sample("reference", tunnel, false);
        sample("tunnel", tunnel);
        sample("sortie", [&](double t) {
            double u = 852. + 16. * t;
            look(point(u), point(u + 19.), t, 1);
        });
        sample("terrasses",
               [&](double t) { look({249. + 4. * t, 6.6, -412. + 4. * t}, {255.552, 3.42, -377.006}, t, 2); });
        timings.close();
        if (!timings)
            throw std::runtime_error("Chronométrage incomplet");

    }
    constexpr int hz = FlightMovie::inspectionHz;
    static_assert(hz == 30);
    p.lighting = 1;
    p.weather = 0;
    if (std::string_view(cityTrials.at(20).key) != "cathedrale-sport-v1")
        throw std::runtime_error("Parcours introuvable");
    p.startTrial(20, 0, false);
    for (int i = 0; i < 48; i++)
        render();
    // Independent sweep. Include the physics controller, live HUD and
    // renderer, without reading pixels back or running the movie encoder.
    std::ofstream lap(out + "-chrono.csv");
    lap << "frame,gate,ns\n";
    std::vector<FrameTrace> traces(210 * hz);
    int count = 0;
    while (count < 210 * hz && !p.trialFinished()) {
        auto &trace = traces[count];
        auto start = SDL_GetTicksNS();
        trace.begin();
        trace.mark(FrameTrace::Events);
        for (int k = 0; k < 2 && !p.trialFinished(); ++k)
            p.advanceTrial(referenceCircuit(p.f, .94), 8);
        trace.mark(FrameTrace::Route); // Physics and reference controller.
        if (!g.frame(true, {}, true, 0, nullptr, nullptr, nullptr, &trace))
            throw std::runtime_error("Chrono interrompu");
        trace.end(draw.mirrorRows, draw.tiles.nearUpdated);
        const auto elapsed = SDL_GetTicksNS() - start;
        verify();
        lap << count++ << ',' << p.f.rush.nextMark() << ',' << elapsed << '\n';
    }
    lap.close();
    if (!lap || !p.f.done || !p.f.rush.complete() || p.race.saved || p.race.record || !p.race.assisted)
        throw std::runtime_error("Chrono incomplet");
    std::ofstream details(out + "-stages.csv");
    FrameTrace::header(details);
    for (int i = 0; i < count; ++i)
        traces[i].write(details, "cathedrale", i);
    details.close();
    if (!details)
        throw std::runtime_error("Trace du chrono incomplète");
    int frames = count;
    if (!ground) {
        p.startTrial(20, 0, false);
        for (int i = 0; i < 48; ++i)
            render();
        Sound mixer;
        mixer.track.music = Music::Off;
        mixer.track.compare = true;
        mixer.track.scene = Listening::Pilot;
        mixer.track.airborne = true;
        mixer.track.lastMode = SPORT;
        std::ofstream pcm(out + ".f32", std::ios::binary);
        std::ofstream course(out + "-vol.csv");
        course << "frame,x,y,z,gate,tunnel,reverb,elapsed\n" << std::fixed << std::setprecision(6);
        FlightMovie movie("inspection-cathedrale-" + stamp);
        FlightCapture capture(d.dev, d.color, movie);
        movie.start(true);
        frames = 0;
        auto take = [&](bool fly) {
            if (!g.frame(true, {}, true, 0, nullptr, &capture))
                throw std::runtime_error("Vol interrompu");
            verify();
            mixer.track.prepare(p.f, Listening::Pilot, F2(0), 0, 0, true);
            std::array<float, 2 * 48000 / hz> samples;
            mixer.synth(samples.data(), 48000 / hz, p.f, fly, true, .73, 0.f);
            pcm.write(reinterpret_cast<const char *>(samples.data()), sizeof samples);
            const auto &a = p.f.a;
            course << frames++ << ',' << a.p.x << ',' << a.p.y << ',' << a.p.z << ',' << p.f.rush.nextMark()
                   << ',' << mixer.track.field.echo.tunnel << ',' << mixer.track.field.echo.target << ','
                   << p.f.rush.elapsed(p.f.flying) << '\n';
        };
        while (frames < 210 * hz && !p.trialFinished()) {
            take(true);
            for (int k = 0; k < 2 && !p.trialFinished(); ++k)
                p.advanceTrial(referenceCircuit(p.f, .94), 8);
        }
        if (!p.f.done || !p.f.rush.complete() || p.f.crashed || p.f.drillMiss || !p.race.assisted ||
            p.race.saved || p.race.record || p.race.userFlight() || p.race.medal != Medal::None)
            throw std::runtime_error("Traversée de Paris incomplète");
        for (int i = 0; i < 60; ++i)
            take(false);
        movie.close();
        pcm.close();
        course.close();
        if (!pcm || !course)
            throw std::runtime_error("Enregistrement incomplet");
    }
    d.verify(true);
    std::ofstream report(out + ".txt");
    report << "IKAROS = " << (ground ? "sols-1" : "urbain-2") << "\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
           << "\nVideo driver = " << d.video << "\nPresent = offscreen\nFullscreen = 0\nInternal = 2112x1320"
           << "\nViewport = 1920x1200\nTAA = 1\nMSAA = 4\nTraffic = 1\nGates = " << p.f.rush.nextMark()
           << "\nFrames = " << frames << "\nElapsed = " << std::setprecision(10)
           << p.f.rush.elapsed(p.f.flying) << '\n';
    if (ground) report << "Raccords = 1\n";
    report.close();
    if (!report)
        throw std::runtime_error("Rapport incomplet");
    // Separate from the timed sweeps. Inspect actual first-person departures
    // and the live GPS guide without injecting a camera or touching records.
    if (ground) {
        const auto prefix = "captures/premier-vol-" + stamp + "-";
        auto shot = [&](const std::string &name) {
            for (int i = 0; i < 10; ++i) {
                if (!g.frame(true, i == 9 ? prefix + name + ".png" : std::string{}, true))
                    throw std::runtime_error("Capture du premier vol interrompue");
                verify();
            }
        };
        auto prepare = [&](LaunchSettings::Intro which) {
            const auto plan = LaunchSettings{}.firstFlight(which);
            p.startFree(plan.site, GPS);
            p.configure(plan);
            if (!p.hud || p.f.mode != GPS || p.f.departure != unsigned(plan.site) || p.viewId() != 1)
                throw std::runtime_error("Plan initial incorrect");
        };
        prepare(LaunchSettings::Tunnel);
        shot("rampe");
        for (int i = 0; i < 90; ++i)
            p.advanceSticks({.36, 0., 0., 0.}, 8);
        if (p.f.crashed || p.f.grounded)
            throw std::runtime_error("Décollage impossible sur la rampe");
        shot("tuileries");
        prepare(LaunchSettings::Iena);
        shot("iena");
        for (int i = 0; i < 180 && !p.f.iena.lifted; ++i)
            p.advanceSticks({.37, 0., 0., 0.}, 8);
        for (int i = 0; i < 300 && !p.f.iena.braked; ++i)
            p.advanceSticks({}, 8);
        shot("approche");
        int under = 0;
        for (int i = 0; i < 2700 && p.f.iena.clearedAt < 0.; ++i) {
            p.advanceSticks(p.f.quayTutor(), 8);
            if (p.f.iena.entrance && under < 4) {
                if (!g.frame(true, prefix + "arche-" + std::to_string(++under) + ".png", true))
                    throw std::runtime_error("Traversée interrompue");
                verify();
            }
        }
        if (p.f.crashed || under != 4 || p.f.iena.clearedAt < 0. || p.f.mode != GPS)
            throw std::runtime_error("Passage sous le pont non validé");
        shot("invitation");
        // Inspect the replay and both finish cards after all timed sweeps.
        inspectReview(p, shot);
        d.verify(true);
    }
    std::cout << "Rapport • " << out << ".txt\n";
}
} // namespace ik::gpu::long_flight
