#include "shadow_shader.h"

bool ShadowShader::init(const std::filesystem::path& shader_directory, bool cut_out) {
    if (cut_out) {
        define("CUT_OUT", 1);
    }
    vertex_file((shader_directory / "shadow/shadow_depth.vert").string());
    fragment_file((shader_directory / "shadow/shadow_depth.frag").string());
    compile();
    return is_created();
}

void ShadowShader::load_view_projection(const Mat4f& view_projection) const {
    load_matrix(view_projection_, view_projection);
}

void ShadowShader::load_projected_light() const {
    load_bool(is_point_light_, false);
}

void ShadowShader::load_point_light(const Vec3f& position, float radius) const {
    load_bool(is_point_light_, true);
    load_vector(light_position_, position);
    load_float(light_radius_, radius);
}

void ShadowShader::get_all_uniform_locations() {
    view_projection_ = get_uniform_location("u_view_projection");
    is_point_light_  = get_uniform_location("u_is_point_light");
    light_position_  = get_uniform_location("u_light_position");
    light_radius_    = get_uniform_location("u_light_radius");
}
