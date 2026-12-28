#pragma once

/**
 * @file types.h
 * @brief Fundamental ECS type definitions and forward declarations.
 */

#include <cstddef>
#include <typeindex>

namespace ecs {

struct ECSBase;
struct ECS;
struct Entity;
struct ComponentEntityList;
struct System;

template<typename... RTypes>
struct EntityIterator;

template<typename... RTypes>
struct EntitySubSet;

/** Raw ID type for entities, components, systems and listeners. */
using ID = std::size_t;

/** Runtime type identifier for components and events. */
using Hash = std::type_index;

/** Sentinel for "no object". */
inline constexpr ID INVALID_ID = static_cast<ID>(-1);

/** Sentinel for "no type". */
inline const Hash INVALID_HASH = Hash(typeid(void));

}    // namespace ecs
