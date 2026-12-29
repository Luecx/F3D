#pragma once

#include "../../gldata/shader_program.h"
#include "../../gldata/texture_data.h"

#include <filesystem>

/** @brief Smooths edges in the finished image. */
class AntialiasingShader : public ShaderProgram {
    public:
    bool init(const std::filesystem::path& shader_directory);

    void load_image(const TextureData& texture) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    int texture_ {-1};
};
