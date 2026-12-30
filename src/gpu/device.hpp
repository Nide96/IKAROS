#pragma once
#include "perth.hpp"
#include "gpu/fragment_layout.hpp"
#include <SDL3/SDL.h>
#include <limits>
#include <string_view>

namespace ik::gpu {
// std140, identical layout for the city, sky, precipitation and traffic.
// vp maps the flight camera to reversed [1,0] depth. Sun depth stays [0,1].
struct alignas(16) Scene {
    M vp;
    glm::vec4 eyeTime, sunLight, options;
    M sunVP;
    glm::vec4 tiles;
    glm::vec4 effects; // dynamic city, shadow filter range (m), temporal filter, Christmas at blue hour
};
static_assert(sizeof(Scene) == 208 && offsetof(Scene, sunVP) == 112);
struct LightMaps {
    SDL_GPUTextureSamplerBinding detail, bounce, moving, localLight;
};

template <class T> inline T requireGPU(T result, const char *op) {
    if (!result)
        throw std::runtime_error(std::string(op) + " • " + SDL_GetError());
    return result;
}

// Only the startup workload asks for timings. Count actual driver calls,
// including any pipeline created lazily on the first flight frames.
struct PipelineStats {
    bool enabled = false;
    unsigned calls = 0;
    Uint64 ns = 0;
    auto create(auto function, SDL_GPUDevice *dev, const auto *info) {
        if (!enabled)
            return function(dev, info);
        const auto start = SDL_GetTicksNS();
        auto *result = function(dev, info);
        ns += SDL_GetTicksNS() - start;
        ++calls;
        return result;
    }
};
inline thread_local PipelineStats pipelineStats;
inline auto *createGraphicsPipeline(SDL_GPUDevice *dev, const SDL_GPUGraphicsPipelineCreateInfo *info) {
    return pipelineStats.create(SDL_CreateGPUGraphicsPipeline, dev, info);
}

inline std::vector<Uint32> spirv(const char *name) {
    std::string file(name);
    auto path = std::filesystem::path(SDL_GetBasePath()) / "gpu" / (file + ".spv");
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    auto size = in.tellg();
    if (!in || size < 20 || size > 16 * 1024 * 1024 || size % 4)
        throw std::runtime_error("Shader SPIR-V absent ou invalide • " + path.string());
    std::vector<Uint32> code(size_t(size) / 4);
    in.seekg(0);
    if (!in.read(reinterpret_cast<char *>(code.data()), size) || code.front() != 0x07230203u)
        throw std::runtime_error("SPIR-V illisible • " + path.string());
    return code;
}

inline SDL_GPUComputePipeline *compute(SDL_GPUDevice *dev, const char *name, int read, int write,
                                       int uniforms, int threads) {
    const auto code = spirv(name);
    SDL_GPUComputePipelineCreateInfo info{};
    info.code_size = code.size() * sizeof(Uint32);
    info.code = reinterpret_cast<const Uint8 *>(code.data());
    info.entrypoint = "main";
    info.format = SDL_GPU_SHADERFORMAT_SPIRV;
    info.num_readonly_storage_buffers = read;
    info.num_readwrite_storage_buffers = write;
    info.num_uniform_buffers = uniforms;
    info.threadcount_x = threads;
    info.threadcount_y = info.threadcount_z = 1;
    return requireGPU(pipelineStats.create(SDL_CreateGPUComputePipeline, dev, &info), name);
}

inline SDL_GPUShader *shader(SDL_GPUDevice *dev, const char *name, int samplers = 0, int uniforms = 1,
                             int buffers = 0) {
    const auto code = spirv(name);
    SDL_GPUShaderCreateInfo info{};
    info.code_size = code.size() * 4;
    info.code = reinterpret_cast<const Uint8 *>(code.data());
    info.entrypoint = "main";
    info.format = SDL_GPU_SHADERFORMAT_SPIRV;
    info.stage =
        std::string_view(name).ends_with(".vert") ? SDL_GPU_SHADERSTAGE_VERTEX : SDL_GPU_SHADERSTAGE_FRAGMENT;
    info.num_samplers = samplers;
    info.num_storage_buffers = buffers;
    info.num_uniform_buffers = uniforms;
    if (info.stage == SDL_GPU_SHADERSTAGE_FRAGMENT && !fragmentLayout(code, samplers, uniforms, buffers))
        throw std::runtime_error(std::string("SPIR-V • incompatible fragment layout • ") + name);
    return requireGPU(SDL_CreateGPUShader(dev, &info), name);
}

struct Transfer {
    SDL_GPUDevice *dev;
    SDL_GPUTransferBuffer *buffer;
    Transfer(SDL_GPUDevice *device, size_t bytes, SDL_GPUTransferBufferUsage usage) : dev(device) {
        if (!bytes || bytes > std::numeric_limits<Uint32>::max())
            throw std::length_error("Taille de transfert GPU");
        SDL_GPUTransferBufferCreateInfo info{};
        info.usage = usage;
        info.size = Uint32(bytes);
        buffer = requireGPU(SDL_CreateGPUTransferBuffer(dev, &info), "Transfert GPU");
    }
    Transfer(SDL_GPUDevice *device, size_t bytes, const void *src = nullptr)
        : Transfer(device, bytes, src ? SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD : SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD) {
        if (src) {
            void *ptr = SDL_MapGPUTransferBuffer(dev, buffer, false);
            if (!ptr)
                throw std::runtime_error(SDL_GetError());
            std::memcpy(ptr, src, bytes);
            SDL_UnmapGPUTransferBuffer(dev, buffer);
        }
    }
    Transfer(const Transfer &) = delete;
    Transfer &operator=(const Transfer &) = delete;
    ~Transfer() { SDL_ReleaseGPUTransferBuffer(dev, buffer); }
};

inline SDL_GPUBuffer *uploadFrom(SDL_GPUDevice *dev, SDL_GPUCopyPass *copy, SDL_GPUTransferBuffer *buffer,
                                Uint32 offset, Uint32 bytes, SDL_GPUBufferUsageFlags usage) {
    SDL_GPUBufferCreateInfo info{usage, bytes, 0};
    auto *out = requireGPU(SDL_CreateGPUBuffer(dev, &info), "Création du tampon GPU");
    SDL_GPUTransferBufferLocation source{buffer, offset};
    SDL_GPUBufferRegion dest{out, 0, bytes};
    SDL_UploadToGPUBuffer(copy, &source, &dest, false);
    return out;
}

inline SDL_GPUBuffer *upload(SDL_GPUDevice *dev, SDL_GPUCopyPass *copy, const void *data, size_t bytes,
                             SDL_GPUBufferUsageFlags usage = SDL_GPU_BUFFERUSAGE_VERTEX) {
    Transfer tmp(dev, bytes, data);
    return uploadFrom(dev, copy, tmp.buffer, 0, Uint32(bytes), usage);
}
} // namespace ik::gpu
