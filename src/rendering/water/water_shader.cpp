#include "water_shader.h"

void WaterShader::load_scene(const TextureData& color, const TextureData& depth) const {
    load_texture(scene_color_, color);
    load_texture(scene_depth_, depth);
}

void WaterShader::get_all_uniform_locations() {
    scene_color_ = get_uniform_location("u_scene_color");
    scene_depth_ = get_uniform_location("u_scene_depth");
}
