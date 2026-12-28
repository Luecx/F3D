#pragma once

#include "../../gldata/shader_program.h"
#include "../../gldata/texture_data.h"

#include <filesystem>

/** @brief Mixes the opaque and the transparent image and converts the result for the screen. */
class OITCompositeShader : public ShaderProgram {
    public:
    bool init(const std::filesystem::path& shader_directory);

    void load_images(const TextureData& opaque, const TextureData& accumulation, const TextureData& revealage) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    int opaque_ {-1};
    int accumulation_ {-1};
    int revealage_ {-1};
};
