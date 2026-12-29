#include "ambient_occlusion_blur_shader.h"

bool AmbientOcclusionBlurShader::init(const std::filesystem::path& shader_directory) {
    vertex_file((shader_directory / "common/fullscreen.vert").string());
    fragment_file((shader_directory / "ambient_occlusion/ambient_occlusion_blur.frag").string());
    compile();
    return is_created();
}

void AmbientOcclusionBlurShader::load_visibility(const TextureData& texture) const {
    load_texture(texture_, texture);
}

void AmbientOcclusionBlurShader::get_all_uniform_locations() {
    texture_ = get_uniform_location("u_visibility");
}
