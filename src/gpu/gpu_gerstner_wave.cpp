#include "gpu_gerstner_wave.h"

#include "../material/gerstner_wave.h"

#include <cmath>

GpuGerstnerWave::GpuGerstnerWave(const GerstnerWave& wave)
    : wave_vector {wave.wave_vector[0], wave.wave_vector[1]}
    , amplitude(wave.amplitude)
    , push(wave.push)
    , frequency(wave.frequency)
    , phase(wave.phase)
    , length(2.0f * static_cast<float>(M_PI) / std::hypot(wave.wave_vector[0], wave.wave_vector[1])) {}
