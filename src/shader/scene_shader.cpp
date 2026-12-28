#include "scene_shader.h"

#include "../core/config.h"

bool SceneShader::init(const std::filesystem::path& shader_directory, const std::string& fragment_file_name) {
    define("MAX_DIRECTIONAL_LIGHTS", config::MAX_DIRECTIONAL_LIGHTS);
    define("MAX_SPOT_LIGHTS", config::MAX_SPOT_LIGHTS);
    define("MAX_POINT_LIGHTS", config::MAX_POINT_LIGHTS);
    vertex_file((shader_directory / "common/model.vert").string()).fragment_file((shader_directory / fragment_file_name).string()).compile();
    return is_created();
}
