// Offline, CPU-only BC7 encoder. The executable and encoder never ship in the game.
#include "gpu/facades.hpp"
#include "third_party/bc7enc/bc7enc.h"
#include <iostream>
#include <thread>

namespace f = ik::gpu::facades;
using Bytes = std::vector<uint8_t>;

// Match the centre sampling of a Vulkan linear blit. In particular 3x3 -> 1x1
// samples the middle pixel, not the average of nine. surveyedWall uses this
// final texel to expose the entire photograph even at close range.
static Bytes reduce(const uint8_t *input, unsigned w) {
    if (w == 3)
        return Bytes(input + 12, input + 15);
    constexpr unsigned step = 2;
    unsigned out = w / 2;
    Bytes result(3 * out * out);
    for (unsigned y = 0; y < out; ++y)
        for (unsigned x = 0; x < out; ++x) {
            unsigned sums[3]{};
            for (unsigned j = 0; j < step; ++j)
                for (unsigned i = 0; i < step; ++i) {
                    auto p = input + 3 * ((step * y + j) * w + step * x + i);
                    for (unsigned k = 0; k < 3; ++k)
                        sums[k] += p[k];
                }
            for (unsigned k = 0; k < 3; ++k)
                result[3 * (y * out + x) + k] = uint8_t((sums[k] + step * step / 2) / (step * step));
        }
    return result;
}

static void encode(Bytes rgb, uint8_t *dest) {
    bc7enc_compress_block_params opt{};
    bc7enc_compress_block_params_init(&opt);
    bc7enc_compress_block_params_init_linear_weights(&opt);
    for (unsigned level = 0; level < f::levels; ++level) {
        const auto w = f::pixels(level), n = f::blocks(level);
        for (unsigned y = 0; y < n; ++y)
            for (unsigned x = 0; x < n; ++x) {
                uint8_t rgba[64];
                for (unsigned i = 0; i < 16; ++i) {
                    unsigned py = std::min(w - 1, 4 * y + i / 4), px = std::min(w - 1, 4 * x + i % 4);
                    std::copy_n(rgb.data() + 3 * (py * w + px), 3, rgba + 4 * i);
                    rgba[4 * i + 3] = 255;
                }
                bc7enc_compress_block(dest + f::offset(level) + 16 * (y * n + x), rgba, &opt);
            }
        if (w > 1)
            rgb = reduce(rgb.data(), w);
    }
}

int main(int argc, char **argv) try {
    if (argc != 2)
        return 2;
    ik::FacadeArchive src;
    if (src.count != f::layers)
        throw std::runtime_error("Nombre de façades inattendu");
    auto signature = f::sourceCRC();
    bc7enc_compress_block_init();
    Bytes result(f::size);
    {
        std::array<std::jthread, 4> workers;
        for (unsigned layer = 0; layer < f::layers; ++layer) {
            src.read();
            auto &job = workers[layer % workers.size()];
            if (job.joinable())
                job.join();
            job = std::jthread(encode, std::move(src.rgb), result.data() + layer * f::stride);
        }
    }
    if (src.file.peek() != EOF || signature != f::sourceCRC())
        throw std::runtime_error("Archive de façades modifiée");
    auto h = f::header(signature, f::checksum(result));
    auto temp = std::string(argv[1]) + ".tmp";
    std::ofstream out(temp, std::ios::binary);
    out.write(reinterpret_cast<const char *>(h.data()), sizeof h);
    out.write(reinterpret_cast<const char *>(result.data()), result.size());
    out.close();
    if (!out)
        throw std::runtime_error("Écriture BC7 impossible");
    std::filesystem::rename(temp, argv[1]);
    std::cout << f::layers << " façades • " << f::levels << " niveaux • " << f::size << " octets BC7\n";
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
