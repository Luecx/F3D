// Turns values of a depth image into distances, which are the w of gl_Position.

#include "frame.glsl"

// The projection turns the distance w into the depth scale + offset / w.
vec2 depth_projection() {
    vec4  z     = vec4(frame.view_projection[0][2], frame.view_projection[1][2], frame.view_projection[2][2], frame.view_projection[3][2]);
    vec4  w     = vec4(frame.view_projection[0][3], frame.view_projection[1][3], frame.view_projection[2][3], frame.view_projection[3][3]);
    float scale = dot(z.xyz, w.xyz) / max(dot(w.xyz, w.xyz), 1e-6);
    return vec2(scale, z.w - scale * w.w);
}

// @param projection The result of depth_projection()
float distance_of_depth(float depth, vec2 projection) {
    return projection.y / min(depth * 2.0 - 1.0 - projection.x, -1e-6);
}
