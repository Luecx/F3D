#include "visible_views.h"

#include "../math/frustum.h"

#include <algorithm>

std::vector<RenderView> visible_views(const RenderScene& scene, const CameraView& camera) {
    std::vector<RenderView> visible;
    const auto              add_views_of = [&](const CameraView& observer) {
        const Frustum frustum(observer.view_projection);
        const Vec4f   position {observer.position[0], observer.position[1], observer.position[2], 1.0f};
        for (const RenderView& candidate : scene.views) {
            const auto shows = [&](const RenderItem& item) {
                return item.view == candidate.view && frustum.intersects(item.bounds) && (!item.front || item.front->dot(position) > 0.0f);
            };
            const auto known = [&](const RenderView& other) { return other.view == candidate.view; };
            if (std::none_of(visible.begin(), visible.end(), known) && std::any_of(scene.items.begin(), scene.items.end(), shows)) {
                visible.push_back(candidate);
            }
        }
    };
    add_views_of(camera);
    for (std::size_t i = 0; i < visible.size(); ++i) {
        const CameraView observer = visible[i].camera;    // a copy, because the list grows
        add_views_of(observer);
    }
    return visible;
}
