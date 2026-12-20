#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <string>
#include <string_view>

namespace ik {
struct DisplayPlan {
    bool deck;
    int quality, percent, highCityPercent;
    const char *reason;
};

inline bool deckIdentity(std::string_view steam, std::string_view vendor, std::string_view model) {
    return steam == "1" || (vendor == "Valve" && (model == "Jupiter" || model == "Galileo"));
}

inline bool onSteamDeck() {
    auto read = [](const char *name) {
        std::ifstream input(std::string("/sys/class/dmi/id/") + name);
        std::string result;
        std::getline(input, result);
        return result;
    };
    auto *steam = std::getenv("SteamDeck");
    return deckIdentity(steam ? steam : "", read("sys_vendor"), read("product_name"));
}

inline bool softwareRenderer(std::string_view gpu) {
    for (std::string_view id :
         {"llvmpipe", "softpipe", "lavapipe", "swrast", "software rasterizer", "swiftshader"})
        if (std::search(gpu.begin(), gpu.end(), id.begin(), id.end(),
                        [](unsigned char ch, char lower) { return std::tolower(ch) == lower; }) != gpu.end())
            return true;
    return false;
}

// Mesa appends driver and kernel details to the model. A local pin should
// survive driver updates without matching a different model by prefix.
inline bool benchmarkRendererAllowed(std::string_view renderer, std::string_view expected = {}) {
    if (renderer.empty() || softwareRenderer(renderer))
        return false;
    return expected.empty() || renderer == expected || renderer.substr(0, renderer.find(" (")) == expected;
}
inline bool radeon780MRenderer(std::string_view renderer) {
    return benchmarkRendererAllowed(renderer, "AMD Radeon 780M Graphics") ||
           benchmarkRendererAllowed(renderer, "AMD Radeon 780M");
}

// Keep the UI native. Bound the initial 3D pixel count on high-DPI displays.
// Explicit profile switches always take precedence over this starting point.
inline DisplayPlan displayPlan(std::string gpu, int w, int h, bool deck, int quality = -1, int scale = 0) {
    std::transform(gpu.begin(), gpu.end(), gpu.begin(), [](unsigned char ch) { return std::tolower(ch); });
    auto has = [&](std::string_view id) { return gpu.find(id) != std::string::npos; };
    deck = deck || has("vangogh") || has("custom gpu 0405") || has("custom gpu 0932");
    if (quality >= 0)
        return {deck, quality, scale ? scale : (quality == 0 ? 67 : quality == 1 ? 85 : 100), 0, "manuel"};
    auto capped = [pixels = double(std::max(1, w)) * std::max(1, h)](int base, int budget) {
        return std::clamp(int(100. * std::sqrt(budget / pixels)), 50, base);
    };
    if (softwareRenderer(gpu))
        return {deck, 0, capped(67, 960 * 600), 0, "rendu logiciel"};
    if (deck)
        return {true, 1, capped(100, 1280 * 800), 0, "Steam Deck"};
    if (has("radeon 780m") || has("radeon 880m") || has("radeon 890m") || has("radeon rx") ||
        has("geforce rtx") || has("intel arc") || has("intel(r) arc"))
        return {false, 1, capped(85, 1920 * 1200), capped(100, 1920 * 1200), "villes détaillées"};
    return {false, 1, capped(85, 1600 * 900), 0, "équilibré"};
}
} // namespace ik
