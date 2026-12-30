#include "render_scene.h"

#include <algorithm>

void RenderScene::set_viewer(const Vec3f& position) {
    for (RenderItem& item : items) {
        const float distance = item.bounds.distance(position);
        item.in_range        = distance >= item.min_distance && distance < item.max_distance;
    }
    std::sort(flames.begin(), flames.end(), [&](const Flame& a, const Flame& b) { return (a.position - position).length() > (b.position - position).length(); });
}
