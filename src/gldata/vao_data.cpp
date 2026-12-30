#include "vao_data.h"

#include "gl_error.h"

namespace {

GLuint create_vertex_array() {
    GLuint id = 0;
    glCreateVertexArrays(1, &id);
    return id;
}

void delete_vertex_array(GLuint id) {
    glDeleteVertexArrays(1, &id);
}

}    // namespace

VAOData::VAOData()
    : GLData(create_vertex_array(), delete_vertex_array) {}

void VAOData::bind() const {
    glBindVertexArray(id());
}

void VAOData::unbind() const {
    glBindVertexArray(0);
}

void VAOData::set_float_attribute(GLuint attribute, int components, const VBOData& buffer) {
    glEnableVertexArrayAttrib(id(), attribute);
    glVertexArrayAttribFormat(id(), attribute, components, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(id(), attribute, attribute);
    glVertexArrayVertexBuffer(id(), attribute, buffer.id(), 0, static_cast<GLsizei>(components * sizeof(float)));
    GL_ERROR_CHECK();
}

void VAOData::set_uint_attribute(GLuint attribute, const VBOData& buffer) {
    glEnableVertexArrayAttrib(id(), attribute);
    glVertexArrayAttribIFormat(id(), attribute, 1, GL_UNSIGNED_INT, 0);
    glVertexArrayAttribBinding(id(), attribute, attribute);
    glVertexArrayVertexBuffer(id(), attribute, buffer.id(), 0, sizeof(std::uint32_t));
    GL_ERROR_CHECK();
}

void VAOData::set_indices(const IndexBufferData& buffer) {
    glVertexArrayElementBuffer(id(), buffer.id());
}

void VAOData::draw_instanced(std::uint32_t first_index, std::uint32_t index_count, int instance_count, Primitive primitive) const {
    bind();
    const auto* offset = reinterpret_cast<const void*>(static_cast<std::uintptr_t>(first_index) * sizeof(std::uint32_t));
    GLenum      mode   = GL_TRIANGLES;
    if (primitive == Primitive::Patches) {
        glPatchParameteri(GL_PATCH_VERTICES, 3);
        mode = GL_PATCHES;
    }
    glDrawElementsInstanced(mode, static_cast<GLsizei>(index_count), GL_UNSIGNED_INT, offset, instance_count);
}

void VAOData::draw_fullscreen_triangle() const {
    bind();
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

void VAOData::draw_quads(int count) const {
    bind();
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, count);
}
