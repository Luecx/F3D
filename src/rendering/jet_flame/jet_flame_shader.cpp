#include "jet_flame_shader.h"

#include "../common/frame_defines.h"

bool JetFlameShader::init(const std::filesystem::path& shader_directory, bool for_reflection) {
    for_reflection_ = for_reflection;
    if (for_reflection) {
        define("REFLECTION", 1);
    }
    define("JET_FLAME_BINDING", JET_FLAME_BINDING);
    define_frame_limits(*this);
    vertex_file((shader_directory / "jet_flame/jet_flame.vert").string());
    fragment_file((shader_directory / "jet_flame/jet_flame.frag").string());
    compile();
    return is_created();
}

void JetFlameShader::load_scene_depth(const TextureData& depth) const {
    load_texture(scene_depth_, depth);
}

void JetFlameShader::get_all_uniform_locations() {
    if (!for_reflection_) {
        scene_depth_ = get_uniform_location("u_scene_depth");
    }
}
