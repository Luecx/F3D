#pragma once

#include "../gldata/ssbo_data.h"
#include "camera_view.h"
#include "render_scene.h"

/** @brief Buffer with the camera and all lights. Shared by all shaders of a frame. */
class FrameData {
    public:
    static constexpr GLuint BINDING = 1;

    void                    upload(const CameraView& camera, const RenderScene& scene);
    void                    bind() const {
        buffer_.bind(BINDING);
    }

    private:
    SSBOData buffer_;
};
