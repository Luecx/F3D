#include "point_light.h"

void PointLight::update(const Transformation& transform) {
    constexpr float NEAR_PLANE = 0.1f;

    position_                  = transform.global_position();
    ShadowMap::update(shadow_map_, casts_shadows, TextureType::TEX_CUBE_MAP, shadow_resolution);
    if (!casts_shadows) {
        return;
    }

    // Directions and up vectors in the order and orientation of the cube map faces in OpenGL.
    static const Vec3f DIRECTIONS[FACE_COUNT] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    static const Vec3f UP_VECTORS[FACE_COUNT] = {{0, -1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {0, -1, 0}, {0, -1, 0}};

    const Mat4f        projection             = Mat4f().view_perspective(90.0f, 1.0f, NEAR_PLANE, radius);
    for (std::size_t face = 0; face < FACE_COUNT; ++face) {
        view_projections_[face] = projection.matmul(Mat4f().view_look_at(position_, position_ + DIRECTIONS[face], UP_VECTORS[face]));
    }
}
