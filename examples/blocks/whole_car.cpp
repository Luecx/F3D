#include "whole_car.h"

#include "car_mesh.h"
#include "car_shape.h"
#include "mesh_builder.h"

namespace {

void append(MeshBuilder& builder, const MeshGeometry& part, const Vec3f& position) {
    std::vector<std::uint32_t> vertices;
    for (std::size_t i = 0; i < part.positions.size(); ++i) {
        builder.set_slot(part.slot_names[part.slots[i]]);
        vertices.push_back(builder.add_vertex(part.positions[i] + position, part.normals[i], part.uvs[i]));
    }
    for (std::size_t slot = 0; slot < part.slot_indices.size(); ++slot) {
        const auto& indices = part.slot_indices[slot];
        builder.set_slot(part.slot_names[slot]);
        for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
            builder.add_triangle(vertices[indices[i]], vertices[indices[i + 1]], vertices[indices[i + 2]]);
        }
    }
}

}    // namespace

MeshGeometry create_whole_car() {
    constexpr float SPRING = 0.6f * CarShape::TRAVEL;    // how far the springs are extended
    const Vec3f     center {0.0f, CarShape::WHEEL_RADIUS + SPRING - CarShape::mounts()[0][1], 0.0f};

    MeshBuilder     builder;
    append(builder, create_car_body(), center);
    for (const Vec3f& mount : CarShape::mounts()) {
        append(builder, create_wheel(), center + mount - Vec3f {0.0f, SPRING, 0.0f});
    }
    return builder.finish();
}
