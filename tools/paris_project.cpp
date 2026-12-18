// Bake an orthographic wall texture from the rays of a surveyed spherical camera.
// Along-wall coordinates, perpendicular distance and elevations are in metres.
// No dependency on GIS libraries or an OpenGL context at runtime.
#include <turbojpeg.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <vector>

using Byte = unsigned char;
using namespace std::numbers;

struct Panorama {
    int w{}, h{};
    std::vector<Byte> rgb;
    explicit Panorama(const char *file) {
        std::ifstream in(file, std::ios::binary | std::ios::ate);
        auto length = in.tellg();
        if (length <= 0 || length > (64 << 20))
            throw std::runtime_error("Missing or invalid panorama");
        std::vector<Byte> jpeg(length);
        in.seekg(0);
        in.read(reinterpret_cast<char *>(jpeg.data()), length);
        tjhandle reader = tjInitDecompress();
        int sub;
        if (!reader || tjDecompressHeader2(reader, jpeg.data(), jpeg.size(), &w, &h, &sub) || w != 12288 ||
            h != 6144)
            throw std::runtime_error("Expected a 12288 x 6144 equirectangular panorama");
        rgb.resize(3 * w * h);
        if (tjDecompress2(reader, jpeg.data(), jpeg.size(), rgb.data(), w, 0, h, TJPF_RGB,
                          TJFLAG_ACCURATEDCT))
            throw std::runtime_error("Cannot decode panorama");
        tjDestroy(reader);
    }
    void sample(float u, float v, Byte *pixel) const {
        float x = (u - std::floor(u)) * w - .5f;
        float y = std::clamp(v * h - .5f, 0.f, float(h - 2));
        int left = int(std::floor(x)), row = int(y);
        float dx = x - left, dy = y - row;
        const Byte *a = rgb.data() + 3 * (row * w + (left + w) % w);
        const Byte *b = rgb.data() + 3 * (row * w + (left + 1) % w);
        for (int i = 0; i < 3; i++)
            pixel[i] = Byte(std::lerp(std::lerp(float(a[i]), float(b[i]), dx),
                                      std::lerp(float(a[i + 3 * w]), float(b[i + 3 * w]), dx), dy) +
                            .5f);
    }
};
int main(int argc, char **argv) try {
    if (argc != 11)
        throw std::runtime_error("input output resolution left right distance bottom top yaw pitch");
    int side = std::stoi(argv[3]);
    float left = std::stof(argv[4]), right = std::stof(argv[5]), distance = std::stof(argv[6]),
          bottom = std::stof(argv[7]), top = std::stof(argv[8]), yaw = std::stof(argv[9]) / 360.f,
          pitch = std::stof(argv[10]) * pi_v<float> / 180.f;
    if (side < 32 || side > 4096 || distance < 1 || right <= left || top <= bottom)
        throw std::runtime_error("Invalid projection plane");
    Panorama pano(argv[1]);
    std::vector<Byte> texels(side * side * 3);
    for (int col = 0; col < side; col++) {
        float x = std::lerp(left, right, (col + .5f) / side);
        float u = .5f + yaw + std::atan2(x, distance) / (2 * pi_v<float>);
        float range = std::hypot(distance, x);
        for (int row = 0; row < side; row++) {
            float y = std::lerp(top, bottom, (row + .5f) / side);
            float v = .5f - (std::atan2(y, range) + pitch) / pi_v<float>;
            pano.sample(u, v, &texels[3 * (row * side + col)]);
        }
    }
    tjhandle writer = tjInitCompress();
    Byte *data = nullptr;
    unsigned long bytes = 0;
    if (!writer || tjCompress2(writer, texels.data(), side, 0, side, TJPF_RGB, &data, &bytes, TJSAMP_444, 94,
                               TJFLAG_ACCURATEDCT))
        throw std::runtime_error("Cannot encode wall texture");
    std::ofstream out(argv[2], std::ios::binary);
    out.write(reinterpret_cast<char *>(data), bytes);
    out.close();
    tjFree(data);
    tjDestroy(writer);
    return out.fail();
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
