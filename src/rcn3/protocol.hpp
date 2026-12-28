#pragma once
// DJI RC-N serial input. See docs/after-050/README.md for supported USB identities.
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace ik::rcn3 {
// C5 and the input frames identify a family, never an individual generation.
enum class Model { Auto, N1, N2, N3 };
constexpr std::optional<Model> parseModel(std::string_view value) {
    if (value == "auto")
        return Model::Auto;
    if (value == "n1")
        return Model::N1;
    if (value == "n2")
        return Model::N2;
    if (value == "n3")
        return Model::N3;
    return std::nullopt;
}
Model model();
constexpr const char *modelLabel(Model selected, bool axesOnly = false) {
    switch (selected) {
    case Model::N1:
        return "DJI RC-N1 (USB)";
    case Model::N2:
        return axesOnly ? "DJI RC-N2 (USB, 5 axes)" : "DJI RC-N2 (USB)";
    case Model::N3:
        return "DJI RC-N3 (USB)";
    default:
        return "DJI RC-N (USB)";
    }
}

using Bytes = std::span<const uint8_t>;
inline uint16_t le(Bytes b, size_t i) {
    return b[i] | (uint16_t(b[i + 1]) << 8);
}

// DUML transport checksums, reflected polynomials. Drop corrupt data before reading channels.
inline uint16_t checksum(Bytes bytes, uint16_t seed, uint16_t polynomial) {
    for (auto v : bytes) {
        seed ^= v;
        for (int i = 0; i < 8; i++)
            seed = (seed >> 1) ^ ((seed & 1) ? polynomial : 0);
    }
    return seed;
}
inline uint8_t header(Bytes b) {
    return uint8_t(checksum(b.first(3), 0x77, 0x8c));
}
inline uint16_t crc(Bytes b) {
    return checksum(b, 0x3692, 0x8408);
}
enum class Query : uint8_t { Axes = 1, Simulator = 0x24, Keys = 0x27 };
struct Request {
    std::array<uint8_t, 14> data{};
    Request(Query q, uint16_t seq) {
        const auto n = uint8_t(q == Query::Simulator ? 14 : 13);
        data = {0x55, n, 4, 0, 10, 6, uint8_t(seq), uint8_t(seq >> 8), 0x40, 6, uint8_t(q), 1};
        data[3] = header(data);
        auto sum = crc(Bytes(data).first(n - 2));
        data[n - 2] = uint8_t(sum);
        data[n - 1] = uint8_t(sum >> 8);
    }
    Bytes bytes() const { return Bytes(data).first(data[1]); }
};

// Only the two input reports can reach the game. Preserve partial reports over reads
// and resynchronise from the next marker even when a bad report contains a good one.
class Parser {
    std::array<uint8_t, 58> buffer{};
    size_t count = 0;
    void discard() {
        auto end = buffer.begin() + count;
        auto next = std::find(buffer.begin() + 1, end, 0x55);
        std::move(next, end, buffer.begin());
        count = size_t(end - next);
    }

  public:
    unsigned badCRC = 0;
    std::array<uint8_t, 11> firstAxis{}, firstButtons{};
    template <class F> void feed(Bytes chunk, F receive) {
        for (auto byte : chunk) {
            if (!count && byte != 0x55)
                continue;
            buffer[count++] = byte;
            while (count >= 4) {
                unsigned n = buffer[1];
                if ((n != 38 && n != 58) || buffer[2] != 4 || buffer[3] != header(buffer)) {
                    discard();
                    continue;
                }
                if (count < n)
                    break;
                auto b = Bytes(buffer).first(n);
                auto &first = n == 38 ? firstAxis : firstButtons;
                if (!first[0])
                    std::copy_n(b.begin(), first.size(), first.begin());
                if (le(b, n - 2) != crc(b.first(n - 2))) {
                    ++badCRC;
                    discard();
                    continue;
                }
                // The C5 on this ThinkPad routes sticks through 0x0e but buttons
                // through 0x06. Accept the alternate sender only for 06/01.
                const bool sender = b[4] == 6 || (n == 38 && b[4] == 0x0e);
                if (sender && b[5] == 10 && (b[8] & 0x80) && b[9] == 6 && b[10] == (n == 38 ? 1 : 0x27)) {
                    receive(b);
                    std::move(buffer.begin() + n, buffer.begin() + count, buffer.begin());
                    count -= n;
                    if (count && buffer[0] != 0x55)
                        discard();
                } else
                    discard();
            }
        }
    }
};

struct Input {
    // SDL physical order LX LY RX RY, camera wheel, three-position switch.
    std::array<int16_t, 6> axes{};
    std::array<bool, 4> buttons{};
    static int16_t scale(int raw) { return int16_t(std::clamp(raw - 1024, -660, 660) * 32767 / 660); }
    bool sticks(std::array<uint16_t, 5> raw) {
        // Allow small endpoint overshoot. Never pass a missing channel as full deflection.
        for (auto value : raw)
            if (value < 300 || value > 1750)
                return false;
        axes[0] = scale(raw[3]);
        axes[1] = -scale(raw[2]);
        axes[2] = scale(raw[0]);
        axes[3] = -scale(raw[1]);
        axes[4] = scale(raw[4]);
        return true;
    }
    bool decode(Bytes frame) {
        if (frame.size() == 38)
            return sticks({le(frame, 13), le(frame, 16), le(frame, 19), le(frame, 22), le(frame, 25)});
        if (frame.size() != 58)
            return false;
        auto sw = frame[28], mask = frame[29];
        if (sw != 0 && sw != 0x10 && sw != 0x20)
            return false;
        axes[5] = int16_t((int(sw) / 16 - 1) * 32767);
        // RTH press and long-press codes can overlap (0x81 in the RC-N3 recording).
        buttons = {(mask & 0x60) == 0x60, bool(mask & 4), bool(mask & 0x81), bool(mask & 2)};
        return true;
    }
};
} // namespace ik::rcn3
