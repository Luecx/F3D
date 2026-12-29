#include "frame_defines.h"

#include "../../core/config.h"

void define_frame_limits(ShaderProgram& shader) {
    shader.define("MAX_DIRECTIONAL_LIGHTS", config::MAX_DIRECTIONAL_LIGHTS);
    shader.define("MAX_SPOT_LIGHTS", config::MAX_SPOT_LIGHTS);
    shader.define("MAX_POINT_LIGHTS", config::MAX_POINT_LIGHTS);
}
