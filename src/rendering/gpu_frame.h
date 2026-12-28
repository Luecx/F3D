#pragma once

#include "../core/config.h"
#include "../lighting/gpu_directional_light.h"
#include "../lighting/gpu_point_light.h"
#include "../lighting/gpu_spot_light.h"
#include "../math/mat.h"

#include <cstddef>
#include <cstdint>

/** @brief Mirrors `Frame` in frame.glsl (std430, row_major). */
struct GpuFrame {
    Mat4f               view_projection;
    Vec3f               camera_position;
    std::int32_t        directional_light_count {0};
    std::int32_t        spot_light_count {0};
    std::int32_t        point_light_count {0};
    std::int32_t        padding[2] {};
    GpuDirectionalLight directional_lights[config::MAX_DIRECTIONAL_LIGHTS];
    GpuSpotLight        spot_lights[config::MAX_SPOT_LIGHTS];
    GpuPointLight       point_lights[config::MAX_POINT_LIGHTS];
};

static_assert(offsetof(GpuFrame, camera_position) == 64);
static_assert(offsetof(GpuFrame, spot_light_count) == 80);
static_assert(offsetof(GpuFrame, directional_lights) == 96);
static_assert(offsetof(GpuFrame, spot_lights) == 96 + 112 * config::MAX_DIRECTIONAL_LIGHTS);
static_assert(offsetof(GpuFrame, point_lights) == offsetof(GpuFrame, spot_lights) + 144 * config::MAX_SPOT_LIGHTS);
static_assert(sizeof(GpuFrame) == offsetof(GpuFrame, point_lights) + 48 * config::MAX_POINT_LIGHTS);
