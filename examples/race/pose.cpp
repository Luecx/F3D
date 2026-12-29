#include "pose.h"

Pose Pose::combined(const Pose& local) const {
    return Pose {to_world(local.position), rotation.matmul(local.rotation)};
}

Mat4f Pose::matrix() const {
    Mat4f result = Mat4f::eye();
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            result(row, column) = rotation(row, column);
        }
        result(row, 3) = position[row];
    }
    return result;
}

Pose Pose::looking(const Vec3f& position, const Vec3f& forward, const Vec3f& up) {
    const Vec3f back  = -forward.normalised();
    const Vec3f right = up.cross(back).normalised();
    const Vec3f above = back.cross(right);
    Pose        pose;
    pose.position = position;
    for (int row = 0; row < 3; ++row) {
        pose.rotation(row, 0) = right[row];
        pose.rotation(row, 1) = above[row];
        pose.rotation(row, 2) = back[row];
    }
    return pose;
}

Pose Pose::turned(const Vec3f& position, float yaw) {
    return Pose {position, Mat3f::rot_y(yaw)};
}

Pose Pose::between(const Pose& a, const Pose& b, float t) {
    return looking(a.position + (b.position - a.position) * t, a.forward() + (b.forward() - a.forward()) * t, a.up() + (b.up() - a.up()) * t);
}
