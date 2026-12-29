#include "fbo_data.h"

#include "../logging/logging.h"
#include "gl_error.h"

#include <cassert>
#include <memory>
#include <string>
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
    : FBOData(Formats {}) {}

FBOData::FBOData(Formats formats)
    : GLData(create_framebuffer(), delete_framebuffer)
    , formats_(std::move(formats)) {}

FBOData::FBOData(GLuint id, Deleter deleter)
    : GLData(id, deleter) {}

void FBOData::set_size(int width, int height) {
    width_  = width;
    height_ = height;
}

void FBOData::bind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, id());
    glViewport(0, 0, width_, height_);
}

void FBOData::unbind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void FBOData::attach(GLenum attachment, TextureData::SPtr texture) {
    assert(valid());    // the framebuffer of the window has no attachments
    glNamedFramebufferTexture(id(), attachment, texture->id(), 0);
    set_size(texture->specification().width, texture->specification().height);
    attachments_[attachment] = std::move(texture);
    usable_                  = false;
    update_draw_buffers();
    GL_ERROR_CHECK();
}

void FBOData::share_attachment(GLenum attachment, const FBOData& owner) {
    const auto& texture  = owner.attachments_.at(attachment);
    const auto  existing = attachments_.find(attachment);
    if (existing == attachments_.end() || existing->second != texture) {
        attach(attachment, texture);
    }
}

bool FBOData::resize(int width, int height) {
    for (const auto& [attachment, format] : formats_) {
        const TextureData* image = this->attachment(attachment);
        if (!image || image->specification().width != width || image->specification().height != height) {
            attach(attachment, std::make_shared<TextureData>(TextureSpecification::render_target(TextureType::TEX_2D, width, height, format)));
        }
    }
    if (!usable_) {
        usable_ = is_complete();
        if (!usable_) {
            logging::log(logging::RENDER, logging::ERROR, "Failed to create a framebuffer with " + std::to_string(width) + " x " + std::to_string(height) + " pixels");
            for (const auto& [attachment, format] : formats_) {
                detach(attachment);    // so that the next call tries it again
            }
        }
    }
    return usable_;
}

void FBOData::detach(GLenum attachment) {
    glNamedFramebufferTexture(id(), attachment, 0, 0);
    attachments_.erase(attachment);
    update_draw_buffers();
}

void FBOData::select_cube_face(GLenum attachment, int face) {
    glNamedFramebufferTextureLayer(id(), attachment, attachments_.at(attachment)->id(), 0, face);
}

bool FBOData::is_complete() const {
    return glCheckNamedFramebufferStatus(id(), GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}

void FBOData::clear_color(int draw_buffer, float r, float g, float b, float a) {
    const float color[] = {r, g, b, a};
    bind();
    glClearBufferfv(GL_COLOR, draw_buffer, color);
}

void FBOData::clear_depth() {
    const float depth = 1.0f;
    bind();
    glClearBufferfv(GL_DEPTH, 0, &depth);
}

void FBOData::copy_to(const FBOData& target) const {
    assert(target.width_ == width_ && target.height_ == height_);
    target.bind();
    glBindFramebuffer(GL_READ_FRAMEBUFFER, id());
    glBlitFramebuffer(0, 0, width_, height_, 0, 0, width_, height_, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    target.bind();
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
