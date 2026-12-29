#include "gpu_texture_layer.h"

#include "../material/texture_layer.h"

GpuTextureLayer::GpuTextureLayer(const TextureLayer& layer)
    : albedo(layer.albedo ? layer.albedo->gpu_handle() : 0)
    , normal(layer.normal ? layer.normal->gpu_handle() : 0) {}
