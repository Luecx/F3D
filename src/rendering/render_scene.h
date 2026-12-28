#pragma once

#include "../lighting/directional_light.h"
#include "../lighting/point_light.h"
#include "../lighting/spot_light.h"
#include "render_item.h"

#include <cstdint>
#include <vector>

/** @brief Everything the renderers need for one frame. */
struct RenderScene {
    std::vector<RenderItem>        items;
    std::vector<DirectionalLight*> directional_lights;
    std::vector<SpotLight*>        spot_lights;
    std::vector<PointLight*>       point_lights;
    std::uint64_t                  materials_revision {0};    ///< Changes with every change of a material.
};
