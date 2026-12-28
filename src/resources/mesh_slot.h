#pragma once

#include "material_data.h"
#include "resource_handle.h"

#include <string>

/** @brief Named place for a material on a mesh. */
struct MeshSlot {
    std::string                  name;
    ResourceHandle<MaterialData> material;    ///< Default material from the MTL file, may be empty.
};
