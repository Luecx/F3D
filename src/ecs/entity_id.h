#pragma once

#include "types.h"

namespace ecs {

/** @brief Identifies an entity. */
struct EntityID {
    ID id = INVALID_ID;

    operator ID() const {
        return id;
    }
};

}    // namespace ecs
