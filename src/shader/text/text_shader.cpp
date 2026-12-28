#include "text_shader.h"

#include "font_atlas.h"

bool TextShader::init(const std::filesystem::path& shader_directory) {
    vertex_file((shader_directory / "text/text.vert").string());
    fragment_file((shader_directory / "text/text.frag").string());
    define("GLYPH_BINDING", GLYPH_BINDING);
    define("FONT_COLUMNS", FontAtlas::COLUMNS);
    define("FONT_ROWS", FontAtlas::ROWS);
    define("FONT_WIDTH", FontAtlas::WIDTH);
    define("FONT_HEIGHT", FontAtlas::HEIGHT);
    define("FONT_SPREAD", FontAtlas::SPREAD);
    compile();
    return is_created();
}

void TextShader::load_font(const TextureData& font) const {
    load_texture(font_, font);
}

void TextShader::load_window_size(int width, int height) const {
    load_vector(window_size_, Vec2f {static_cast<float>(width), static_cast<float>(height)});
}

void TextShader::get_all_uniform_locations() {
    font_        = get_uniform_location("u_font");
    window_size_ = get_uniform_location("u_window_size");
}
