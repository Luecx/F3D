#pragma once

#include "../resources/resource_handle.h"
#include "../resources/texture_resource.h"

/** @brief The textures of one kind of ground, e.g. grass or rock. */
struct TextureLayer {
    ResourceHandle<TextureResource> albedo;    ///< The alpha channel holds the height, layers are blended with it.
    ResourceHandle<TextureResource> normal;
};
