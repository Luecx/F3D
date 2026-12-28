#pragma once

#include "../ecs/ecs.h"
#include "mat.h"

#include <vector>

/**
 * @brief Position, rotation (Euler angles in degrees) and scale of lights and cameras.
 *
 * Transformations can be nested through parent and child entities.
 */
class Transformation : public ecs::ComponentOf<Transformation> {
    public:
    // construction
    Transformation(const Vec3f& position = {0, 0, 0}, const Vec3f& rotation = {0, 0, 0}, const Vec3f& scale = {1, 1, 1});

    // setters to local fields in snake_case
    void set_position(const Vec3f& position);
    void set_rotation(const Vec3f& rotation);
    void set_scale(const Vec3f& scale);

    // local and global position
    Vec3f                 local_position() const;
    Vec3f                 local_rotation() const;
    Vec3f                 local_xaxis();
    Vec3f                 local_yaxis();
    Vec3f                 local_zaxis();
    Vec3f                 global_position() const;
    Vec3f                 global_xaxis() const;
    Vec3f                 global_yaxis() const;
    Vec3f                 global_zaxis() const;

    const Mat4f&          local_matrix();
    const Mat4f&          global_matrix();
    const Mat4f&          global_matrix() const;

    void                  set_from_matrix(const Mat4f& matrix);
    static Transformation from_matrix(const Mat4f& matrix);

    void                  set_look_at(const Vec3f& position, const Vec3f& target, const Vec3f& up = {0.0f, 1.0f, 0.0f});
    static Transformation look_at(const Vec3f& position, const Vec3f& target, const Vec3f& up = {0.0f, 1.0f, 0.0f});

    void                  set_outdated();

    void                  update();

    // managing parenting relationships
    bool                       remove_parent();
    bool                       set_parent(ecs::EntityID parentID);
    bool                       add_child(ecs::EntityID childID);
    bool                       remove_child(ecs::EntityID childID);
    std::vector<ecs::EntityID> get_children();

    /// Detaches the component from its parent and children. Children keep their local transformation.
    void component_removed() override;

    private:
    Vec3f                      position_ {0, 0, 0};
    Vec3f                      rotation_ {0, 0, 0};
    Vec3f                      scale_ {1, 1, 1};

    Mat4f                      local_transformation_ {Mat4f::eye()};
    Mat4f                      global_transformation_ {Mat4f::eye()};

    ecs::EntityID              parent_;
    std::vector<ecs::EntityID> children_;

    bool                       outdated_ = true;
};
