#pragma once

#include <cstddef>
#include <cstdint>

class FloatComponent;

/** @brief Mirrors `FloatComponent` in material_components.glsl (std430). */
struct GpuFloatComponent {
    std::uint64_t texture {0};    ///< Bindless handle, 0 means that the constant is used.
    float         value {0.0f};
    std::uint32_t inverted {0};

    GpuFloatComponent() = default;
    explicit GpuFloatComponent(const FloatComponent& component);
};

static_assert(sizeof(GpuFloatComponent) == 16);
static_assert(offsetof(GpuFloatComponent, value) == 8);
static_assert(offsetof(GpuFloatComponent, inverted) == 12);
