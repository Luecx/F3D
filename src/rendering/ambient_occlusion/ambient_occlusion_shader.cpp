#include "ambient_occlusion_shader.h"

#include "../common/frame_defines.h"

bool AmbientOcclusionShader::init(const std::filesystem::path& shader_directory) {
    define_frame_limits(*this);
    vertex_file((shader_directory / "common/fullscreen.vert").string());
    fragment_file((shader_directory / "ambient_occlusion/ambient_occlusion.frag").string());
    compile();
    return is_created();
}

void AmbientOcclusionShader::load_scene(const TextureData& depth, const TextureData& normal) const {
    load_texture(depth_, depth);
    load_texture(normal_, normal);
}

void AmbientOcclusionShader::get_all_uniform_locations() {
    depth_  = get_uniform_location("u_depth");
    normal_ = get_uniform_location("u_normal");
}
