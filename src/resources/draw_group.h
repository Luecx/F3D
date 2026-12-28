#pragma once

#include "../material/shader_group.h"
#include "draw_range.h"

/** @brief One draw call of a model: neighbouring slots that use the same shader. */
struct DrawGroup {
    ShaderGroup group {ShaderGroup::OpaquePbr};
    DrawRange   range;
};
