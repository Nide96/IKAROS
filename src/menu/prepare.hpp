#pragma once
#include <charconv>
#include <string_view>
#include <system_error>

namespace ik::menu {
// No timer drives the gauge. Configuration and launcher initialisation
// have no meaningful percentage. Only Ninja knows its build step count.
struct Preparation {
    enum Step { Configure, Build, Retry, Menu } step = Configure;
    unsigned done = 0, total = 0;
    enum Task { General, Shaders, Assets, Simulator } task = General;
    bool receive(std::string_view line) {
        if (step == Menu)
            return false;
        if (line == "menu" || line == "retry" || (step == Configure && line == "build")) {
            step = line == "menu" ? Menu : line == "retry" ? Retry : Build;
            done = total = 0;
            return true;
        }
        if (step == Build && (line == "shaders" || line == "assets" || line == "simulator")) {
            task = line == "shaders" ? Shaders : line == "assets" ? Assets : Simulator;
            return true;
        }
        if (step == Configure || line.empty())
            return false;
        const auto *end = line.data() + line.size();
        unsigned n = 0, m = 0;
        auto a = std::from_chars(line.data(), end, n);
        if (a.ec != std::errc{} || a.ptr == end || *a.ptr != '/')
            return false;
        auto b = std::from_chars(a.ptr + 1, end, m);
        if (b.ec != std::errc{} || b.ptr != end || !m || n > m || (n == done && m == total))
            return false;
        done = n;
        total = m;
        return true;
    }
};
} // namespace ik::menu
