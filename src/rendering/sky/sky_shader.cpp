#include "sky_shader.h"

#include "../common/frame_defines.h"

bool SkyShader::init(const std::filesystem::path& shader_directory, bool for_reflection) {
    if (for_reflection) {
        define("REFLECTION", 1);
    }
    define_frame_limits(*this);
    vertex_file((shader_directory / "sky/sky.vert").string()).fragment_file((shader_directory / "sky/sky.frag").string()).compile();
    return is_created();
}
