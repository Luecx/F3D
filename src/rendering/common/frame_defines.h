#pragma once

#include "../../gldata/shader_program.h"

/// Defines the array sizes that frame.glsl needs. Call it before compiling.
void define_frame_limits(ShaderProgram& shader);
