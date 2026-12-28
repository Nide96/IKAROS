#pragma once
#include "bridge.hpp"
#include <filesystem>
#include <functional>
#include <stop_token>
#include <vector>

namespace ik::rcn3 {
struct Port {
    std::filesystem::path device, usb;
    std::string number;
};
std::vector<Port> discover(const std::filesystem::path &root = "/sys/class/tty");
bool ambiguous(std::span<const Port> ports);
struct Stats {
    unsigned sent = 0, received = 0, axes = 0, keys = 0, unmatched = 0, invalid = 0, badCRC = 0;
    std::string firstAxis, firstButtons;
    std::string summary() const;
};
// Nonblocking, already configured serial fd. Also used by the PTY test.
void session(int fd, uint64_t generation, std::stop_token stop,
             const std::function<void(const Report &)> &publish, Stats &stats, Model selected = Model::N3);
} // namespace ik::rcn3
