#pragma once

/** @brief Outline of every particle of an emitter. */
enum class ParticleShape {
    Ball,    ///< Soft and round. With ParticleSettings::fraying it becomes smoke.
    Flame    ///< A licking tongue that points where the particle moves, hot inside and dark red at its edge. Needs stretch.
};
