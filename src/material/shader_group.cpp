#include "shader_group.h"

#include "material.h"

ShaderGroup shader_group_of(const Material* material) {
    if (!material) {
        return ShaderGroup::OpaquePbr;
    }
    if (material->is_transparent()) {
        return ShaderGroup::Transparent;
    }
    switch (material->type()) {
        case MaterialType::Pbr: return ShaderGroup::OpaquePbr;
        case MaterialType::Unlit: return ShaderGroup::Unlit;
        case MaterialType::Terrain: return ShaderGroup::Terrain;
        case MaterialType::Foliage: return ShaderGroup::Foliage;
        case MaterialType::Water: return ShaderGroup::Water;
    }
    return ShaderGroup::OpaquePbr;
}
