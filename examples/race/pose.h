#pragma once

#include "math/mat.h"

/** @brief Position and orientation of something rigid. The columns of the rotation are its right, up and back axis. */
struct Pose {
    Vec3f position {0.0f, 0.0f, 0.0f};
    Mat3f rotation = Mat3f::eye();

    Vec3f right() const {
        return axis(0);
    }
    Vec3f up() const {
        return axis(1);
    }
    Vec3f forward() const {
        return -axis(2);
    }

    Vec3f direction_to_world(const Vec3f& local) const {
        return rotation.matmul(local);
    }
    Vec3f to_world(const Vec3f& local) const {
        return position + direction_to_world(local);
    }
    Vec3f to_local(const Vec3f& world) const {
        const Vec3f offset = world - position;
        return Vec3f {offset.dot(axis(0)), offset.dot(axis(1)), offset.dot(axis(2))};
    }

    /// This pose after @p local, which is relative to it.
    Pose  combined(const Pose& local) const;

    Mat4f matrix() const;

    /// @param forward Is kept, @p up only roughly.
    static Pose looking(const Vec3f& position, const Vec3f& forward, const Vec3f& up);

    /// Turned to the left around the vertical axis. The angle is in radians.
    static Pose turned(const Vec3f& position, float yaw);

    /// Between two poses that are close to each other, @p t is 0 to 1.
    static Pose between(const Pose& a, const Pose& b, float t);

    private:
    Vec3f axis(int column) const {
        return Vec3f {rotation(0, column), rotation(1, column), rotation(2, column)};
    }
};
