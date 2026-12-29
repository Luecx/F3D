#pragma once

#include "../../gldata/texture_data.h"
#include "../common/scene_shader.h"

/** @brief Draws water. Needs a copy of the scene to mirror it and to show the ground. */
class WaterShader : public SceneShader {
    public:
    /// @param for_reflection Leaves out what the water itself mirrors of the scene, it only shows the sky.
    bool init(const std::filesystem::path& shader_directory, bool for_reflection = false) {
        if (for_reflection) {
            define("REFLECTION", 1);
        }
        return SceneShader::init(shader_directory, "water/water.frag");
    }

    void load_scene(const TextureData& color, const TextureData& depth) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    int scene_color_ {-1};
    int scene_depth_ {-1};
};
