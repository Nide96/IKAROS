// CPU-only. No renderer or user profile is opened.
#include "menu/prepare_view.hpp"
#include "menu/prepare_pipe.hpp"
#include <iostream>

using namespace ik::menu;
static void check(bool valid) {
    if (!valid)
        throw std::runtime_error("Préparation du lanceur");
}

int main() {
    Preparation p;
    check(p.step == Preparation::Configure && !p.receive("3/9"));
    check(p.receive("build") && p.step == Preparation::Build && !p.total);
    for (auto line : {"0/0", "7/6", "-1/4", "1/2b", "8/9/10", "0/", "1", "1/4294967296", ""})
        check(!p.receive(line) && !p.total);
    check(p.receive("4/20") && p.done == 4 && p.total == 20 && !p.receive("4/20"));
    check(p.receive("20/20") && p.step == Preparation::Build);
    check(p.receive("retry") && p.step == Preparation::Retry && !p.total && !p.done);
    check(p.receive("1/6") && p.total == 6);
    check(p.receive("menu") && !p.total && !p.receive("retry") && !p.receive("1/3"));

    for (int scene = 0; scene < 3; ++scene) {
        Artwork art(scene);
        for (bool english : {true, false}) {
            PreparationCard card(art, scene, english);
            Preparation sample;
            check(!art.photo[scene].rgb.empty());
            sample.receive("build");
            sample.receive("3/9");
            const auto part = card.paint(sample, 80).pixels;
            check(card.paint(sample, 4900).pixels == part); // time cannot advance a build
            sample.receive("7/9");
            check(card.paint(sample, 4900).pixels != part);
        }
    }

    int fds[2];
    check(pipe(fds) == 0);
    int end = fcntl(fds[1], F_DUPFD, 10);
    check(end >= 10);
    close(fds[1]);
    std::string tag = std::to_string(getpid()) + ":" + std::to_string(end);
    check(setenv("IKAROS_PREPARATION_PIPE", tag.c_str(), 1) == 0);
    finishPreparation();
    char c;
    check(!getenv("IKAROS_PREPARATION_PIPE") && read(fds[0], &c, 1) == 0);
    close(fds[0]);
    std::cout << "3 cartes, 2 langues, compilation, reprise OpenGL et fin du chargement\n";
}
