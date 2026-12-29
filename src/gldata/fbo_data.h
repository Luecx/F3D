#pragma once

#include "gl_data.h"
#include "texture_data.h"

#include <map>

/**
 * @brief Framebuffer that draws into textures. Keeps its attachments alive.
 *
 * Creates images of the given formats itself and replaces them in resize(). Other textures can be attached, too.
 */
class FBOData : public GLData {
    public:
    /// Attachment points and the internal formats of their images.
    using Formats = std::map<GLenum, GLenum>;

    FBOData();

    /// The images do not exist until the first resize().
    explicit FBOData(Formats formats);

    /// Directs the following draw calls to the whole area of this framebuffer.
    void bind() const override;

    /// Binds the framebuffer of the window.
    void unbind() const override;

    /// Attaches a texture. A previous texture at the same attachment point is released.
    void attach(GLenum attachment, TextureData::SPtr texture);

    /// Attaches the same texture that another framebuffer uses. Has to be repeated after that one was resized.
    void share_attachment(GLenum attachment, const FBOData& owner);

    /// Creates the images again if the size changed. Logs and returns false if the framebuffer cannot be used.
    bool resize(int width, int height);

    /// Selects the face of a cube map that the next draw calls write to.
    void select_cube_face(GLenum attachment, int face);

    bool is_complete() const;

    /// Both bind the framebuffer: Intel's Windows driver ignores glClearNamedFramebufferfv in some cases.
    void clear_color(int draw_buffer, float r, float g, float b, float a);
    void clear_depth();

    /// Copies the first color image and the depth to a framebuffer with the same size and formats. Binds that one.
    void copy_to(const FBOData& target) const;

    /// The texture at an attachment point or nullptr.
    const TextureData* attachment(GLenum attachment) const;

    int width() const {
        return width_;
    }
    int height() const {
        return height_;
    }

    protected:
    /// For framebuffers that OpenGL created.
    FBOData(GLuint id, Deleter deleter);

    void set_size(int width, int height);

    private:
    void                                detach(GLenum attachment);
    void                                update_draw_buffers();

    Formats                             formats_;
    std::map<GLenum, TextureData::SPtr> attachments_;
    int                                 width_ {0};
    int                                 height_ {0};
    bool                                usable_ {false};    ///< Whether the current attachments were found to be complete.
};
