#pragma once

#include "../ecs/ecs.h"
#include "../math/mat.h"

#include <cstddef>
#include <vector>

/**
 * @brief The latest hits on an entity whose model has a ShieldMaterial. Each one sends a wave over the surface.
 *
 * The ShieldHitSystem lets them age. All instances of the entity show the same hits.
 */
class ShieldHits : public ecs::ComponentOf<ShieldHits> {
    public:
    struct Hit {
        Vec3f position;
        float strength {1.0f};
        float age {0.0f};    ///< In seconds.
    };

    /// More hits at the same time replace the oldest ones.
    static constexpr std::size_t MAX_HITS = 8;

    /// Seconds until nothing is left of a wave.
    static constexpr float LIFETIME = 3.0f;

    /// @param position In meters from the origin of the model, but without its rotation.
    void add(const Vec3f& position, float strength = 1.0f);

    void advance(float seconds);

    /// From the oldest to the newest one.
    const std::vector<Hit>& all() const {
        return hits_;
    }

    private:
    std::vector<Hit> hits_;
};
