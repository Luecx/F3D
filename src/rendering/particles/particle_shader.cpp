#include "particle_shader.h"

#include "../common/frame_defines.h"
#include "particle_defines.h"

bool ParticleShader::init(const std::filesystem::path& shader_directory, bool for_reflection) {
    for_reflection_ = for_reflection;
    if (for_reflection) {
        define("REFLECTION", 1);
    }
    define_frame_limits(*this);
    define_particle_buffers(*this);
    vertex_file((shader_directory / "particles/particles.vert").string());
    fragment_file((shader_directory / "particles/particles.frag").string());
    compile();
    return is_created();
}

void ParticleShader::load_scene_depth(const TextureData& depth) const {
    load_texture(scene_depth_, depth);
}

void ParticleShader::load_oldest_slot(int slot) const {
    load_int(oldest_slot_, slot);
}

void ParticleShader::get_all_uniform_locations() {
    oldest_slot_ = get_uniform_location("u_oldest_slot");
    if (!for_reflection_) {
        scene_depth_ = get_uniform_location("u_scene_depth");
    }
}
