#pragma once

#include "component_base.h"
#include "hash.h"

namespace ecs {

/**
 * @brief CRTP helper that gives a component a static type hash.
 * @tparam T The derived component type.
 */
template<typename T>
struct ComponentOf : public ComponentBase {
    static Hash hash() {
        return get_type_hash<T>();
    }

    Hash get_hash() const override {
        return hash();
    }
};

}    // namespace ecs
