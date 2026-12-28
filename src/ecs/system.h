#pragma once

#include "types.h"

#include <memory>

namespace ecs {

/** @brief Base class for all logic that runs once per frame. */
struct System {
    using Ptr = std::shared_ptr<System>;

    friend struct ECS;

    virtual ~System() = default;

    protected:
    virtual void process(ECS* ecs, double delta) = 0;
    virtual void destroyed() {}
};

}    // namespace ecs
