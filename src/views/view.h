#pragma once

#include "../ecs/ecs.h"
#include "view_images.h"

#include <memory>

/**
 * @brief An image of the scene that is drawn every frame and shown by all entities with a Display.
 *
 * What it shows follows from the other components of the entity: a camera with a Transformation, or a Portal.
 *
 * The image may contain surfaces that show it, there it is one frame older. It costs as much as another window of its
 * size. While no camera or other view sees it, it is not drawn. Mirrors do not count.
 */
class View : public ecs::ComponentOf<View> {
    public:
    explicit View(int width = 1024, int height = 576)
        : width(width)
        , height(height) {}

    // The pixels should be square on the surface that shows the image.
    int  width;
    int  height;

    /// Prepares the images for the next frame.
    void update();

    /// The images or nullptr before the first update().
    ViewImages* images() const {
        return images_.get();
    }

    private:
    std::unique_ptr<ViewImages> images_;
};
