#include "hardware.hpp"
#include "resources.hpp"
#include <stdexcept>
using namespace ik;
int main() {
    auto require = [](bool ok, const char *why) {
        if (!ok)
            throw std::runtime_error(why);
    };
    require(deckIdentity("1", "", "") && deckIdentity("", "Valve", "Jupiter") &&
                deckIdentity("", "Valve", "Galileo") && !deckIdentity("0", "Other", "Jupiter"),
            "Steam Deck LCD / OLED");
    for (auto gpu : {"AMD Custom GPU 0405", "AMD Custom GPU 0932", "RADV VANGOGH"}) {
        auto p = displayPlan(gpu, 1280, 800, false);
        require(p.deck && p.quality == 1 && p.percent == 100 && !p.highCityPercent, "Steam Deck mobile");
    }
    require(displayPlan("", 2560, 1600, true).percent == 50, "Steam Deck sur écran externe");
    auto amd = displayPlan("AMD Radeon 780M Graphics (radeonsi)", 1920, 1200, false);
    require(!amd.deck && amd.quality == 1 && amd.percent == 85 && amd.highCityPercent == 100, "Radeon 780M");
    constexpr auto target = "AMD Radeon 780M Graphics";
    require(benchmarkRendererAllowed("AMD Radeon 780M Graphics (radeonsi, phoenix, LLVM 20)", target) &&
                benchmarkRendererAllowed(target, target) && benchmarkRendererAllowed("AMD Custom GPU 0405"),
            "GPU de benchmark et pilote Mesa");
    require(!benchmarkRendererAllowed("") && !benchmarkRendererAllowed("LLVMpipe (LLVM 20)") &&
                !benchmarkRendererAllowed("AMD Radeon 780M Graphics (llvmpipe)", target) &&
                !benchmarkRendererAllowed("AMD Radeon 760M Graphics (radeonsi)", target) &&
                !benchmarkRendererAllowed("AMD Radeon 780M Graphics Pro", target),
            "Refus des mesures sans GPU conforme");
    for (auto gpu : {"llvmpipe", "SoftPipe", "zink (Mesa Lavapipe)", "AMD Radeon 780M Graphics (LAVAPIPE)"})
        require(softwareRenderer(gpu) && !benchmarkRendererAllowed(gpu) && !radeon780MRenderer(gpu),
                "Rendu logiciel dans une mesure ou un export Radeon");
    require(radeon780MRenderer("AMD Radeon 780M Graphics (radeonsi, phoenix, ACO)") &&
                radeon780MRenderer("AMD Radeon 780M") && !radeon780MRenderer("") &&
                !radeon780MRenderer("AMD Radeon 780M Graphics Pro") && !radeon780MRenderer("AMD Radeon 760M"),
            "Identification du GPU sur les captures 780M");
    require(softwareRenderer("LLVMpipe (LLVM 15.0.6)") && softwareRenderer("Google SwiftShader") &&
                !softwareRenderer("AMD Radeon 780M Graphics (radeonsi, LLVM 15.0.6)"),
            "Filtrage anisotrope réservé au GPU");
    auto soft = displayPlan("llvmpipe (LLVM)", 1920, 1080, false);
    require(soft.quality == 0 && soft.percent == 52 && !soft.highCityPercent, "Mesa logiciel");
    auto other = displayPlan("", 3840, 2160, false);
    require(other.quality == 1 && other.percent == 50 && !other.highCityPercent, "GPU inconnu");
    auto manual = displayPlan("llvmpipe", 3840, 2160, true, 2, 125);
    require(manual.quality == 2 && manual.percent == 125 && !manual.highCityPercent, "Priorité manuelle");
    unsetenv("IKAROS_RESOURCES");
    require(resource("assets/test") == "assets/test", "Compilation locale");
    setenv("IKAROS_RESOURCES", "/test/jeu installé", 1);
    require(resource("assets/test") == "/test/jeu installé/assets/test" && resource("/tmp/test") == "/tmp/test",
            "Ressources installées");
}
