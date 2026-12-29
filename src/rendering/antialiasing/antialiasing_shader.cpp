#include "antialiasing_shader.h"

bool AntialiasingShader::init(const std::filesystem::path& shader_directory) {
    vertex_file((shader_directory / "common/fullscreen.vert").string());
    fragment_file((shader_directory / "antialiasing/antialiasing.frag").string());
    compile();
    return is_created();
}

void AntialiasingShader::load_image(const TextureData& texture) const {
    load_texture(texture_, texture);
}

void AntialiasingShader::get_all_uniform_locations() {
    texture_ = get_uniform_location("u_image");
}
