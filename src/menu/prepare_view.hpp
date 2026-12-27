#pragma once
#include "prepare.hpp"
#include "canvas.hpp"

namespace ik::menu {
// Compact card, separate from the full-size flight handoff. The photograph
// and wordmark are drawn once. Only the bottom strip is animated.
class PreparationCard {
    static constexpr int width = 740, height = 392;
    Canvas frame;
    bool en;
    size_t strip;
    std::vector<Color> base;

  public:
    PreparationCard(Artwork &art, int scene, bool english, int w = width, int h = height)
        : frame(art, w, h), en(english) {
        auto &c = frame;
        c.scale = std::min(float(w) / width, float(h) / height);
        c.w = w / c.scale;
        c.h = h / c.scale;
        // The three launch photographs have different horizons. Preserve
        // their aspect ratios and reserve a quiet area at the left.
        const auto &pic = art.photo[scene];
        const float zoom = std::max(c.w * .78f / std::max(1, pic.w), 284.f / std::max(1, pic.h));
        for (int y = 0; y < c.px(284); ++y) {
            float v = y / c.scale;
            for (int x = 0; x < w; ++x) {
                float u = x / c.scale;
                float px = (u - c.w) / zoom + pic.w;
                float py = v / zoom;
                float edge = std::clamp((284.f - v) / 118.f, 0.f, 1.f);
                float fade = std::clamp((u - c.w * .22f) / (c.w * .42f), 0.f, 1.f);
                float weight = (fade * fade * (3.f - 2.f * fade)) * edge * edge * (3.f - 2.f * edge);
                c.pixels[y * w + x] = blend(pic.at(px, py), ink, unsigned(256 * weight));
            }
        }
        c.emblem(62, 48);
        c.label("IKAROS", 98, 55, 22, text, Bold, 0, 4.f);
        c.label("The First Flight", 38, 199, 40, text, Light);
        c.box({41, 224, 6, 6}, amber, 1, 3.f);
        const char *names[]{"PARIS", "PERTH", "VAL D’OR"};
        c.label(names[scene], 57, 232, 13, mint, Mono, 0, 2.2f);
        c.makeOpaque();
        strip = size_t(c.px(284)) * w;
        base.assign(c.pixels.begin() + strip, c.pixels.end());
    }

    Canvas &paint(const Preparation &p, uint64_t ticks) {
        auto &c = frame;
        std::copy(base.begin(), base.end(), c.pixels.begin() + strip);
        std::string action;
        int active = 1;
        switch (p.step) {
        case Preparation::Configure:
            action = en ? "Checking configuration" : "Vérification de la configuration";
            active = 0;
            break;
        case Preparation::Build:
            if (p.task==Preparation::Shaders)
                action=en?"Building Vulkan shaders":"Compilation des shaders Vulkan";
            else if(p.task==Preparation::Assets)
                action=en?"Preparing map caches":"Préparation des caches de carte";
            else if (p.total)
                action = en ? "Building the simulator" : "Compilation du simulateur";
            else
                action = en ? "Checking game files" : "Vérification des fichiers du jeu";
            break;
        case Preparation::Retry:
            action = en ? "Preparing OpenGL fallback" : "Passage à OpenGL";
            break;
        case Preparation::Menu:
            action = en ? "Opening launcher" : "Ouverture du lanceur";
            active = 2;
            break;
        }
        const float left = 40, right = c.w - left;
        c.label(action, left, 309, 20, text, Bold, 0, 0, c.w - 278.f);
        if (p.total) {
            std::string counter = std::to_string(p.done) + " / " + std::to_string(p.total);
            counter += en ? " tasks" : (p.total == 1 ? " tâche" : " tâches");
            c.label(counter, right, 308, 14, mint, Mono, 1, 0, 180);
        } else {
            // Animated activity only. No time-based percentage.
            for (int i = 0; i < 3; ++i) {
                float pulse = .63f + .37f * std::cos(.006f * float(ticks % 6283) - i * 1.15f);
                c.box({right - 32 + i * 13, 300, 6, 6}, mint, pulse, 3);
            }
        }
        const float part = (right - left - 12) / 3.f;
        const char *stages[][2]{
            {"Configuration", "Configuration"}, {"Simulateur", "Simulator"}, {"Lanceur", "Launcher"}};
        for (int i = 0; i < 3; ++i) {
            float x = left + i * (part + 6.f);
            c.box({x, 330, part, 5}, 0x2a3c4c, 1, 2);
            if (i < active)
                c.box({x, 330, part, 5}, mint, 1, 2);
            if (i == active && p.total && p.done)
                c.box({x, 330, part * p.done / p.total, 5}, mint, 1, 2);
            if (i == active && !p.total)
                c.box({x, 330, part, 5}, amber, .75f, 2);
            c.label(stages[i][int(en)], x + part * i * .5f, 362, 13, i == active ? text : quiet, Mono,
                    .5f * i);
        }
        for (size_t i = strip; i < c.pixels.size(); ++i)
            c.pixels[i] |= 0xff000000;
        return c;
    }
};
} // namespace ik::menu
