#pragma once

#include <memory>

namespace ecs {

/** @brief Type-erased base class of all event listeners. */
struct EventListenerBase {
    using Ptr                    = std::shared_ptr<EventListenerBase>;

    virtual ~EventListenerBase() = default;
};

}    // namespace ecs
