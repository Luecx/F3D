#include "valley_mesh.h"

#include "mesh_builder.h"

#include <algorithm>
#include <cmath>

MeshGeometry create_ground(const RiverValley& valley, float min_x, float min_z, float size, float spacing) {
    constexpr float BORDER = 1.5f;
    const int       cells  = std::max(1, static_cast<int>(std::lround(size / spacing)));

    MeshBuilder     builder;
    builder.set_slot("Ground");
    // One more row on every side for the border
    for (int row = -1; row <= cells + 1; ++row) {
        for (int column = -1; column <= cells + 1; ++column) {
            const int   inner_row    = std::clamp(row, 0, cells);
            const int   inner_column = std::clamp(column, 0, cells);
            const float x            = min_x + size * static_cast<float>(inner_column) / static_cast<float>(cells);
            const float z            = min_z + size * static_cast<float>(inner_row) / static_cast<float>(cells);
            Vec3f       position     = valley.ground(x, z);
            if (row != inner_row || column != inner_column) {
                position[1] -= BORDER;
            }
            builder.add_vertex(position, valley.normal(x, z), Vec2f {x, z});
        }
    }
    const auto width = static_cast<std::uint32_t>(cells + 3);
    for (std::uint32_t row = 0; row + 1 < width; ++row) {
        for (std::uint32_t column = 0; column + 1 < width; ++column) {
            const std::uint32_t corner = row * width + column;
            builder.add_quad(corner, corner + width, corner + width + 1, corner + 1);
        }
    }
    return builder.finish();
}

MeshGeometry create_water(const RiverValley& valley) {
    constexpr float STEP    = 1.0f;
    constexpr float MARGIN  = 6.0f;    // the ground hides what is too wide
    constexpr int   COLUMNS = 8;

    MeshBuilder     builder;
    builder.set_slot("Water");
    std::uint32_t last  = 0;
    float         along = 0.0f;
    for (float z = -RiverValley::EXTENT; z <= RiverValley::EXTENT; z += STEP) {
        const float slope = valley.center(z + 0.5f) - valley.center(z - 0.5f);
        const float scale = std::sqrt(1.0f + slope * slope);
        const float reach = valley.half_width(z) + MARGIN;
        along += scale * STEP;
        std::uint32_t first = 0;
        for (int i = 0; i <= COLUMNS; ++i) {
            const float across = reach * (2.0f * static_cast<float>(i) / COLUMNS - 1.0f);
            const Vec3f position {valley.center(z) + across / scale, RiverValley::WATER_LEVEL, z - across * slope / scale};
            const auto  vertex = builder.add_vertex(position, Vec3f {0.0f, 1.0f, 0.0f}, Vec2f {across, along});
            first              = i == 0 ? vertex : first;
        }
        for (std::uint32_t i = 0; z > -RiverValley::EXTENT && i < COLUMNS; ++i) {
            builder.add_quad(last + i, first + i, first + i + 1, last + i + 1);
        }
        last = first;
    }
    return builder.finish();
}
