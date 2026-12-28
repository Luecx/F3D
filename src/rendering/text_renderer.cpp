#include "text_renderer.h"

#include "../gldata/gl_state.h"
#include "../logging/logging.h"
#include "../resources/image_buffer.h"
#include "../shader/text/font_atlas.h"

#include <cstddef>
#include <exception>
#include <string>

namespace {

/// Reads the character at @p index and moves behind it. Characters that the font does not have become a question mark.
std::uint32_t next_character(const std::string& text, std::size_t& index) {
    const auto first = static_cast<unsigned char>(text[index++]);
    if (first < 0x80) {
        return first;
    }
    const int     following = first >= 0xF0 ? 3 : first >= 0xE0 ? 2 : first >= 0xC0 ? 1 : 0;
    std::uint32_t code      = first & (0x3Fu >> following);
    int           read      = 0;
    for (; read < following && index < text.size() && (static_cast<unsigned char>(text[index]) & 0xC0) == 0x80; ++read) {
        code = (code << 6) | (static_cast<unsigned char>(text[index++]) & 0x3Fu);
    }
    const bool available = code >= 160 && code < FontAtlas::FIRST_CHARACTER + FontAtlas::CHARACTERS;
    return following > 0 && read == following && available ? code : '?';
}

}    // namespace

bool TextRenderer::init(const std::filesystem::path& shader_directory, const std::filesystem::path& font_file) {
    try {
        const ImageBuffer image(font_file.string());
        const int         width  = FontAtlas::COLUMNS * (FontAtlas::WIDTH + 2 * FontAtlas::SPREAD);
        const int         height = FontAtlas::ROWS * (FontAtlas::HEIGHT + 2 * FontAtlas::SPREAD);
        if (image.width() != width || image.height() != height || image.channels() != 1) {
            logging::log(logging::RENDER, logging::ERROR, "The font " + font_file.string() + " does not match font_atlas.h");
            return false;
        }
        TextureSpecification specification;
        specification.width           = width;
        specification.height          = height;
        specification.internal_format = GL_R8;
        specification.data_format     = GL_RED;
        specification.wrap            = GL_CLAMP_TO_EDGE;
        specification.max_anisotropy  = 1.0f;
        font_                         = std::make_unique<TextureData>(specification, image.pixels());
    } catch (const std::exception& error) {
        logging::log(logging::RENDER, logging::ERROR, std::string("Failed to load the font: ") + error.what());
        return false;
    }
    return shader_.init(shader_directory);
}

void TextRenderer::add(const Text& text) {
    if (text.background[3] > 0.0f) {
        add_glyphs(text, text.background, true);    // first, because the edges of characters overlap their neighbours
    }
    add_glyphs(text, text.color, false);
}

void TextRenderer::add_glyphs(const Text& text, const Vec4f& color, bool filled) {
    const float advance  = text.size * FontAtlas::WIDTH / FontAtlas::HEIGHT;
    Vec2f       position = text.position;
    for (std::size_t i = 0; i < text.content.size();) {
        const std::uint32_t character = next_character(text.content, i);
        if (character == '\n') {
            position = Vec2f {text.position[0], position[1] + text.size};
            continue;
        }
        if (filled) {
            glyphs_.push_back({color, position, text.size, 0});
        } else if (character > FontAtlas::FIRST_CHARACTER) {
            glyphs_.push_back({color, position, text.size, character - FontAtlas::FIRST_CHARACTER});
        }
        position[0] += advance;
    }
}

void TextRenderer::render(int width, int height) {
    if (glyphs_.empty()) {
        return;
    }
    GLState::set_viewport(width, height);
    GLState::set_depth_test(false);
    GLState::set_face_culling(false);
    GLState::enable_alpha_blending();

    buffer_.set_data(glyphs_, GL_DYNAMIC_DRAW);
    buffer_.bind(TextShader::GLYPH_BINDING);
    shader_.start();
    shader_.load_font(*font_);
    shader_.load_window_size(width, height);
    vao_.draw_quads(static_cast<int>(glyphs_.size()));
    shader_.stop();

    GLState::disable_blending();
    glyphs_.clear();
}
