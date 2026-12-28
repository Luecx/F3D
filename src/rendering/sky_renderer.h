#pragma once

#include "../gldata/vao_data.h"
#include "../shader/sky/sky_shader.h"

#include <filesystem>

/** @brief Fills everything that no model covers with the sky. */
class SkyRenderer {
    public:
    bool init(const std::filesystem::path& shader_directory);
    void render();

    private:
    SkyShader shader_;
    VAOData   fullscreen_vao_;
};
