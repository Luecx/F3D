#pragma once

#include "component_id.h"
#include "types.h"

#include <memory>

namespace ecs {

/** @brief Base class for all components attached to entities. */
struct ComponentBase {
    ComponentBase()                  = default;
    virtual ~ComponentBase()         = default;

    ECS*         ecs                 = nullptr;
    ComponentID  component_id        = ComponentID {};
    ID           component_entity_id = INVALID_ID;

    virtual void component_removed() {}
    virtual void entity_activated() {}
    virtual void entity_deactivated() {}

    virtual void other_component_added(Hash /*hash*/) {}
    virtual void other_component_removed(Hash /*hash*/) {}

    virtual Hash get_hash() const {
        return INVALID_HASH;
    }
};

using ComponentPtr = std::unique_ptr<ComponentBase>;

}    // namespace ecs
