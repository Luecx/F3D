#pragma once

#include <cstddef>
#include <cstdint>

class ColorComponent;

/** @brief Mirrors `ColorComponent` in material_components.glsl (std430). */
struct GpuColorComponent {
    float         color[3] {};
    std::uint32_t padding0 {0};
    std::uint64_t texture {0};    ///< Bindless handle, 0 means that the constant is used.
    std::uint64_t padding1 {0};

    GpuColorComponent() = default;
    explicit GpuColorComponent(const ColorComponent& component);
};

static_assert(sizeof(GpuColorComponent) == 32);
static_assert(offsetof(GpuColorComponent, texture) == 16);
