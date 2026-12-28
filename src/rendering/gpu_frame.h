#pragma once

#include "../core/config.h"
#include "../lighting/gpu_directional_light.h"
#include "../lighting/gpu_point_light.h"
#include "../lighting/gpu_spot_light.h"
#include "../math/mat.h"
#include "gpu_environment.h"

#include <cstddef>
#include <cstdint>

/** @brief Mirrors `Frame` in frame.glsl (std430, row_major). */
struct GpuFrame {
    Mat4f               view_projection;
    Mat4f               inverse_view_projection;
    Vec3f               camera_position;
    std::int32_t        directional_light_count {0};
    std::int32_t        spot_light_count {0};
    std::int32_t        point_light_count {0};
    float               time {0.0f};
    std::uint32_t       wireframe {0};
    std::uint64_t       ambient_occlusion {0};    ///< Handle of the image, 0 without ambient occlusion.
    float               padding[2] {};
    GpuEnvironment      environment;
    GpuDirectionalLight directional_lights[config::MAX_DIRECTIONAL_LIGHTS];
    GpuSpotLight        spot_lights[config::MAX_SPOT_LIGHTS];
    GpuPointLight       point_lights[config::MAX_POINT_LIGHTS];
};

static_assert(offsetof(GpuFrame, camera_position) == 128);
static_assert(offsetof(GpuFrame, spot_light_count) == 144);
static_assert(offsetof(GpuFrame, wireframe) == 156);
static_assert(offsetof(GpuFrame, ambient_occlusion) == 160);
static_assert(offsetof(GpuFrame, environment) == 176);
static_assert(offsetof(GpuFrame, directional_lights) == 256);
static_assert(offsetof(GpuFrame, spot_lights) == 256 + 112 * config::MAX_DIRECTIONAL_LIGHTS);
static_assert(offsetof(GpuFrame, point_lights) == offsetof(GpuFrame, spot_lights) + 144 * config::MAX_SPOT_LIGHTS);
static_assert(sizeof(GpuFrame) == offsetof(GpuFrame, point_lights) + 48 * config::MAX_POINT_LIGHTS);
