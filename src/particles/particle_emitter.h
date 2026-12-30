#pragma once

#include "../ecs/ecs.h"
#include "../gldata/ssbo_data.h"
#include "../math/transformation.h"
#include "particle_settings.h"
#include "particle_slots.h"

#include <memory>
#include <optional>

/**
 * @brief Source of particles at the Transformation of its entity.
 *
 * The particles only exist on the GPU. The ParticleSimulation moves them, the RendererParticles draws them.
 */
class ParticleEmitter : public ecs::ComponentOf<ParticleEmitter> {
    public:
    static constexpr GLuint SETTINGS_BINDING = 10;
    static constexpr GLuint PARTICLE_BINDING = 11;

    explicit ParticleEmitter(const ParticleSettings& settings = {})
        : settings(settings) {}

    /// May change at any time. The existing particles only disappear if there is no longer enough space, because the
    /// rate or the lifetime is higher than ever before.
    ParticleSettings settings;
    bool             enabled {true};    ///< Whether new particles appear. The existing ones live on.

    /// Prepares the buffers for the next frame.
    void             update(const Transformation& transform);

    /// Makes both buffers available to shaders. Needs update().
    void             bind() const;

    /// Only available after update().
    ParticleSlots&   slots() {
        return *slots_;
    }
    const Vec3f& position() const {
        return position_;
    }

    private:
    Vec3f                        position_ {0.0f, 0.0f, 0.0f};
    std::optional<ParticleSlots> slots_;
    std::unique_ptr<SSBOData>    settings_buffer_;
    std::unique_ptr<SSBOData>    particle_buffer_;
};
