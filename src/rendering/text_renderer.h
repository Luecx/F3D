#pragma once

#include "../gldata/ssbo_data.h"
#include "../gldata/texture_data.h"
#include "../gldata/vao_data.h"
#include "../shader/text/text_shader.h"
#include "gpu_glyph.h"
#include "text.h"

#include <filesystem>
#include <memory>
#include <vector>

/** @brief Draws text over the finished image. Everything that is added until render() is one draw call. */
class TextRenderer {
    public:
    /// Logs the reason and returns false if the shader or the font cannot be loaded.
    bool init(const std::filesystem::path& shader_directory, const std::filesystem::path& font_file);

    void add(const Text& text);

    /// Draws the added texts into the current framebuffer and forgets them.
    void render(int width, int height);

    void clear() {
        glyphs_.clear();
    }

    private:
    /// Adds one glyph per character. With @p filled as areas, otherwise without the invisible spaces.
    void                         add_glyphs(const Text& text, const Vec4f& color, bool filled);

    TextShader                   shader_;
    VAOData                      vao_;
    SSBOData                     buffer_;
    std::unique_ptr<TextureData> font_;
    std::vector<GpuGlyph>        glyphs_;
};
