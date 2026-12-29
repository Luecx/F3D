#pragma once

#include "../../gldata/shader_program.h"
#include "../../gldata/texture_data.h"

#include <filesystem>

/** @brief Mixes the opaque and the transparent image and converts the result for the screen. */
class TonemappingShader : public ShaderProgram {
    public:
    /// @param for_view Keeps linear colors, because the image appears inside of another one that is converted later.
    bool init(const std::filesystem::path& shader_directory, bool for_view = false);

    void load_images(const TextureData& opaque, const TextureData& accumulation, const TextureData& revealage) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    int opaque_ {-1};
    int accumulation_ {-1};
    int revealage_ {-1};
};
