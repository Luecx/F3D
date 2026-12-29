#pragma once

#include "render_scene.h"

#include <vector>

/// All views with a display that the camera sees, or that another visible view sees.
std::vector<RenderView> visible_views(const RenderScene& scene, const CameraView& camera);
