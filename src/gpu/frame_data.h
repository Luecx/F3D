#pragma once

#include "../gldata/ssbo_data.h"
#include "../scene/camera_view.h"
#include "../scene/environment.h"
#include "../scene/render_scene.h"

#include <cstdint>

/** @brief Buffer with the camera, the environment and all lights. Shared by all shaders of a frame. */
class FrameData {
    public:
    static constexpr GLuint BINDING = 1;

    /// @param ambient_occlusion Handle of the image or 0.
    void                    upload(const CameraView& camera, const RenderScene& scene, const Environment& environment, float time, bool wireframe, std::uint64_t ambient_occlusion);
    void                    bind() const {
        buffer_.bind(BINDING);
    }

    private:
    SSBOData buffer_;
};
