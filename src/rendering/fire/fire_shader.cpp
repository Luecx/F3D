#include "fire_shader.h"

#include "../common/frame_defines.h"

bool FireShader::init(const std::filesystem::path& shader_directory, bool for_reflection) {
    for_reflection_ = for_reflection;
    if (for_reflection) {
        define("REFLECTION", 1);
    }
    define("FIRE_BINDING", FIRE_BINDING);
    define_frame_limits(*this);
    vertex_file((shader_directory / "fire/fire.vert").string());
    fragment_file((shader_directory / "fire/fire.frag").string());
    compile();
    return is_created();
}

void FireShader::load_scene_depth(const TextureData& depth) const {
    load_texture(scene_depth_, depth);
}

void FireShader::get_all_uniform_locations() {
    if (!for_reflection_) {
        scene_depth_ = get_uniform_location("u_scene_depth");
    }
}
