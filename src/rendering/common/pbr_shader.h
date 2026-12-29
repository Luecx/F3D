#pragma once

#include "../../lighting/reflection_map.h"
#include "scene_shader.h"

/** @brief Base class of the shaders for PBR materials. Their surfaces can mirror a cube map. */
class PbrShader : public SceneShader {
    public:
    /// @param map What the next draw calls mirror. Without one they show a simple gradient.
    void load_reflection(const ReflectionMap* map) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    int has_reflection_ {-1};
    int reflection_ {-1};
};
