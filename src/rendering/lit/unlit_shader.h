#pragma once

#include "../common/scene_shader.h"

/** @brief Draws unlit materials and the images of views. */
class UnlitShader : public SceneShader {
    public:
    bool init(const std::filesystem::path& shader_directory) {
        return SceneShader::init(shader_directory, "lit/unlit.frag");
    }

    /// Loads the image that the item shows instead of its material, if it has one.
    void load_item(const RenderItem& item) const override;

    protected:
    void get_all_uniform_locations() override;

    private:
    int has_view_ {-1};
    int view_ {-1};
};
