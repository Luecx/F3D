#pragma once

#include "gl_data.h"
#include "texture_data.h"

#include <map>

/** @brief Framebuffer that draws into textures. Keeps its attachments alive. */
class FBOData : public GLData {
    public:
    FBOData();

    void bind() const override;

    /// Binds the framebuffer of the window.
    void unbind() const override;

    /// Attaches a texture. A previous texture at the same attachment point is released.
    void attach(GLenum attachment, TextureData::SPtr texture);

    /// Selects the face of a cube map that the next draw calls write to.
    void select_cube_face(GLenum attachment, int face);

    bool is_complete() const;

    /// Both bind the framebuffer: Intel's Windows driver ignores glClearNamedFramebufferfv in some cases.
    void clear_color(int draw_buffer, float r, float g, float b, float a);
    void clear_depth();

    /// The texture at an attachment point or nullptr.
    const TextureData* attachment(GLenum attachment) const;

    private:
    void                                update_draw_buffers();

    std::map<GLenum, TextureData::SPtr> attachments_;
};
