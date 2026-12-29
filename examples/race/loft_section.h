#pragma once

/** @brief One cross section of a body that is pulled along the z axis. */
struct LoftSection {
    float z;
    float x;    ///< Center
    float y;
    float half_width;
    float half_height;
    float edge {2.0f};    ///< 2 is an ellipse, larger values are closer to a rectangle.
};
