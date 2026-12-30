#pragma once

#include "../lighting/directional_light.h"
#include "../lighting/point_light.h"
#include "../lighting/spot_light.h"
#include "../particles/flame.h"
#include "../particles/jet_flame.h"
#include "../particles/particle_emitter.h"
#include "render_item.h"
#include "render_view.h"

#include <cstdint>
#include <vector>

/** @brief Everything the renderers need for one frame. */
struct RenderScene {
    std::vector<RenderItem>        items;
    std::vector<RenderView>        views;
    std::vector<DirectionalLight*> directional_lights;
    std::vector<SpotLight*>        spot_lights;
    std::vector<PointLight*>       point_lights;
    std::vector<ParticleEmitter*>  particle_emitters;
    std::vector<JetFlame*>         jet_flames;
    std::vector<Flame>             flames;    ///< Of fires and burning objects.
    std::uint64_t                  materials_revision {0};    ///< Changes with every change of a material.

    /// Chooses the models that are visible from a camera at this position and sorts the flames for it. Every image needs it before it is drawn.
    void set_viewer(const Vec3f& position);
};
