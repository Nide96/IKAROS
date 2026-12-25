#pragma once
#include "site_clip.hpp"
#include <fstream>
#include <turbojpeg.h>

namespace ik::menu {
// Only the focused site is open. Decode one frame at a time, and stop
// waking the SDL loop on the final image, when paused, or on missing data.
struct SitePreview {
    enum State { Idle, Pending, Playing, Paused, Ended, Missing };
    State state = Idle;
    clip::Key key;
    uint64_t due = 0;
    unsigned shown = 0;
    std::vector<uint8_t> pixels;
    SitePreview() = default;
    SitePreview(const SitePreview &) = delete;
    ~SitePreview() {
        if (decoder)
            tjDestroy(decoder);
    }
    bool select(clip::Key k, uint64_t now) {
        if (k == key)
            return false;
        file = {};
        key = k;
        shown = 0;
        state = key.valid() ? Pending : Idle;
        due = now + 180;
        return true;
    }
    void toggle(uint64_t now) {
        if (state == Playing)
            state = Paused;
        else if (state == Paused) {
            state = Playing;
            due = now + 1000 / clip::hz;
        } else if (state == Ended || state == Pending) {
            shown = 0;
            state = Pending;
            due = now;
        }
    }
    int delay(uint64_t now) const {
        if (state != Playing && state != Pending)
            return -1;
        return due > now ? int(due - now) : 0;
    }
    bool unavailable() {
        file = {};
        shown = 0;
        state = Missing;
        return false;
    }
    bool update(uint64_t now) {
        if (delay(now) != 0)
            return false;
        if (state == Pending) {
            file = std::ifstream(key.path(), std::ios::binary);
            if (!key.check(file))
                return unavailable();
            if (!decoder)
                decoder = tjInitDecompress();
            if (!decoder)
                return unavailable();
            state = Playing;
        }
        int width = 0, height = 0, sub = 0, space = 0;
        if (!clip::read(file, jpeg) ||
            tjDecompressHeader3(decoder, jpeg.data(), jpeg.size(), &width, &height, &sub, &space) ||
            width != int(clip::width) || height != int(clip::height) || sub != TJSAMP_420 ||
            space != TJCS_YCbCr)
            return unavailable();
        pixels.resize(clip::width * clip::height * 4);
        if (tjDecompress2(decoder, jpeg.data(), jpeg.size(), pixels.data(), width, 0, height, TJPF_BGRA,
                          TJFLAG_FASTDCT | TJFLAG_STOPONWARNING))
            return unavailable();
        if (++shown == clip::frames) {
            if (file.peek() != std::char_traits<char>::eof())
                return unavailable();
            file = {};
            state = Ended;
        }
        due = now + 1000 / clip::hz;
        return true;
    }

  private:
    tjhandle decoder = nullptr;
    std::ifstream file;
    std::vector<uint8_t> jpeg;
};
} // namespace ik::menu
