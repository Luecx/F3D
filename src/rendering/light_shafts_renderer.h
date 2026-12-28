#pragma once

#include "../gldata/fbo_data.h"
#include "../gldata/vao_data.h"
#include "../shader/light_shafts/light_shafts_apply_shader.h"
#include "../shader/light_shafts/light_shafts_shader.h"

#include <filesystem>
#include <memory>

/** @brief Adds the sunlight that shines through the fog between the shadows. Works with half the resolution. */
class LightShaftsRenderer {
    public:
    bool init(const std::filesystem::path& shader_directory);

    /// @param target The image with all opaque parts. Needs a depth attachment.
    void render(const FBOData& target);

    private:
    bool                     resize(int width, int height);

    LightShaftsShader        shader_;
    LightShaftsApplyShader   apply_shader_;
    VAOData                  fullscreen_vao_;
    std::unique_ptr<FBOData> image_;
    int                      width_ {0};
    int                      height_ {0};
};
