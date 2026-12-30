#version 460 core

// Keeps only what is brighter than the threshold and halves the resolution.

#include "../common/bindless.glsl"
#include "../common/frame.glsl"
#include "../common/scene_color.glsl"

in vec2 v_uv;

layout(location = 0) out vec3 out_color;

const float LIMIT = 30.0; // so that the sun does not cover the whole image

vec3 bright_part(vec3 color) {
    if (any(isnan(color)) || any(isinf(color))) {
        return vec3(0.0); // would spread over the whole image
    }
    float brightness = max(color.r, max(color.g, color.b)) * frame.environment.exposure;
    float threshold  = frame.environment.bloom_threshold;
    float knee       = 0.5 * threshold; // starts softly below the threshold
    float soft       = clamp(brightness - threshold + knee, 0.0, 2.0 * knee);
    float kept       = max(soft * soft / (4.0 * knee + 1e-4), brightness - threshold);
    return color * min(kept, LIMIT) / max(brightness, 1e-4);
}

void main() {
    vec2  pixel = 1.0 / vec2(textureSize(u_opaque, 0));
    vec3  sum   = vec3(0.0);
    float total = 0.0;
    for (int i = 0; i < 4; ++i) {
        vec3 color = bright_part(scene_color(v_uv + pixel * vec2(i % 2 == 0 ? -1.0 : 1.0, i < 2 ? -1.0 : 1.0)));
        // Single very bright pixels count less, otherwise sparks and glints would flicker.
        float weight = 1.0 / (1.0 + max(color.r, max(color.g, color.b)));
        sum += color * weight;
        total += weight;
    }
    out_color = sum / total;
}
