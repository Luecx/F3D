#include "pbr_shader.h"

void PbrShader::load_item(const RenderItem& item) const {
    load_bool(has_reflection_, item.reflection_map != nullptr);
    if (item.reflection_map) {
        load_texture(reflection_, item.reflection_map->texture());
    }
}

void PbrShader::get_all_uniform_locations() {
    has_reflection_ = get_uniform_location("u_has_reflection");
    reflection_     = get_uniform_location("u_reflection");
}
