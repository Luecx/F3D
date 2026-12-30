#version 460 core

#include "ocean_detail.glsl"
#include "ocean_waves.glsl"

layout(vertices = 3) out;

in vec3 v_calm_position[];
flat in uint v_material[];

out vec3 tc_calm_position[];
patch out uint tc_material;

// Both triangles at an edge have to get exactly the same number, otherwise there are gaps between them. So it only
// depends on the edge, and not on the order of its ends.
float divisions(vec3 a, vec3 b) {
    float size    = distance(a, b);
    float nearest = max(distance(frame.camera_position, (a + b) * 0.5) - 0.5 * size, 0.0);
    return clamp(size / edge_length(nearest), 1.0, float(gl_MaxTessGenLevel));
}

// Whether a ball around the triangle touches the view
bool visible(vec3 a, vec3 b, vec3 c, float margin) {
    vec3  center = (a + b + c) / 3.0;
    float radius = max(distance(center, a), max(distance(center, b), distance(center, c))) + margin;
    mat4  rows   = transpose(frame.view_projection);
    for (int axis = 0; axis < 2; ++axis) {
        for (float side = -1.0; side <= 1.0; side += 2.0) {
            vec4 plane = rows[3] + side * rows[axis];
            if (dot(plane, vec4(center, 1.0)) < -radius * length(plane.xyz)) {
                return false;
            }
        }
    }
    return true;
}

void main() {
    tc_calm_position[gl_InvocationID] = v_calm_position[gl_InvocationID];
    if (gl_InvocationID != 0) {
        return;
    }
    tc_material = v_material[0];
    vec3 a      = v_calm_position[0];
    vec3 b      = v_calm_position[1];
    vec3 c      = v_calm_position[2];
    if (visible(a, b, c, ocean_wave_reach(v_material[0]))) {
        gl_TessLevelOuter[0] = divisions(b, c);
        gl_TessLevelOuter[1] = divisions(c, a);
        gl_TessLevelOuter[2] = divisions(a, b);
        gl_TessLevelInner[0] = max(gl_TessLevelOuter[0], max(gl_TessLevelOuter[1], gl_TessLevelOuter[2]));
    } else {
        gl_TessLevelOuter[0] = 0.0; // drops the triangle
        gl_TessLevelOuter[1] = 0.0;
        gl_TessLevelOuter[2] = 0.0;
        gl_TessLevelInner[0] = 0.0;
    }
}
