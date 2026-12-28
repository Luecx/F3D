#include "scene_shader.h"

#include "frame_defines.h"

bool SceneShader::init(const std::filesystem::path& shader_directory, const std::string& fragment_file_name) {
    define_frame_limits(*this);
    vertex_file((shader_directory / "common/model.vert").string()).fragment_file((shader_directory / fragment_file_name).string()).compile();
    return is_created();
}
