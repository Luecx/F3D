#pragma once

#include "../../gldata/shader_program.h"
#include "../../gldata/texture_data.h"

#include <filesystem>

/** @brief Draws characters from a font image that stores distances. */
class TextShader : public ShaderProgram {
    public:
    static constexpr GLuint GLYPH_BINDING = 8;

    bool                    init(const std::filesystem::path& shader_directory);

    void                    load_font(const TextureData& font) const;
    void                    load_window_size(int width, int height) const;

    protected:
    void get_all_uniform_locations() override;

    private:
    int font_ {-1};
    int window_size_ {-1};
};
