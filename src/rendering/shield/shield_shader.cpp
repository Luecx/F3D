#include "shield_shader.h"

#include "../common/frame_defines.h"

#include <string>

bool ShieldShader::init(const std::filesystem::path& shader_directory, bool for_reflection) {
    for_reflection_ = for_reflection;
    if (for_reflection) {
        define("REFLECTION", 1);
    }
    define("MAX_HITS", static_cast<int>(ShieldHits::MAX_HITS));
    define("LIFETIME", static_cast<int>(ShieldHits::LIFETIME));
    define_frame_limits(*this);
    vertex_file((shader_directory / "shield/shield.vert").string());
    fragment_file((shader_directory / "shield/shield.frag").string());
    compile();
    return is_created();
}

void ShieldShader::load_scene(const TextureData& color, const TextureData& depth) const {
    load_texture(scene_color_, color);
    load_texture(scene_depth_, depth);
}

void ShieldShader::load_item(const RenderItem& item) const {
    int count = 0;
    if (item.shield_hits) {
        for (const ShieldHits::Hit& hit : item.shield_hits->all()) {
            const auto index = static_cast<std::size_t>(count++);
            load_vector(hits_[index], Vec4f {hit.position[0], hit.position[1], hit.position[2], hit.age});
            load_float(hit_strengths_[index], hit.strength);
        }
    }
    load_int(hit_count_, count);
}

void ShieldShader::get_all_uniform_locations() {
    if (!for_reflection_) {
        scene_color_ = get_uniform_location("u_scene_color");
        scene_depth_ = get_uniform_location("u_scene_depth");
    }
    hit_count_ = get_uniform_location("u_hit_count");
    for (std::size_t i = 0; i < ShieldHits::MAX_HITS; ++i) {
        const std::string index = "[" + std::to_string(i) + "]";
        hits_[i]                = get_uniform_location("u_hits" + index);
        hit_strengths_[i]       = get_uniform_location("u_hit_strengths" + index);
    }
}
