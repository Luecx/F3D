#pragma once

#include "../../math/mat.h"

#include <string>

/** @brief Text at a fixed place in the window. */
struct Text {
    std::string content;                        ///< UTF-8 with the characters of Latin-1. A line break starts a new line.
    Vec2f       position {0.0f, 0.0f};          ///< Upper left corner in pixels, from the upper left corner of the window.
    float       size {20.0f};                   ///< Height of a line in pixels. Every character is half as wide.
    Vec4f       color {1.0f, 1.0f, 1.0f, 1.0f};    ///< As it appears on the screen, with alpha.
    Vec4f       background {0.0f, 0.0f, 0.0f, 0.0f};    ///< Fills the area of all characters, also of spaces.
};
