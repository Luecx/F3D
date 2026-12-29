#version 460 core

#extension GL_ARB_bindless_texture : require

layout(bindless_sampler) uniform sampler2D u_visibility;

layout(location = 0) out float out_visibility;

vec2 read(ivec2 pixel) {
    return texelFetch(u_visibility, clamp(pixel, ivec2(0), textureSize(u_visibility, 0) - 1), 0).rg;
}

float slope(float before, float centre, float after) {
    float a = centre - before;
    float b = after - centre;
    return abs(a) < abs(b) ? a : b;
}

// Average over the 4x4 pixels of the pattern. Leaves out what does not lie on the same surface.
void main() {
    ivec2 pixel  = ivec2(gl_FragCoord.xy);
    vec2  centre = read(pixel);
    vec2  tilt   = vec2(slope(read(pixel - ivec2(1, 0)).g, centre.g, read(pixel + ivec2(1, 0)).g),
                        slope(read(pixel - ivec2(0, 1)).g, centre.g, read(pixel + ivec2(0, 1)).g));

    float tolerance = 0.02 + 0.01 * centre.g;
    float sum       = 0.0;
    float weights   = 0.0;
    for (int y = -2; y <= 2; ++y) {
        for (int x = -2; x <= 2; ++x) {
            // The outer pixels count half, so that five of them are as wide as the pattern.
            vec2  other    = read(pixel + ivec2(x, y));
            float expected = centre.g + dot(tilt, vec2(x, y));
            float weight   = (abs(x) == 2 ? 0.5 : 1.0) * (abs(y) == 2 ? 0.5 : 1.0) * max(1.0 - abs(other.g - expected) / tolerance, 0.0);
            sum += other.r * weight;
            weights += weight;
        }
    }
    out_visibility = weights > 0.0 ? sum / weights : centre.r;
}
