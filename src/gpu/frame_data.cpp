#include "frame_data.h"

#include "gpu_frame.h"

namespace {

template<typename GpuLight, typename Light>
std::int32_t copy_lights(const std::vector<Light*>& lights, GpuLight* target) {
    for (std::size_t i = 0; i < lights.size(); ++i) {
        target[i] = GpuLight(*lights[i]);
    }
    return static_cast<std::int32_t>(lights.size());
}

}    // namespace

void FrameData::upload(const CameraView& camera, const RenderScene& scene, const Environment& environment, float time, bool wireframe, std::uint64_t ambient_occlusion) {
    GpuFrame frame;
    frame.view_projection         = camera.view_projection;
    frame.inverse_view_projection = camera.view_projection.inverse();
    frame.camera_position         = camera.position;
    frame.time                    = time;
    frame.wireframe               = wireframe ? 1 : 0;
    frame.ambient_occlusion       = ambient_occlusion;
    frame.environment             = GpuEnvironment(environment);
    frame.directional_light_count = copy_lights(scene.directional_lights, frame.directional_lights);
    frame.spot_light_count        = copy_lights(scene.spot_lights, frame.spot_lights);
    frame.point_light_count       = copy_lights(scene.point_lights, frame.point_lights);
    buffer_.set_data(&frame, sizeof(frame), GL_DYNAMIC_DRAW);
}
