#pragma once

/// Limits that C++ and GLSL share. ShaderProgram::define() passes them to the shaders.
namespace config {

constexpr int MAX_DIRECTIONAL_LIGHTS = 4;
constexpr int MAX_SPOT_LIGHTS        = 4;
constexpr int MAX_POINT_LIGHTS       = 8;

}    // namespace config
