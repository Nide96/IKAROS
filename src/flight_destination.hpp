#pragma once
#include "navigation_favorites.hpp"
#include <SDL3/SDL.h>
#include <numeric>

namespace ik::nav {
// The highlighted target is a preview until the pilot confirms it.
// Only explicitly editing a favorite may touch the user's saved list.
struct FlightDestination {
    bool expanded = false, returning = false, editing = false, favoriteOnly = false;
    bool favoriteError = false;
    int destination = -1;
    Favorites favorites;
    std::string query;
    std::vector<int> results;
    static constexpr int pageSize = 7;
    int cursor = 0;
    double stamp = -1;
    double nearX = 0., nearZ = 0.;

    int selected() const { return size_t(cursor) < results.size() ? results[cursor] : -1; }
    void endEdit() {
        editing = favoriteOnly = false;
        query.clear();
        results.clear();
        cursor = 0;
        stamp = -1;
    }
    void closeMap() {
        endEdit();
        expanded = false;
    }
    void openMap() {
        endEdit();
        expanded = true;
        favoriteError = !favorites.load();
    }
    void suggest() {
        cursor = 0;
        stamp = -1;
        if (!query.empty()) {
            results = search(query, places().size());
            if (favoriteOnly)
                std::erase_if(results, [&](int id) { return !favorites.contains(id); });
        } else if (favoriteOnly) {
            results = favorites.ids;
        } else {
            // Keep the current destination at the top for one-press bookmarking.
            // Every other target remains available using only the D-pad.
            const auto &atlas = places();
            results.resize(atlas.size());
            std::iota(results.begin(), results.end(), 0);
            auto distance = [&](int id) {
                if (id == destination)
                    return -1.;
                const auto &p = atlas[id];
                const double x = p.x - nearX, z = p.z - nearZ;
                return x * x + z * z;
            };
            std::sort(results.begin(), results.end(), [&](int a, int b) {
                const double da = distance(a), db = distance(b);
                return da == db ? a < b : da < db;
            });
        }
    }
    void input(std::string_view text) {
        if (!editing)
            return;
        const auto before = query.size();
        // Keep complete UTF-8 code points when pasting or composing accents.
        for (size_t i = 0; i < text.size();) {
            size_t end = i + 1;
            while (end < text.size() && (text[end] & 0xc0) == 0x80)
                ++end;
            if (query.size() + end - i > 96)
                break;
            if (static_cast<unsigned char>(text[i]) >= 32)
                query.append(text.substr(i, end - i));
            i = end;
        }
        if (before != query.size())
            suggest();
    }
    bool key(SDL_Keycode k) {
        if (!expanded)
            return false;
        if (!editing) {
            if (k == SDLK_N) {
                editing = true;
                suggest();
            } else if (k == SDLK_F2 && !returning && destination >= 0) {
                favoriteError = !favorites.toggle(destination);
            } else
                return false;
            return true;
        }
        const int n = int(results.size());
        switch (k) {
        case SDLK_ESCAPE:
            endEdit();
            break;
        case SDLK_DELETE:
            destination = -1;
            returning = false;
            endEdit();
            break;
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
            if (selected() >= 0) {
                destination = selected();
                returning = false;
                endEdit();
            }
            break;
        case SDLK_TAB:
            favoriteOnly = !favoriteOnly;
            query.clear();
            suggest();
            break;
        case SDLK_BACKSPACE:
            if (!query.empty()) {
                auto i = query.size() - 1;
                while (i && (query[i] & 0xc0) == 0x80)
                    --i;
                query.resize(i);
                suggest();
            }
            break;
        case SDLK_F2:
            if (selected() >= 0) {
                favoriteError = !favorites.toggle(selected());
                if (favoriteOnly && !favoriteError) {
                    const int old = cursor;
                    suggest();
                    cursor = std::min(old, std::max(0, int(results.size()) - 1));
                }
            }
            break;
        case SDLK_UP:
        case SDLK_DOWN:
        case SDLK_LEFT:
        case SDLK_RIGHT:
            if (n) {
                if (k == SDLK_UP || k == SDLK_DOWN)
                    cursor = (cursor + n + (k == SDLK_UP ? -1 : 1)) % n;
                else {
                    const int pages = (n + pageSize - 1) / pageSize;
                    const int page = (cursor / pageSize + pages + (k == SDLK_LEFT ? -1 : 1)) % pages;
                    cursor = std::min(n - 1, page * pageSize + cursor % pageSize);
                }
                stamp = -1;
            }
            break;
        default:
            break;
        }
        // While typing, m and p are ordinary letters, never flight commands.
        return true;
    }
};
} // namespace ik::nav
