#pragma once

#include "../math/mat.h"
#include "../particles/jet_flame.h"

#include <cstddef>

/** @brief Mirrors `JetFlame` in jet_flame.glsl (std430). */
struct GpuJetFlame {
    Vec3f position;
    float length {0.0f};
    Vec3f direction;
    float radius {0.0f};
    Vec3f core_color;    ///< With the intensity.
    float shock_distance {0.0f};
    Vec3f edge_color;    ///< With the intensity.
    float padding {0.0f};

    GpuJetFlame() = default;
    explicit GpuJetFlame(const JetFlame& flame)
        : position(flame.position())
        , length(flame.length)
        , direction(flame.world_direction())
        , radius(flame.radius)
        , core_color(flame.core_color * flame.intensity)
        , shock_distance(flame.shock_distance)
        , edge_color(flame.edge_color * flame.intensity) {}
};

static_assert(sizeof(GpuJetFlame) == 64);
static_assert(offsetof(GpuJetFlame, direction) == 16);
static_assert(offsetof(GpuJetFlame, core_color) == 32);
static_assert(offsetof(GpuJetFlame, edge_color) == 48);
