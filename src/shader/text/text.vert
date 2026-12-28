#version 460 core

// Mirrors GpuGlyph in rendering/gpu_glyph.h
struct Glyph {
    vec4  color;
    vec2  position;
    float size;
    uint  character;
};

layout(std430, binding = GLYPH_BINDING) readonly buffer GlyphBuffer {
    Glyph glyphs[];
};

uniform vec2 u_window_size;

out vec2 v_uv;
flat out vec4 v_color;
flat out uint v_filled;

void main() {
    Glyph glyph  = glyphs[gl_InstanceID];
    vec2  corner = vec2(gl_VertexID & 1, gl_VertexID >> 1);
    bool  filled = glyph.character == 0u;
    float spread = filled ? 0.0 : float(FONT_SPREAD); // areas next to each other must not overlap
    vec2  cell   = vec2(FONT_WIDTH, FONT_HEIGHT) + 2.0 * spread;
    vec2  pixel  = glyph.position + (corner * cell - spread) * glyph.size / FONT_HEIGHT;
    gl_Position  = vec4(vec2(2.0, -2.0) * pixel / u_window_size + vec2(-1.0, 1.0), 0.0, 1.0);

    // The first row of the image is at the top, where v is 1.
    vec2 place = vec2(glyph.character % FONT_COLUMNS, glyph.character / FONT_COLUMNS) + corner;
    v_uv       = vec2(place.x / FONT_COLUMNS, 1.0 - place.y / FONT_ROWS);
    v_color    = glyph.color;
    v_filled   = filled ? 1u : 0u;
}
