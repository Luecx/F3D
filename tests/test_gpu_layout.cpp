#include "check.h"
#include "core/window.h"
#include "gldata/gpu_instance.h"
#include "gpu/gpu_fire.h"
#include "gpu/gpu_foliage_material.h"
#include "gpu/gpu_frame.h"
#include "gpu/gpu_glyph.h"
#include "gpu/gpu_hologram_material.h"
#include "gpu/gpu_jet_flame.h"
#include "gpu/gpu_ocean_material.h"
#include "gpu/gpu_particle.h"
#include "gpu/gpu_particle_settings.h"
#include "gpu/gpu_pbr_material.h"
#include "gpu/gpu_shield_material.h"
#include "gpu/gpu_terrain_material.h"
#include "gpu/gpu_unlit_material.h"
#include "gpu/gpu_water_material.h"
#include "rendering/fire/fire_shader.h"
#include "rendering/hologram/hologram_shader.h"
#include "rendering/jet_flame/jet_flame_shader.h"
#include "rendering/lit/foliage_shader.h"
#include "rendering/lit/lit_shader.h"
#include "rendering/lit/terrain_shader.h"
#include "rendering/lit/unlit_shader.h"
#include "rendering/particles/particle_shader.h"
#include "rendering/particles/particle_simulation_shader.h"
#include "rendering/shield/shield_shader.h"
#include "rendering/text/text_shader.h"
#include "rendering/water/ocean_shader.h"
#include "rendering/water/water_shader.h"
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

void check_terrain_materials(const ShaderProgram& shader) {
    const std::string material = "terrain_materials[0].";
    CHECK(offset(shader, material + "litter.albedo") == offsetof(GpuTerrainMaterial, litter));
    CHECK(offset(shader, material + "pebbles.normal") == offsetof(GpuTerrainMaterial, pebbles) + offsetof(GpuTextureLayer, normal));
    CHECK(offset(shader, material + "texture_size") == offsetof(GpuTerrainMaterial, texture_size));
    CHECK(offset(shader, material + "grass_amount") == offsetof(GpuTerrainMaterial, grass_amount));
    CHECK(query(shader, material + "texture_size", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuTerrainMaterial));
}

void check_foliage_materials(const ShaderProgram& shader) {
    const std::string material = "foliage_materials[0].";
    CHECK(offset(shader, material + "translucency") == offsetof(GpuFoliageMaterial, translucency));
    CHECK(offset(shader, material + "roughness") == offsetof(GpuFoliageMaterial, roughness));
    CHECK(query(shader, material + "roughness", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuFoliageMaterial));
}

void check_water_materials(const ShaderProgram& shader) {
    const std::string material = "water_materials[0].";
    CHECK(offset(shader, material + "scatter_color") == offsetof(GpuWaterMaterial, scatter_color));
    CHECK(offset(shader, material + "wave_length") == offsetof(GpuWaterMaterial, wave_length));
    CHECK(offset(shader, material + "foam") == offsetof(GpuWaterMaterial, foam));
    CHECK(query(shader, material + "foam", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuWaterMaterial));
}

void check_ocean_materials(const ShaderProgram& shader) {
    const std::string material = "ocean_materials[0].";
    const GLint       waves    = offsetof(GpuOceanMaterial, waves);
    CHECK(offset(shader, material + "wave_height") == offsetof(GpuOceanMaterial, wave_height));
    CHECK(offset(shader, material + "scatter_color") == offsetof(GpuOceanMaterial, scatter_color));
    CHECK(offset(shader, material + "ripple_strength") == offsetof(GpuOceanMaterial, ripple_strength));
    CHECK(offset(shader, material + "wind_direction") == offsetof(GpuOceanMaterial, wind_direction));
    CHECK(offset(shader, material + "foam") == offsetof(GpuOceanMaterial, foam));
    CHECK(offset(shader, material + "waves[0].wave_vector") == waves);
    CHECK(offset(shader, material + "waves[0].push") == waves + GLint(offsetof(GpuGerstnerWave, push)));
    CHECK(offset(shader, material + "waves[0].length") == waves + GLint(offsetof(GpuGerstnerWave, length)));
    CHECK(offset(shader, material + "waves[1].wave_vector") == waves + GLint(sizeof(GpuGerstnerWave)));
    CHECK(query(shader, material + "foam", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuOceanMaterial));
}

void check_glyphs(const ShaderProgram& shader) {
    CHECK(offset(shader, "glyphs[0].position") == offsetof(GpuGlyph, position));
    CHECK(offset(shader, "glyphs[0].size") == offsetof(GpuGlyph, size));
    CHECK(offset(shader, "glyphs[0].character") == offsetof(GpuGlyph, character));
    CHECK(query(shader, "glyphs[0].color", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuGlyph));
}

void check_particles(const ShaderProgram& shader) {
    CHECK(offset(shader, "particles[0].age") == offsetof(GpuParticle, age));
    CHECK(offset(shader, "particles[0].velocity") == offsetof(GpuParticle, velocity));
    CHECK(offset(shader, "particles[0].lifetime") == offsetof(GpuParticle, lifetime));
    CHECK(query(shader, "particles[0].age", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuParticle));
}

void check_particle_settings(const ShaderProgram& simulation, const ShaderProgram& drawing) {
    CHECK(offset(simulation, "settings.radius") == offsetof(GpuParticleSettings, radius));
    CHECK(offset(simulation, "settings.cos_spread") == offsetof(GpuParticleSettings, cos_spread));
    CHECK(offset(simulation, "settings.drag") == offsetof(GpuParticleSettings, drag));
    CHECK(offset(simulation, "settings.turbulence") == offsetof(GpuParticleSettings, turbulence));
    CHECK(offset(simulation, "settings.turbulence_size") == offsetof(GpuParticleSettings, turbulence_size));
    CHECK(offset(simulation, "settings.speed_variation") == offsetof(GpuParticleSettings, speed_variation));
    CHECK(offset(simulation, "settings.lifetime_variation") == offsetof(GpuParticleSettings, lifetime_variation));
    CHECK(offset(drawing, "settings.size_variation") == offsetof(GpuParticleSettings, size_variation));
    CHECK(offset(drawing, "settings.stretch") == offsetof(GpuParticleSettings, stretch));
    CHECK(offset(drawing, "settings.fraying") == offsetof(GpuParticleSettings, fraying));
    CHECK(offset(drawing, "settings.coverage") == offsetof(GpuParticleSettings, coverage));
    CHECK(offset(drawing, "settings.softness") == offsetof(GpuParticleSettings, softness));
    CHECK(offset(drawing, "settings.is_flame") == offsetof(GpuParticleSettings, is_flame));
    CHECK(offset(drawing, "settings.lit") == offsetof(GpuParticleSettings, lit));
    CHECK(offset(drawing, "settings.keys[0].color") == offsetof(GpuParticleSettings, keys));
    CHECK(offset(drawing, "settings.keys[0].size") == GLint(offsetof(GpuParticleSettings, keys) + offsetof(GpuParticleKey, size)));
    CHECK(offset(drawing, "settings.keys[1].time") == GLint(offsetof(GpuParticleSettings, keys) + sizeof(GpuParticleKey) + offsetof(GpuParticleKey, time)));
}

void check_jet_flames(const ShaderProgram& shader) {
    CHECK(offset(shader, "jet_flames[0].length") == offsetof(GpuJetFlame, length));
    CHECK(offset(shader, "jet_flames[0].direction") == offsetof(GpuJetFlame, direction));
    CHECK(offset(shader, "jet_flames[0].core_color") == offsetof(GpuJetFlame, core_color));
    CHECK(offset(shader, "jet_flames[0].shock_distance") == offsetof(GpuJetFlame, shock_distance));
    CHECK(offset(shader, "jet_flames[0].edge_color") == offsetof(GpuJetFlame, edge_color));
    CHECK(query(shader, "jet_flames[0].length", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuJetFlame));
}

void check_fires(const ShaderProgram& shader) {
    CHECK(offset(shader, "fires[0].height") == offsetof(GpuFire, height));
    CHECK(offset(shader, "fires[0].lean") == offsetof(GpuFire, lean));
    CHECK(offset(shader, "fires[0].turbulence") == offsetof(GpuFire, turbulence));
    CHECK(offset(shader, "fires[0].intensity") == offsetof(GpuFire, intensity));
    CHECK(query(shader, "fires[0].height", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuFire));
}

void check_shield_materials(const ShaderProgram& shader) {
    const std::string material = "shield_materials[0].";
    CHECK(offset(shader, material + "intensity") == offsetof(GpuShieldMaterial, intensity));
    CHECK(offset(shader, material + "pattern") == offsetof(GpuShieldMaterial, pattern));
    CHECK(offset(shader, material + "line_width") == offsetof(GpuShieldMaterial, line_width));
    CHECK(offset(shader, material + "distortion") == offsetof(GpuShieldMaterial, distortion));
    CHECK(offset(shader, material + "wave_speed") == offsetof(GpuShieldMaterial, wave_speed));
    CHECK(offset(shader, material + "cell_size") == offsetof(GpuShieldMaterial, cell_size));
    CHECK(offset(shader, material + "offset") == offsetof(GpuShieldMaterial, offset));
    CHECK(query(shader, material + "intensity", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuShieldMaterial));
}

void check_hologram_materials(const ShaderProgram& shader) {
    const std::string material = "hologram_materials[0].";
    CHECK(offset(shader, material + "intensity") == offsetof(GpuHologramMaterial, intensity));
    CHECK(offset(shader, material + "coverage") == offsetof(GpuHologramMaterial, coverage));
    CHECK(offset(shader, material + "line_distance") == offsetof(GpuHologramMaterial, line_distance));
    CHECK(offset(shader, material + "flicker") == offsetof(GpuHologramMaterial, flicker));
    CHECK(offset(shader, material + "glitch") == offsetof(GpuHologramMaterial, glitch));
    CHECK(query(shader, material + "intensity", GL_TOP_LEVEL_ARRAY_STRIDE) == sizeof(GpuHologramMaterial));
}

void check_frame(const ShaderProgram& shader) {
    CHECK(offset(shader, "Frame.view_projection") == offsetof(GpuFrame, view_projection));
    CHECK(offset(shader, "Frame.inverse_view_projection") == offsetof(GpuFrame, inverse_view_projection));
    CHECK(offset(shader, "Frame.time") == offsetof(GpuFrame, time));
    CHECK(offset(shader, "Frame.ambient_occlusion") == offsetof(GpuFrame, ambient_occlusion));
    CHECK(offset(shader, "Frame.environment.ambient_occlusion_radius") == GLint(offsetof(GpuFrame, environment) + offsetof(GpuEnvironment, ambient_occlusion_radius)));
    CHECK(offset(shader, "Frame.environment.bloom_threshold") == GLint(offsetof(GpuFrame, environment) + offsetof(GpuEnvironment, bloom_threshold)));
    CHECK(offset(shader, "Frame.wireframe") == offsetof(GpuFrame, wireframe));
    CHECK(offset(shader, "Frame.environment.horizon_color") == GLint(offsetof(GpuFrame, environment) + offsetof(GpuEnvironment, horizon_color)));
    CHECK(offset(shader, "Frame.environment.fog_falloff") == GLint(offsetof(GpuFrame, environment) + offsetof(GpuEnvironment, fog_falloff)));
    CHECK(offset(shader, "Frame.environment.exposure") == GLint(offsetof(GpuFrame, environment) + offsetof(GpuEnvironment, exposure)));
    CHECK(offset(shader, "Frame.environment.light_shafts") == GLint(offsetof(GpuFrame, environment) + offsetof(GpuEnvironment, light_shafts)));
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
    LitShader     lit;
    UnlitShader   unlit;
    TerrainShader terrain;
    FoliageShader foliage;
    WaterShader   water;
    OceanShader   ocean;
    TextShader    text;

    ParticleSimulationShader particle_simulation;
    ParticleShader           particles;
    JetFlameShader           jet_flame;
    FireShader               fire;
    ShieldShader             shield;
    HologramShader           hologram;
    CHECK(lit.init(F3D_SHADER_DIRECTORY));
    CHECK(unlit.init(F3D_SHADER_DIRECTORY));
    CHECK(terrain.init(F3D_SHADER_DIRECTORY));
    CHECK(foliage.init(F3D_SHADER_DIRECTORY));
    CHECK(water.init(F3D_SHADER_DIRECTORY));
    CHECK(ocean.init(F3D_SHADER_DIRECTORY));
    CHECK(text.init(F3D_SHADER_DIRECTORY));
    CHECK(particle_simulation.init(F3D_SHADER_DIRECTORY));
    CHECK(particles.init(F3D_SHADER_DIRECTORY));
    CHECK(jet_flame.init(F3D_SHADER_DIRECTORY));
    CHECK(fire.init(F3D_SHADER_DIRECTORY));
    CHECK(shield.init(F3D_SHADER_DIRECTORY));
    CHECK(hologram.init(F3D_SHADER_DIRECTORY));
    check_instances(lit);
    check_pbr_materials(lit);
    check_unlit_materials(unlit);
    check_terrain_materials(terrain);
    check_foliage_materials(foliage);
    check_water_materials(water);
    check_ocean_materials(ocean);
    check_glyphs(text);
    check_particles(particle_simulation);
    check_particles(particles);
    check_particle_settings(particle_simulation, particles);
    check_jet_flames(jet_flame);
    check_fires(fire);
    check_shield_materials(shield);
    check_instances(shield);
    check_hologram_materials(hologram);
    check_instances(hologram);
    check_frame(lit);

    ShaderProgram broken;
    broken.vertex_file("does_not_exist.vert").compile();
    CHECK(!broken.is_created());
    return check::result();
}
