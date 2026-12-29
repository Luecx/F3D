#include "render_scene.h"

void RenderScene::set_viewer(const Vec3f& position) {
    for (RenderItem& item : items) {
        const float distance = item.bounds.distance(position);
        item.in_range        = distance >= item.min_distance && distance < item.max_distance;
    }
}
