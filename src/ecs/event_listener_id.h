#pragma once

#include "types.h"

namespace ecs {

/** @brief Identifies an event listener by position and event type. */
struct EventListenerID {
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
