#pragma once

#include "gl_data.h"
#include "index_buffer_data.h"
#include "primitive.h"
#include "vbo_data.h"

#include <cstdint>

/** @brief Vertex array: describes where the shader attributes come from and issues the draw calls. */
class VAOData : public GLData {
    public:
    VAOData();

    void bind() const override;
    void unbind() const override;

    /// Connects tightly packed floats to a `vec` attribute. The buffer must outlive the vertex array.
    void set_float_attribute(GLuint attribute, int components, const VBOData& buffer);

    /// Connects tightly packed 32 bit values to a `uint` attribute. The buffer must outlive the vertex array.
    void set_uint_attribute(GLuint attribute, const VBOData& buffer);

    void set_indices(const IndexBufferData& buffer);

    /// Draws a range of the index buffer once per instance.
    void draw_instanced(std::uint32_t first_index, std::uint32_t index_count, int instance_count, Primitive primitive = Primitive::Triangles) const;

    /// Draws a triangle that covers the screen. Needs no attributes, the vertex shader creates the positions.
    void draw_fullscreen_triangle() const;

    /// Draws rectangles without attributes. The vertex shader places the corners 0 to 3 of every instance.
    void draw_quads(int count) const;
};
