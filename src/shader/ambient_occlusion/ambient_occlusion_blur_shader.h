#pragma once

#include "../../gldata/shader_program.h"
#include "../../gldata/texture_data.h"

#include <filesystem>

/** @brief Removes the noise of the ambient occlusion and keeps the edges. */
class AmbientOcclusionBlurShader : public ShaderProgram {
    public:
    bool init(const std::filesystem::path& shader_directory);

    void load_visibility(const TextureData& texture) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    int texture_ {-1};
};
