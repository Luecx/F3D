#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

/// Describes nothing yet. Images that are kept as long as nothing changes remember what add_to_hash() makes of it.
constexpr std::uint64_t EMPTY_HASH = 14695981039346656037ull;

/// Mixes the bytes of a value into a hash (FNV-1a).
template<typename T>
std::uint64_t add_to_hash(std::uint64_t hash, const T& value) {
    static_assert(!std::is_polymorphic_v<T>);
    const auto* bytes = reinterpret_cast<const unsigned char*>(&value);
    for (std::size_t i = 0; i < sizeof(T); ++i) {
        hash = (hash ^ bytes[i]) * 1099511628211ull;
    }
    return hash;
}
