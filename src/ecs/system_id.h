#pragma once

#include "types.h"

namespace ecs {

/** @brief Identifies a system. */
struct SystemID {
    ID id = INVALID_ID;

    operator ID() const {
        return id;
    }
};

}    // namespace ecs
