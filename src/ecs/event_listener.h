#pragma once

#include "event_listener_base.h"
#include "hash.h"
#include "types.h"

namespace ecs {

/** @brief Listener for events of type Event. Derive from it and implement receive(). */
template<typename Event>
struct EventListener : public EventListenerBase {
    const Hash   hash                                  = get_type_hash<Event>();

    virtual void receive(ECS* ecs, const Event& event) = 0;
};

}    // namespace ecs
