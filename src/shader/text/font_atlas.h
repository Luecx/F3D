#pragma once

/**
 * @brief Layout of the font image. Same numbers as in tools/generate_font.py.
 *
 * All characters have the same size and lie in a grid, from the space to the end of Latin-1.
 */
struct FontAtlas {
    static constexpr int FIRST_CHARACTER = 32;
    static constexpr int CHARACTERS      = 224;
    static constexpr int COLUMNS         = 16;
    static constexpr int ROWS            = CHARACTERS / COLUMNS;
    static constexpr int WIDTH           = 24;    ///< Distance between two characters in pixels of the image.
    static constexpr int HEIGHT          = 48;    ///< Distance between two lines.
    static constexpr int SPREAD          = 6;     ///< Space around each character, holds its outline.
};
