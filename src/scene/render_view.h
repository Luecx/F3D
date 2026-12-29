#pragma once

#include "../views/view.h"
#include "camera_view.h"

/** @brief A View together with the camera that draws it in this frame. */
struct RenderView {
    View*      view {nullptr};
    CameraView camera;
};
