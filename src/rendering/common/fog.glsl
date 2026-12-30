// Fog between the camera and everything that is drawn. Works in all shader stages.

#include "frame.glsl"

// How much light is left after the way through the fog. The fog gets thinner with the height.
float fog_transmittance(vec3 from, vec3 to) {
    if (frame.environment.fog_density <= 0.0) {
        return 1.0;
    }
    float falloff = max(frame.environment.fog_falloff, 1e-4);
    float climb   = falloff * (to.y - from.y);
    float average = abs(climb) < 1e-3 ? 1.0 : (1.0 - exp(-climb)) / climb;
    float amount  = frame.environment.fog_density * exp(-falloff * from.y) * average * distance(from, to);
    return exp(-min(amount, 50.0));
}

vec3 apply_fog(vec3 color, vec3 position) {
    return mix(frame.environment.horizon_color, color, fog_transmittance(frame.camera_position, position));
}
