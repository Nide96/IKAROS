#pragma once
#include "rail.hpp"
#include <fstream>
namespace ik::gpu::long_flight {
// Continuous GPU timings and stills have distinct passes. The snapshots
// at a fixed eye sample the train motion at 60 Hz without camera drift.
template <class Device, class Look, class Draw>
void railwaySurvey(Device &d, Look look, Draw render, const std::string &out, const std::string &pictures) {
    std::ofstream timings(out + ".csv");
    timings << "scene,frame,ns\n";
    int total = 0;
    auto sweep = [&](std::string name, V eye, V target, V delta, double t) {
        for (int i = -24; i < 96; ++i) {
            auto begin = SDL_GetTicksNS();
            V offset = double(i - 48) * delta;
            look(eye + offset, target + offset, t + i / 60., 1);
            render();
            auto ns = SDL_GetTicksNS() - begin;
            if (i >= 0) {
                timings << name << ',' << i << ',' << ns << '\n';
                ++total;
            }
        }
        for (int i = 0; i < 24; ++i) {
            look(eye, target, t + .8 + i / 60., 1);
            render(i == 17 || ((name == "halle" || name == "quais") && i > 17)
                       ? pictures + name + std::to_string(i) + ".png"
                       : "");
        }
    };
    auto L = [](double u, double v, double h) {
        return V(6086.5, h, 1414.1) + glm::normalize(V(.646, 0, -.763)) * u +
               glm::normalize(V(.763, 0, .646)) * v;
    };
    sweep("halle", L(41.8, 62, 15.2), L(36, 105, 13), L(0, .1, 0) - L(0, 0, 0), 4.);
    sweep("quais", L(94, 486, 38), L(103, 308, 12), L(-.12, 0, 0) - L(0, 0, 0), 10.);
    sweep("sortie", L(40, 443, 25), L(49, 304, 13), L(.09, 0, 0) - L(0, 0, 0), 14.);
    sweep("voies", L(100, 300, 15), L(107, 380, 12), L(0, .10, 0) - L(0, 0, 0), 6.);
    auto view = [&](std::string name, rail::yards::Yard yard, int island, double length) {
        auto s = yard.departure(island, -1, rail::Stock::Regional, 4, 0., 300.);
        auto c = s.point(s.strip - 300.);
        sweep(name, c + length * s.direction + 47. * up, c + 44. * s.direction,
              glm::cross(up, s.direction) * .12, 8.);
    };
    view("nord", rail::yards::nord, 6, 216.);
    view("est", rail::yards::est, 6, 193.);
    view("lazare", rail::yards::lazare, 6, 140.);
    timings.close();
    if (total != 672 || !timings)
        throw std::runtime_error("Mesure incomplète");
    d.verify(true);
    std::ofstream report(out + ".txt");
    report << "IKAROS = rails-1\nAPI = vulkan\nRenderer = " << d.renderer << "\nDriver = " << d.driver
           << "\nVideo driver = " << d.video << "\nPresent = offscreen\nFullscreen = 0\nInternal = 2112x1320"
           << "\nViewport = 1920x1200\nTAA = 1\nMSAA = 4\nTraffic = 1\nFrames = " << total << '\n';
    report.close();
    if (!report)
        throw std::runtime_error("Rapport incomplet");
    std::cout << "Rapport • " << out << ".txt\n";
}
} // namespace ik::gpu::long_flight
