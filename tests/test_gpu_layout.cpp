#include "check.h"
#include "core/window.h"
#include "gldata/gpu_instance.h"
#include "material/gpu_pbr_material.h"
#include "material/gpu_unlit_material.h"
#include "rendering/gpu_frame.h"
#include "shader/lit/lit_shader.h"
#include "shader/unlit/unlit_shader.h"
#include "test_window.h"

#include <cstddef>
#include <glad/glad.h>
#include <string>

// The static_asserts only check C++ against itself. Here the driver says where GLSL expects the values.
namespace {

GLint query(const ShaderProgram& shader, const std::string& name, GLenum property) {
    const GLuint index = glGetProgramResourceIndex(shader.id(), GL_BUFFER_VARIABLE, name.c_str());
    if (index == GL_INVALID_INDEX) {
        std::cerr << name << " not found\n";
        return -1;
    }
    GLint value = -1;
    glGetProgramResourceiv(shader.id(), GL_BUFFER_VARIABLE, index, 1, &property, 1, nullptr, &value);
    return value;
}

GLint offset(const ShaderProgram& shader, const std::string& name) {
    return query(shader, name, GL_OFFSET);
}

void check_instances(const ShaderProgram& shader) {
    CHECK(offset(shader, "instances[0].transform") == offsetof(GpuInstance, transform));
    CHECK(offset(shader, "instances[0].custom") == offsetof(GpuInstance, custom));
    CHECK(query(shader, "instances[0].transform", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuInstance));
    CHECK(query(shader, "instances[0].transform", GL_IS_ROW_MAJOR) == 1);
}

void check_pbr_materials(const ShaderProgram& shader) {
    const std::string material = "pbr_materials[0].";
    CHECK(offset(shader, material + "base_color.color") == offsetof(GpuPbrMaterial, base_color));
    CHECK(offset(shader, material + "base_color.texture_handle") == offsetof(GpuPbrMaterial, base_color) + offsetof(GpuColorComponent, texture));
    CHECK(offset(shader, material + "emission.color") == offsetof(GpuPbrMaterial, emission));
    CHECK(offset(shader, material + "metallic.texture_handle") == offsetof(GpuPbrMaterial, metallic));
    CHECK(offset(shader, material + "metallic.value") == offsetof(GpuPbrMaterial, metallic) + offsetof(GpuFloatComponent, value));
    CHECK(offset(shader, material + "metallic.inverted") == offsetof(GpuPbrMaterial, metallic) + offsetof(GpuFloatComponent, inverted));
    CHECK(offset(shader, material + "roughness.value") == offsetof(GpuPbrMaterial, roughness) + offsetof(GpuFloatComponent, value));
    CHECK(offset(shader, material + "transmission.value") == offsetof(GpuPbrMaterial, transmission) + offsetof(GpuFloatComponent, value));
    CHECK(offset(shader, material + "normal_map") == offsetof(GpuPbrMaterial, normal_map));
    CHECK(query(shader, material + "normal_map", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuPbrMaterial));
}

void check_unlit_materials(const ShaderProgram& shader) {
    const std::string material = "unlit_materials[0].";
    CHECK(offset(shader, material + "color.texture_handle") == offsetof(GpuColorComponent, texture));
    CHECK(query(shader, material + "color.color", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuUnlitMaterial));
}

void check_frame(const ShaderProgram& shader) {
    CHECK(offset(shader, "Frame.view_projection") == offsetof(GpuFrame, view_projection));
    CHECK(offset(shader, "Frame.camera_position") == offsetof(GpuFrame, camera_position));
    CHECK(offset(shader, "Frame.directional_light_count") == offsetof(GpuFrame, directional_light_count));
    CHECK(offset(shader, "Frame.point_light_count") == offsetof(GpuFrame, point_light_count));

    // Only the first element of an array is listed, the others follow from the stride.
    const std::string directional       = "Frame.directional_lights[0].";
    const GLint       first_directional = offsetof(GpuFrame, directional_lights);
    CHECK(offset(shader, directional + "color") == first_directional);
    CHECK(offset(shader, directional + "direction") == first_directional + GLint(offsetof(GpuDirectionalLight, direction)));
    CHECK(offset(shader, directional + "view_projection") == first_directional + GLint(offsetof(GpuDirectionalLight, view_projection)));
    CHECK(offset(shader, directional + "shadow_map") == first_directional + GLint(offsetof(GpuDirectionalLight, shadow_map)));
    CHECK(offset(shader, directional + "shadow_texel_size") == first_directional + GLint(offsetof(GpuDirectionalLight, shadow_texel_size)));
    CHECK(query(shader, directional + "color", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuDirectionalLight));
    CHECK(query(shader, directional + "view_projection", GL_IS_ROW_MAJOR) == 1);

    const std::string spot       = "Frame.spot_lights[0].";
    const GLint       first_spot = offsetof(GpuFrame, spot_lights);
    CHECK(offset(shader, spot + "cos_inner") == first_spot + GLint(offsetof(GpuSpotLight, cos_inner)));
    CHECK(offset(shader, spot + "cos_outer") == first_spot + GLint(offsetof(GpuSpotLight, cos_outer)));
    CHECK(offset(shader, spot + "shadow_map") == first_spot + GLint(offsetof(GpuSpotLight, shadow_map)));
    CHECK(offset(shader, spot + "view_projection") == first_spot + GLint(offsetof(GpuSpotLight, view_projection)));
    CHECK(offset(shader, spot + "shadow_texel_size") == first_spot + GLint(offsetof(GpuSpotLight, shadow_texel_size)));
    CHECK(query(shader, spot + "color", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuSpotLight));

    const std::string point       = "Frame.point_lights[0].";
    const GLint       first_point = offsetof(GpuFrame, point_lights);
    CHECK(offset(shader, point + "radius") == first_point + GLint(offsetof(GpuPointLight, radius)));
    CHECK(offset(shader, point + "shadow_map") == first_point + GLint(offsetof(GpuPointLight, shadow_map)));
    CHECK(offset(shader, point + "shadow_bias") == first_point + GLint(offsetof(GpuPointLight, shadow_bias)));
    CHECK(query(shader, point + "color", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuPointLight));
}

}    // namespace

int main() {
    const auto window = Window::create(test_window_settings());
    if (!window) {
        return check::SKIPPED;
    }
    LitShader   lit;
    UnlitShader unlit;
    CHECK(lit.init(F3D_SHADER_DIRECTORY));
    CHECK(unlit.init(F3D_SHADER_DIRECTORY));
    check_instances(lit);
    check_pbr_materials(lit);
    check_unlit_materials(unlit);
    check_frame(lit);

    ShaderProgram broken;
    broken.vertex_file("does_not_exist.vert").compile();
    CHECK(!broken.is_created());
    return check::result();
}
