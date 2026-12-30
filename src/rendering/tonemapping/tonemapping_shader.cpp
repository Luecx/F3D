#include "tonemapping_shader.h"

#include "../common/frame_defines.h"

bool TonemappingShader::init(const std::filesystem::path& shader_directory, bool for_view) {
    for_view_ = for_view;
    if (for_view) {
        define("VIEW", 1);
    }
    define_frame_limits(*this);
    vertex_file((shader_directory / "common/fullscreen.vert").string());
    fragment_file((shader_directory / "tonemapping/tonemapping.frag").string());
    compile();
    return is_created();
}

void TonemappingShader::load_images(const TextureData& opaque, const TextureData& accumulation, const TextureData& revealage) const {
    load_texture(opaque_, opaque);
    load_texture(accumulation_, accumulation);
    load_texture(revealage_, revealage);
}

void TonemappingShader::load_bloom(const TextureData* bloom) const {
    load_bool(has_bloom_, bloom != nullptr);
    if (bloom) {
        load_texture(bloom_, *bloom);
    }
}

void TonemappingShader::get_all_uniform_locations() {
    opaque_       = get_uniform_location("u_opaque");
    accumulation_ = get_uniform_location("u_accumulation");
    revealage_    = get_uniform_location("u_revealage");
    if (!for_view_) {
        bloom_     = get_uniform_location("u_bloom");
        has_bloom_ = get_uniform_location("u_has_bloom");
    }
}
