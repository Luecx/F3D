#version 460 core

#include "../common/bindless.glsl"

// The finished image with gamma, so that differences are as large as they look
layout(bindless_sampler) uniform sampler2D u_image;

in vec2 v_uv;

layout(location = 0) out vec4 out_color;

float brightness(vec2 uv) {
    return dot(textureLod(u_image, uv, 0.0).rgb, vec3(0.299, 0.587, 0.114));
}

// Fast approximate antialiasing after Timothy Lottes: finds edges by brightness, follows them to both ends
// and mixes the pixel with its neighbour across the edge.
void main() {
    vec2 pixel  = 1.0 / vec2(textureSize(u_image, 0));
    vec4 centre = textureLod(u_image, v_uv, 0.0);

    float m  = brightness(v_uv);
    float n  = brightness(v_uv + vec2(0.0, pixel.y));
    float s  = brightness(v_uv - vec2(0.0, pixel.y));
    float e  = brightness(v_uv + vec2(pixel.x, 0.0));
    float w  = brightness(v_uv - vec2(pixel.x, 0.0));
    float highest  = max(m, max(max(n, s), max(e, w)));
    float contrast = highest - min(m, min(min(n, s), min(e, w)));
    if (contrast < max(0.03, highest * 0.10)) {
        out_color = centre;
        return;
    }

    float ne = brightness(v_uv + pixel);
    float sw = brightness(v_uv - pixel);
    float nw = brightness(v_uv + vec2(-pixel.x, pixel.y));
    float se = brightness(v_uv + vec2(pixel.x, -pixel.y));

    float across_rows    = abs(nw + sw - 2.0 * w) + 2.0 * abs(n + s - 2.0 * m) + abs(ne + se - 2.0 * e);
    float across_columns = abs(nw + ne - 2.0 * n) + 2.0 * abs(w + e - 2.0 * m) + abs(sw + se - 2.0 * s);
    bool  horizontal     = across_rows >= across_columns;

    // The side with the larger step is where the edge is.
    vec2  step_across = horizontal ? vec2(0.0, pixel.y) : vec2(pixel.x, 0.0);
    vec2  step_along  = horizontal ? vec2(pixel.x, 0.0) : vec2(0.0, pixel.y);
    float positive    = horizontal ? n : e;
    float negative    = horizontal ? s : w;
    if (abs(negative - m) > abs(positive - m)) {
        step_across = -step_across;
        positive    = negative;
    }
    float edge     = 0.5 * (m + positive);
    float gradient = 0.25 * abs(positive - m);

    const float STRIDES[8] = float[](1.0, 1.0, 1.0, 1.5, 2.0, 2.0, 4.0, 8.0);
    vec2        start      = v_uv + 0.5 * step_across;
    float       forward    = 0.0;
    float       backward   = 0.0;
    float       end_f      = 0.0;
    float       end_b      = 0.0;
    bool        done_f     = false;
    bool        done_b     = false;
    for (int i = 0; i < 8 && !(done_f && done_b); ++i) {
        if (!done_f) {
            forward += STRIDES[i];
            end_f  = brightness(start + forward * step_along) - edge;
            done_f = abs(end_f) >= gradient;
        }
        if (!done_b) {
            backward += STRIDES[i];
            end_b  = brightness(start - backward * step_along) - edge;
            done_b = abs(end_b) >= gradient;
        }
    }
    float nearest = min(forward, backward);
    bool  crosses = ((forward < backward ? end_f : end_b) < 0.0) != (m - edge < 0.0);
    float shift   = crosses ? 0.5 - nearest / (forward + backward) : 0.0;

    // Single pixels are not part of an edge, they are only softened.
    float average = (2.0 * (n + s + e + w) + ne + nw + se + sw) / 12.0;
    float single  = smoothstep(0.0, 1.0, clamp(abs(average - m) / contrast, 0.0, 1.0));
    shift         = max(shift, single * single * 0.75);
    out_color     = vec4(textureLod(u_image, v_uv + shift * step_across, 0.0).rgb, 1.0);
}
