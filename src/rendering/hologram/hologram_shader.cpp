#include "hologram_shader.h"

#include "../common/frame_defines.h"

bool HologramShader::init(const std::filesystem::path& shader_directory) {
    define_frame_limits(*this);
    vertex_file((shader_directory / "hologram/hologram.vert").string());
    fragment_file((shader_directory / "hologram/hologram.frag").string());
    compile();
    return is_created();
}

void HologramShader::load_slip(int slip) const {
    load_int(slip_, slip);
}

void HologramShader::load_item(const RenderItem& item) const {
    const BoundingBox& bounds = item.model->bounds();
    load_vector(model_height_, Vec2f {bounds.min()[1], bounds.max()[1]});
}

void HologramShader::get_all_uniform_locations() {
    slip_         = get_uniform_location("u_slip");
    model_height_ = get_uniform_location("u_model_height");
}
