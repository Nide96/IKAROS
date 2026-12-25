#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace ik::gpu {
// SDL's fragment layout is fixed: set 2 contains the samplers followed
// by storage buffers, set 3 the uniform buffers. spirv-val validates the
// module in isolation and allows aliases which SDL cannot bind here.
// Check glslc's global decorations before the driver sees a stale module.
inline bool fragmentLayout(std::span<const uint32_t> code, unsigned samplers, unsigned uniforms,
                           unsigned buffers) {
    constexpr uint32_t unset = ~0u;
    struct Slot {
        uint32_t id = 0, group = unset, binding = unset;
        bool declared = false;
    };
    std::array<Slot, 32> slots{};
    if (code.size() < 5 || code[0] != 0x07230203u || uint64_t(samplers) + buffers + uniforms > slots.size())
        return false;
    unsigned count = 0;
    uint32_t used = 0;
    constexpr unsigned decorate = 71, variable = 59, function = 54, binding = 33, descriptorSet = 34;
    for (std::size_t i = 5; i < code.size();) {
        const auto length = code[i] >> 16, op = code[i] & 0xffffu;
        if (!length || length > code.size() - i)
            return false;
        if (op == function)
            break;
        if (op == decorate && length == 4 && (code[i + 2] == binding || code[i + 2] == descriptorSet)) {
            unsigned k = 0;
            while (k < count && slots[k].id != code[i + 1])
                ++k;
            if (k == slots.size())
                return false;
            if (k == count)
                slots[count++].id = code[i + 1];
            auto &field = code[i + 2] == binding ? slots[k].binding : slots[k].group;
            if (field != unset)
                return false;
            field = code[i + 3];
        } else if (op == variable && length >= 4) {
            for (unsigned k = 0; k < count; ++k) {
                auto &s = slots[k];
                if (s.id != code[i + 2])
                    continue;
                unsigned index = s.binding;
                if (s.group == 2 && index < samplers + buffers) {
                    // UniformConstant or StorageBuffer in SPIR-V 1.3.
                    if (code[i + 3] != (index < samplers ? 0u : 12u))
                        return false;
                } else if (s.group == 3 && index < uniforms && code[i + 3] == 2u) {
                    index += samplers + buffers;
                } else
                    return false;
                if (used & (1u << index))
                    return false;
                used |= 1u << index;
                s.declared = true;
            }
        }
        i += length;
    }
    for (unsigned k = 0; k < count; ++k)
        if (!slots[k].declared)
            return false;
    return count == samplers + buffers + uniforms;
}
} // namespace ik::gpu
