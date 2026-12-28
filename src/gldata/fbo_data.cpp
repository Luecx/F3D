#include "fbo_data.h"

#include "gl_error.h"

#include <utility>
#include <vector>

namespace {

GLuint create_framebuffer() {
    GLuint id = 0;
    glCreateFramebuffers(1, &id);
    return id;
}

void delete_framebuffer(GLuint id) {
    glDeleteFramebuffers(1, &id);
}

}    // namespace

FBOData::FBOData()
    : GLData(create_framebuffer(), delete_framebuffer) {}

void FBOData::bind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, id());
}

void FBOData::unbind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void FBOData::attach(GLenum attachment, TextureData::SPtr texture) {
    glNamedFramebufferTexture(id(), attachment, texture->id(), 0);
    attachments_[attachment] = std::move(texture);
    update_draw_buffers();
    GL_ERROR_CHECK();
}

void FBOData::select_cube_face(GLenum attachment, int face) {
    glNamedFramebufferTextureLayer(id(), attachment, attachments_.at(attachment)->id(), 0, face);
}

bool FBOData::is_complete() const {
    return glCheckNamedFramebufferStatus(id(), GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}

void FBOData::clear_color(int draw_buffer, float r, float g, float b, float a) {
    const float color[] = {r, g, b, a};
    glClearNamedFramebufferfv(id(), GL_COLOR, draw_buffer, color);
}

void FBOData::clear_depth() {
    const float depth = 1.0f;
    glClearNamedFramebufferfv(id(), GL_DEPTH, 0, &depth);
}

const TextureData* FBOData::attachment(GLenum attachment) const {
    const auto it = attachments_.find(attachment);
    return it == attachments_.end() ? nullptr : it->second.get();
}

void FBOData::update_draw_buffers() {
    std::vector<GLenum> buffers;
    for (const auto& [attachment, texture] : attachments_) {
        if (attachment >= GL_COLOR_ATTACHMENT0 && attachment <= GL_COLOR_ATTACHMENT31) {
            buffers.push_back(attachment);
        }
    }
    glNamedFramebufferDrawBuffers(id(), static_cast<GLsizei>(buffers.size()), buffers.data());
}
