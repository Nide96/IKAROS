#pragma once
namespace ik::gpu {
template<class G> void bridgeVulkan(G &game, const char *release) {
    auto &d = game.d;
    auto &r = game.draw;
    auto &p = game.pilot;
    const bool parisVisuel = std::getenv("IKAROS_PARIS_VISUEL") != nullptr;
    p.f.mode = GPS;
    p.f.streetOffset = 0;
    p.f.env.breeze = false;
    p.f.actorWeather = p.weather = 0;
    p.f.actorLight = p.lighting = 1;
    p.hud = false;
    ponts::ensure(!d.offscreen && !p.demo && p.f.paris && p.traffic && p.viewId() == 1 &&
                  r.medium && r.taa && r.samples == SDL_GPU_SAMPLECOUNT_4 &&
                  r.budget.profile == (parisVisuel ? Budget::Extreme110 : Budget::Balanced) && !game.maxFps,
                  "Configuration de contrôle Vulkan incorrecte");
    d.verify(true);
    auto draw = [&](const ponts::View &v, [[maybe_unused]] bool gps, const std::string &name, Uint64 start) {
        p.observePose(v.pose, v.seconds, gps);
        const auto shot = name.empty() ? "" : "captures/" + name + ".png";
        ponts::ensure(game.frame(true, shot, false, start) && !game.limiterNs && !p.paused,
                      "Présentation Vulkan impossible");
        if (parisVisuel)
            ponts::ensure(r.renderPercent()==110 && r.reflectionPercent()==110 && r.activeShadowSide()==3072 &&
                          r.activeExtents()==std::array<unsigned,4>{2112,1320,2112,1320}, "Étendue Extrême 110 % invalide");
        return ponts::Output{p.dir, int(r.renderPercent()), int(r.reflectionPercent())};
    };
    ponts::run(d.window, draw, [&] { requireGPU(SDL_WaitForGPUIdle(d.dev), "Fin du passage"); },
               [&] { d.settleScreen(); });
    d.verify(true);
    if (parisVisuel)
        std::cout << "Trim submitted = " << r.trimTriangles() << "\nRelief blocks = " << r.reliefBlocks() << "\nRelief skipped = " << r.reliefSavings() << "\n";
    std::cout << "IKAROS = " << release << "\nVideo = " << d.video << "\nAPI = Vulkan\nRenderer = "
              << d.renderer << "\nDriver = " << d.driver << "\nProfile = "
              << (parisVisuel ? "Extreme 110 TAA MSAA4" : "Balanced TAA MSAA4") << "\n" << std::flush;
}
} // namespace ik::gpu
