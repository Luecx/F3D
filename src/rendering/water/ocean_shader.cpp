#include "ocean_shader.h"

#include "../../material/ocean_material.h"
#include "../common/frame_defines.h"

bool OceanShader::init(const std::filesystem::path& shader_directory, bool for_reflection) {
    const auto file = [&](const char* name) { return (shader_directory / "water" / name).string(); };
    if (for_reflection) {
        define("REFLECTION", 1);
    }
    define("OCEAN_WAVE_COUNT", OceanMaterial::WAVE_COUNT);
    define_frame_limits(*this);
    vertex_file(file("ocean.vert")).tess_control_file(file("ocean.tesc")).tess_eval_file(file("ocean.tese")).fragment_file(file("ocean.frag")).compile();
    return is_created();
}
