#pragma once

#include "scene_shader.h"

/** @brief Base class of the shaders for PBR materials. Their surfaces can mirror a cube map and burn. */
class PbrShader : public SceneShader {
    public:
    /// Loads how far the item burns and what it mirrors. Without a map it shows a simple gradient.
    void load_item(const RenderItem& item) const override;

    protected:
    void get_all_uniform_locations() override;

    private:
    int has_reflection_ {-1};
    int reflection_ {-1};
    int burning_ {-1};
};
