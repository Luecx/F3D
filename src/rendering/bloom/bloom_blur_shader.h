#pragma once

#include "../../gldata/shader_program.h"
#include "../../gldata/texture_data.h"

#include <filesystem>

/** @brief Blurs an image while it is drawn with half or twice its size. */
class BloomBlurShader : public ShaderProgram {
    public:
    bool init(const std::filesystem::path& shader_directory);

    /// @param enlarge Whether the target is larger than the image.
    void load_image(const TextureData& image, bool enlarge) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    int image_ {-1};
    int enlarge_ {-1};
};
