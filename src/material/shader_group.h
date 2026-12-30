#pragma once

#include "../gldata/primitive.h"

class Material;

/** @brief Parts of a model that are drawn with the same shader and in the same pass. */
enum class ShaderGroup { OpaquePbr, Terrain, Foliage, Unlit, Water, Ocean, Shield, Hologram, Transparent };

/// The group a material is drawn in. Without a material the default PBR material is used.
ShaderGroup shader_group_of(const Material* material);

/// What the shaders of a group expect. Those of the ocean divide the triangles on the GPU.
Primitive primitive_of(ShaderGroup group);
