#version 460 core

out vec2 v_uv;

// A single triangle that is larger than the screen
void main() {
    vec2 position = vec2(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0);
    v_uv          = position * 0.5 + 0.5;
    gl_Position   = vec4(position, 0.0, 1.0);
}
