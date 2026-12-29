#include "unlit_shader.h"

void UnlitShader::load_item(const RenderItem& item) const {
    const ViewImages* images = item.view ? item.view->images() : nullptr;
    load_bool(has_view_, images != nullptr);
    if (images) {
        load_texture(view_, images->finished());
    }
}

void UnlitShader::get_all_uniform_locations() {
    has_view_ = get_uniform_location("u_has_view");
    view_     = get_uniform_location("u_view");
}
