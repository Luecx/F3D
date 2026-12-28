#pragma once

#include "types.h"

namespace ecs {

/** @brief Identifies a component by its entity and type. */
struct ComponentID {
    ID   id   = INVALID_ID;
    Hash hash = INVALID_HASH;

    operator ID() const {
        return id;
    }
    operator Hash() const {
        return hash;
    }
};

}    // namespace ecs
