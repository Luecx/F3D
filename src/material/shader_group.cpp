#include "shader_group.h"

#include "material.h"

ShaderGroup shader_group_of(const Material* material) {
    if (!material) {
        return ShaderGroup::OpaquePbr;
    }
    if (material->is_transparent()) {
        return ShaderGroup::Transparent;
    }
    return material->type() == MaterialType::Unlit ? ShaderGroup::Unlit : ShaderGroup::OpaquePbr;
}
