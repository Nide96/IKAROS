#include "menu/control.hpp"
#include "menu/startup.hpp"
#include "rcn3/bridge.hpp"
#include <iostream>

using namespace ik;
using namespace ik::rcn3;

static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

static void launch(const char *binary, const char *expected) {
    for (bool show : {false, true}) {
        menu::StartupChannel channel;
        const char *args[]{binary, expected, show ? "progress" : "direct", nullptr};
        SDL_Process *child = channel.spawn(args, show);
        check(child != nullptr, "child process");
        int status = -1;
        bool waited = SDL_WaitProcess(child, true, &status);
        SDL_DestroyProcess(child);
        check(waited && status == 0, "child received wrong profile or progress mode");
        startup::Stage stage = startup::Stage::Launch;
        check(channel.enabled == show && (!show || (channel.update(stage) && stage == startup::Stage::Ready)),
              "progress channel");
    }
}

int main(int argc, char **argv) try {
    if (argc == 3) {
        const std::string choice = argv[1];
        if (startup::active() != (std::string_view(argv[2]) == "progress"))
            return 2;
        startup::signal(startup::Stage::Ready);
        if (choice == "off")
            return Bridge::requested() || SDL_getenv("IKAROS_RC_N3") || SDL_getenv("IKAROS_RC_NX");
        return !Bridge::requested() || model() != parseModel(choice);
    }
    // Start from a real inherited setting. Disabling via SDL must win even
    // when libc would otherwise pass this legacy variable to the renderer.
    unsetenv("IKAROS_RC_NX");
    setenv("IKAROS_RC_N3", "1", 1);
    check(SDL_Init(0), "SDL");
    {
        Bridge radio(Bridge::requested());
        launch(argv[0], "n3");
        radio.enable(false);
        check(!Bridge::requested() && radio.state() == State::Disabled, "disable");
        launch(argv[0], "off");
    }
    Bridge radio(false);
    radio.enable(true);
    check(Bridge::requested() && radio.state() == State::Searching, "enable");
    launch(argv[0], "auto");
    for (auto *mode : {"n1", "n2", "n3"}) {
        check(radio.select(*parseModel(mode)), "selection");
        launch(argv[0], mode);
    }
    radio.enable(false);
    launch(argv[0], "off");
    SDL_Quit();
    std::cout << "DJI • inherited, off, auto, N1/N2/N3 with and without progress OK\n";
} catch (const std::exception &error) {
    std::cerr << error.what() << " • " << SDL_GetError() << '\n';
    SDL_Quit();
    return 1;
}
