#include "light_shafts_apply_shader.h"

bool LightShaftsApplyShader::init(const std::filesystem::path& shader_directory) {
    vertex_file((shader_directory / "common/fullscreen.vert").string());
    fragment_file((shader_directory / "light_shafts/light_shafts_apply.frag").string());
    compile();
    return is_created();
}

void LightShaftsApplyShader::load_light_shafts(const TextureData& texture) const {
    load_texture(texture_, texture);
}

void LightShaftsApplyShader::get_all_uniform_locations() {
    texture_ = get_uniform_location("u_light_shafts");
}
