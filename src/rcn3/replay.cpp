// Optional CPU check with the unmodified upstream captures. No device I/O.
#include "protocol.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace ik::rcn3;
static void check(bool valid, const char *why) {
    if (!valid)
        throw std::runtime_error(why);
}

int main(int argc, char **argv) try {
    check(argc == 2, "Dossier des CSV RC-N3 requis");
    std::filesystem::path source = argv[1];
    std::ifstream axes(source / "rc-n3-axis-isolation-90s.csv");
    std::ifstream keys(source / "rc-n3-buttons-labelled.csv");
    std::string line;
    Input input;
    double seconds = 0;
    int rows = 0, frames = 0;
    std::array<int, 5> low{}, high{};
    std::array<int, 4> count{};
    check(bool(std::getline(axes, line)) && line.starts_with("t,off13,off16,off19,off22,off25"), "CSV axes");
    while (std::getline(axes, line)) {
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream row(line);
        std::array<uint16_t, 5> raw{};
        row >> seconds;
        for (auto &channel : raw)
            row >> channel;
        check(row && input.sticks(raw), "Axes hors plage");
        for (int i = 0; i < 5; i++) {
            int v = input.axes[i];
            low[i] += v == -32767;
            high[i] += v == 32767;
        }
        ++rows;
    }
    for (int i = 0; i < 5; i++)
        check(low[i] && high[i], "Course non couverte");
    std::cout << rows << " échantillons, " << seconds << " s, cinq axes aux deux butées\n";
    check(bool(std::getline(keys, line)) && line.starts_with("t,hex"), "CSV boutons");
    Parser parser;
    int decoded = 0;
    while (std::getline(keys, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        auto pos = line.find(',');
        check(pos != line.npos && line.size() - pos == 117, "Taille de trame");
        std::array<uint8_t, 58> bytes;
        for (auto &v : bytes) {
            v = uint8_t(std::stoul(line.substr(pos + 1, 2), nullptr, 16));
            pos += 2;
        }
        parser.feed(bytes, [&](Bytes b) {
            check(input.decode(b), "Trame rejetée");
            for (int i = 0; i < 4; i++)
                count[i] += input.buttons[i];
            ++decoded;
        });
        ++frames;
    }
    std::cout << decoded << " / " << frames << " trames DUML boutons • états actifs";
    for (auto n : count) {
        std::cout << " " << n;
        check(n > 0, "Bouton absent");
    }
    std::cout << '\n';
    check(rows == 20627 && frames == 29277 && decoded == frames, "Capture incomplète ou modifiée");
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
