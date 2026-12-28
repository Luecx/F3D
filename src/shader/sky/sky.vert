#version 460 core

out vec2 v_position;

// A triangle that covers the screen at the largest depth, so it only appears where nothing else is
void main() {
    v_position  = vec2(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0);
    gl_Position = vec4(v_position, 1.0, 1.0);
}
