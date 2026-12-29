#pragma once

#include "../../gldata/shader_program.h"

#include <filesystem>

/** @brief Writes the distance to a light into its shadow map. */
class ShadowShader : public ShaderProgram {
    public:
    /// @param cut_out Whether to draw foliage, whose shape is in the texture of its material.
    bool init(const std::filesystem::path& shader_directory, bool cut_out = false);

    void load_view_projection(const Mat4f& view_projection) const;

    /// Directional and spot lights store the projected depth.
    void load_projected_light() const;

    /// Point lights store the distance divided by the radius, because it has to match across all six faces.
    void load_point_light(const Vec3f& position, float radius) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    int view_projection_ {-1};
    int is_point_light_ {-1};
    int light_position_ {-1};
    int light_radius_ {-1};
};
