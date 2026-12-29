#include "light_shafts_shader.h"

#include "../common/frame_defines.h"

bool LightShaftsShader::init(const std::filesystem::path& shader_directory) {
    define_frame_limits(*this);
    vertex_file((shader_directory / "common/fullscreen.vert").string());
    fragment_file((shader_directory / "light_shafts/light_shafts.frag").string());
    compile();
    return is_created();
}

void LightShaftsShader::load_depth(const TextureData& texture) const {
    load_texture(texture_, texture);
}

void LightShaftsShader::get_all_uniform_locations() {
    texture_ = get_uniform_location("u_depth");
}
