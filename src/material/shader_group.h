#pragma once

class Material;

/** @brief Parts of a model that are drawn with the same shader and in the same pass. */
enum class ShaderGroup { OpaquePbr, Terrain, Foliage, Unlit, Water, Transparent };

/// The group a material is drawn in. Without a material the default PBR material is used.
ShaderGroup shader_group_of(const Material* material);
