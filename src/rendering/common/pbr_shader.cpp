#include "pbr_shader.h"

void PbrShader::load_reflection(const ReflectionMap* map) const {
    load_bool(has_reflection_, map != nullptr);
    if (map) {
        load_texture(reflection_, map->texture());
    }
}

void PbrShader::get_all_uniform_locations() {
    has_reflection_ = get_uniform_location("u_has_reflection");
    reflection_     = get_uniform_location("u_reflection");
}
