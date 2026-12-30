#include "bloom_blur_shader.h"

bool BloomBlurShader::init(const std::filesystem::path& shader_directory) {
    vertex_file((shader_directory / "common/fullscreen.vert").string());
    fragment_file((shader_directory / "bloom/bloom_blur.frag").string());
    compile();
    return is_created();
}

void BloomBlurShader::load_image(const TextureData& image, bool enlarge) const {
    load_texture(image_, image);
    load_bool(enlarge_, enlarge);
}

void BloomBlurShader::get_all_uniform_locations() {
    image_   = get_uniform_location("u_image");
    enlarge_ = get_uniform_location("u_enlarge");
}
