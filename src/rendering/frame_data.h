#pragma once

#include "../gldata/ssbo_data.h"
#include "camera_view.h"
#include "environment.h"
#include "render_scene.h"

/** @brief Buffer with the camera, the environment and all lights. Shared by all shaders of a frame. */
class FrameData {
    public:
    static constexpr GLuint BINDING = 1;

    void                    upload(const CameraView& camera, const RenderScene& scene, const Environment& environment, float time, bool wireframe);
    void                    bind() const {
        buffer_.bind(BINDING);
    }

    private:
    SSBOData buffer_;
};
