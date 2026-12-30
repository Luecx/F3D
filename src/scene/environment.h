#pragma once

#include "../math/mat.h"

/**
 * @brief Everything around the scene: sky, light from all sides, fog and the brightness of the final image.
 *
 * The first directional light is the sun of the sky. Colors are linear and may be brighter than 1.
 */
struct Environment {
    bool  sky_visible {false};    ///< Without a sky the background color of the RendererMaster is shown.
    Vec3f zenith_color {0.15f, 0.35f, 0.8f};
    Vec3f horizon_color {0.7f, 0.8f, 0.9f};    ///< Also the color of the fog.
    float cloud_cover {0.4f};                  ///< 0 is a clear sky, 1 is overcast.

    Vec3f ambient_sky {0.03f, 0.03f, 0.03f};       ///< Light on surfaces that face up.
    Vec3f ambient_ground {0.03f, 0.03f, 0.03f};    ///< Light on surfaces that face down.

    float fog_density {0.0f};     ///< Part of the light that is lost per unit of length at height 0.
    float fog_falloff {0.05f};    ///< How fast the fog gets thinner with the height.
    float light_shafts {0.0f};    ///< Strength of the sunlight in the fog. Needs fog and a light with shadows.

    float ambient_occlusion {0.0f};           ///< Darkens the light from all sides in corners. 0 turns it off, 1 is realistic.
    float ambient_occlusion_radius {1.0f};    ///< Up to this distance objects darken each other.

    float bloom {0.0f};              ///< How strongly bright parts of the image glow into their surroundings. 0 turns it off.
    float bloom_threshold {1.0f};    ///< Only what is brighter than this after the exposure glows.

    float exposure {1.0f};
};
