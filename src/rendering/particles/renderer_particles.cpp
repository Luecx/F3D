#include "renderer_particles.h"

#include "../../gldata/gl_state.h"
#include "../../resources/draw_count.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace {

/// From the farthest to the closest. Fire comes after the smoke of the same place, otherwise it would disappear in it.
std::vector<ParticleEmitter*> sorted(std::vector<ParticleEmitter*> emitters, const Vec3f& camera_position) {
    std::stable_sort(emitters.begin(), emitters.end(), [&camera_position](const ParticleEmitter* a, const ParticleEmitter* b) {
        const Vec3f to_a = a->position() - camera_position;
        const Vec3f to_b = b->position() - camera_position;
        const float difference = to_a.dot(to_a) - to_b.dot(to_b);
        return difference != 0.0f ? difference > 0.0f : a->settings.coverage > b->settings.coverage;
    });
    return emitters;
}

}    // namespace

bool RendererParticles::init(const std::filesystem::path& shader_directory, bool for_reflection) {
    for_reflection_ = for_reflection;
    return shader_.init(shader_directory, for_reflection);
}

void RendererParticles::render(const RenderScene& scene, const Vec3f& camera_position, FBOData& target) {
    if (scene.particle_emitters.empty()) {
        return;
    }
    shader_.start();
    if (for_reflection_) {
        target.bind();
    } else {
        color_fbo_.share_attachment(GL_COLOR_ATTACHMENT0, target);
        color_fbo_.bind();
        shader_.load_scene_depth(*target.attachment(GL_DEPTH_ATTACHMENT));
    }
    GLState::set_depth_test(for_reflection_);
    GLState::set_depth_write(false);
    GLState::set_face_culling(false);
    GLState::enable_premultiplied_blending();

    for (ParticleEmitter* emitter : sorted(scene.particle_emitters, camera_position)) {
        const int count = emitter->slots().capacity();
        emitter->bind();
        shader_.load_oldest_slot(emitter->slots().oldest());
        vao_.draw_quads(count);
        profiler_.add(DrawCount {1, 2 * static_cast<std::uint64_t>(count)});
    }
    shader_.stop();

    GLState::disable_blending();
    GLState::set_depth_write(true);
}
