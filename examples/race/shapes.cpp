#include "shapes.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float TWO_PI = 6.2831853f;

Vec3f           point_on(const LoftSection& section, float angle) {
    const auto rounded = [&](float value) { return std::copysign(std::pow(std::abs(value), 2.0f / section.edge), value); };
    return Vec3f {section.x + section.half_width * rounded(std::cos(angle)), section.y + section.half_height * rounded(std::sin(angle)), section.z};
}

}    // namespace

void add_box(MeshBuilder& builder, const Pose& pose, const Vec3f& half_size) {
    for (int axis = 0; axis < 3; ++axis) {
        for (const float side : {-1.0f, 1.0f}) {
            Vec3f normal {0.0f, 0.0f, 0.0f};
            Vec3f u {0.0f, 0.0f, 0.0f};
            normal[axis]          = side;
            u[(axis + 1) % 3]     = 1.0f;
            const Vec3f         v = normal.cross(u);
            const Vec3f         center = normal * half_size;
            std::uint32_t       first  = 0;
            constexpr float     CORNERS[4][2] = {{-1.0f, -1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f}, {-1.0f, 1.0f}};
            for (int i = 0; i < 4; ++i) {
                const Vec3f place  = center + u * half_size * CORNERS[i][0] + v * half_size * CORNERS[i][1];
                const auto  vertex = builder.add_vertex(pose.to_world(place), pose.direction_to_world(normal), Vec2f {CORNERS[i][0] * 0.5f + 0.5f, CORNERS[i][1] * 0.5f + 0.5f});
                first              = i == 0 ? vertex : first;
            }
            builder.add_quad(first, first + 1, first + 2, first + 3);
        }
    }
}

void add_box(MeshBuilder& builder, const Vec3f& center, const Vec3f& half_size) {
    Pose pose;
    pose.position = center;
    add_box(builder, pose, half_size);
}

void add_panel(MeshBuilder& builder, const Pose& pose, const Vec2f& half_size) {
    const Vec3f normal = -pose.forward();
    const auto  a      = builder.add_vertex(pose.to_world({-half_size[0], -half_size[1], 0.0f}), normal, Vec2f {0.0f, 0.0f});
    const auto  b      = builder.add_vertex(pose.to_world({half_size[0], -half_size[1], 0.0f}), normal, Vec2f {1.0f, 0.0f});
    const auto  c      = builder.add_vertex(pose.to_world({half_size[0], half_size[1], 0.0f}), normal, Vec2f {1.0f, 1.0f});
    const auto  d      = builder.add_vertex(pose.to_world({-half_size[0], half_size[1], 0.0f}), normal, Vec2f {0.0f, 1.0f});
    builder.add_quad(a, b, c, d);
}

void add_loft(MeshBuilder& builder, const std::vector<LoftSection>& sections, int sides) {
    const std::size_t count = sections.size();
    std::uint32_t     last  = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const LoftSection& before = sections[i > 0 ? i - 1 : 0];
        const LoftSection& after  = sections[std::min(i + 1, count - 1)];
        std::uint32_t      first  = 0;
        for (int j = 0; j <= sides; ++j) {
            const float angle   = TWO_PI * static_cast<float>(j) / static_cast<float>(sides);
            const Vec3f around  = point_on(sections[i], angle + 0.12f) - point_on(sections[i], angle - 0.12f);
            const Vec3f along   = point_on(after, angle) - point_on(before, angle);
            Vec3f       normal  = around.cross(along);
            normal              = normal.length() > 1e-7f ? normal.normalised() : Vec3f {0.0f, 1.0f, 0.0f};
            const auto vertex   = builder.add_vertex(point_on(sections[i], angle), normal, Vec2f {static_cast<float>(j) / static_cast<float>(sides), sections[i].z});
            first               = j == 0 ? vertex : first;
        }
        for (int j = 0; i > 0 && j < sides; ++j) {
            const auto k = static_cast<std::uint32_t>(j);
            builder.add_quad(last + k, last + k + 1, first + k + 1, first + k);
        }
        last = first;
    }
    // Flat ends
    for (const std::size_t end : {std::size_t {0}, count - 1}) {
        const LoftSection& section = sections[end];
        const Vec3f        normal {0.0f, 0.0f, end == 0 ? -1.0f : 1.0f};
        const auto         center = builder.add_vertex(Vec3f {section.x, section.y, section.z}, normal, Vec2f {0.0f, 0.0f});
        for (int j = 0; j <= sides; ++j) {
            const auto vertex = builder.add_vertex(point_on(section, TWO_PI * static_cast<float>(j) / static_cast<float>(sides)), normal, Vec2f {0.0f, 0.0f});
            if (j > 0) {
                end == 0 ? builder.add_triangle(center, vertex, vertex - 1) : builder.add_triangle(center, vertex - 1, vertex);
            }
        }
    }
}

void add_lathe(MeshBuilder& builder, const std::vector<Vec2f>& profile, int sides) {
    for (std::size_t i = 0; i + 1 < profile.size(); ++i) {
        const Vec2f   direction = (profile[i + 1] - profile[i]).normalised();
        std::uint32_t last      = 0;
        for (int j = 0; j <= sides; ++j) {
            const float angle = TWO_PI * static_cast<float>(j) / static_cast<float>(sides);
            const Vec3f outwards {0.0f, std::cos(angle), std::sin(angle)};
            const Vec3f normal = (outwards * direction[0] - Vec3f {direction[1], 0.0f, 0.0f}).normalised();
            const auto  place  = [&](const Vec2f& point) { return Vec3f {point[0], 0.0f, 0.0f} + outwards * point[1]; };
            const auto  a      = builder.add_vertex(place(profile[i]), normal, Vec2f {static_cast<float>(j) / static_cast<float>(sides), 0.0f});
            builder.add_vertex(place(profile[i + 1]), normal, Vec2f {static_cast<float>(j) / static_cast<float>(sides), 1.0f});
            if (j > 0) {
                builder.add_quad(last, a, a + 1, last + 1);
            }
            last = a;
        }
    }
}
