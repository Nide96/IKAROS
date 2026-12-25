// No 3D context. Test lazy opening, a damaged stream and a complete
// single-shot playback with the same JPEG decoder used by the launcher.
#include "menu/site_preview.hpp"
#include <chrono>
#include <iostream>
#include <sstream>
#include <cstdlib>
using namespace ik;
using menu::SitePreview;
namespace fs = std::filesystem;
static void check(bool result, const char *label) {
    if (!result)
        throw std::runtime_error(label);
}

int main() try {
    const auto at =
        fs::temp_directory_path() /
        ("ikaros-preview-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    check(fs::create_directory(at), "preview directory");
    struct Cleanup {
        fs::path dir;
        ~Cleanup() {
            std::error_code ec;
            fs::remove_all(dir, ec);
        }
    } cleanup{at};
    check(!setenv("IKAROS_RESOURCES", at.c_str(), 1), "resource override");
    clip::Key paris{0, 6}, perth{1, 1}, lake{2, 1};
    fs::create_directories(paris.path().parent_path());
    SitePreview p;
    check(p.delay(0) < 0 && p.select(paris, 3) && p.delay(3) == 180 && !p.update(182), "debounce");
    check(p.select(perth, 175) && p.delay(183) == 172 && !p.update(183), "cancel old selection");
    check(!p.update(355) && p.state == SitePreview::Missing && p.delay(355) < 0, "no movie");
    check(!p.select(perth, 390) && !p.update(500) && p.shown == 0, "no retries in idle loop");
    {
        std::ofstream out(perth.path(), std::ios::binary);
        lake.start(out);
    }
    {
        std::ofstream out(lake.path(), std::ios::binary);
        lake.start(out);
        out << "XXXX";
    }
    for (auto k : {lake, perth}) {
        p.select(k, 0);
        check(!p.update(180) && !p.shown && p.state == SitePreview::Missing, "bad index or length");
    }
    auto compressor = tjInitCompress();
    check(bool(compressor), "compressor");
    {
        std::ofstream out(paris.path(), std::ios::binary);
        paris.start(out);
        std::vector<uint8_t> rgb(clip::width * clip::height * 3);
        for (unsigned n = 0; n < clip::frames; ++n) {
            std::fill(rgb.begin(), rgb.end(), n * 4);
            unsigned char *data = nullptr;
            unsigned long bytes = 0;
            check(!tjCompress2(compressor, rgb.data(), clip::width, 0, clip::height, TJPF_RGB, &data, &bytes,
                               TJSAMP_420, 83, TJFLAG_FASTDCT),
                  "jpeg");
            check(clip::write(out, data, bytes), "write frame");
            tjFree(data);
        }
    }
    tjDestroy(compressor);
    p.select(paris, 100);
    check(p.update(280) && p.shown == 1 && p.pixels.size() == 4 * clip::width * clip::height, "first frame");
    p.toggle(300);
    check(!p.update(10000) && p.shown == 1 && p.delay(10000) < 0, "paused");
    p.toggle(10000);
    check(!p.update(10049), "resume deadline");
    for (unsigned n = 1; n < clip::frames; ++n)
        check(p.update(10000 + 50 * n) && p.shown == n + 1 && std::abs(int(p.pixels[0]) - int(4 * n)) <= 2,
              "bad movie frame");
    check(p.state == SitePreview::Ended && p.delay(15000) < 0 && !p.update(15000), "idle after one playback");
    p.toggle(15000);
    check(p.update(15000) && p.shown == 1, "replay");
    p.select({}, 15010);
    check(p.state == SitePreview::Idle && !p.shown && p.delay(16000) < 0, "closing the map");
    fs::resize_file(paris.path(), fs::file_size(paris.path()) - 3);
    p.select(paris, 0);
    for (unsigned i = 0; i < clip::frames; ++i)
        p.update(180 + 50 * i);
    check(p.state == SitePreview::Missing && !p.shown && p.delay(10000) < 0, "truncated stream");
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
