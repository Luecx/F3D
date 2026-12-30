#pragma once

#include "../../gldata/shader_program.h"

/// Defines the bindings and sizes that particle.glsl needs. Call it before compiling.
void define_particle_buffers(ShaderProgram& shader);
