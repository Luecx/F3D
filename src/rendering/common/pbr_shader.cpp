#include "pbr_shader.h"

void PbrShader::load_item(const RenderItem& item) const {
    const Vec3f start = item.burning ? item.burning->start_in_meters() : Vec3f {0.0f, 0.0f, 0.0f};
    load_vector(burning_, Vec4f {start[0], start[1], start[2], item.burning ? item.burning->reach() : 0.0f});
    load_bool(has_reflection_, item.reflection_map != nullptr);
    if (item.reflection_map) {
        load_texture(reflection_, item.reflection_map->texture());
    }
}

void PbrShader::get_all_uniform_locations() {
    has_reflection_ = get_uniform_location("u_has_reflection");
    burning_        = get_uniform_location("u_burning");
    reflection_     = get_uniform_location("u_reflection");
}
