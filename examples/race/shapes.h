#pragma once

#include "loft_section.h"
#include "math/mat.h"
#include "mesh_builder.h"
#include "pose.h"

#include <vector>

/// Adds a box in the current slot of the builder. @p half_size are the lengths along the axes of the pose.
void add_box(MeshBuilder& builder, const Pose& pose, const Vec3f& half_size);
void add_box(MeshBuilder& builder, const Vec3f& center, const Vec3f& half_size);

/// Adds a rectangle that is seen from the side its pose looks away from, so the z axis points to the viewer.
void add_panel(MeshBuilder& builder, const Pose& pose, const Vec2f& half_size);

/// Adds a smooth body through all sections, which are ordered from the front (smallest z) to the back.
void add_loft(MeshBuilder& builder, const std::vector<LoftSection>& sections, int sides);

/// Adds a body that is round around the x axis.
/// @param profile Pairs of x and radius. x grows, seen from outside the surface is on the side of larger radii.
void add_lathe(MeshBuilder& builder, const std::vector<Vec2f>& profile, int sides);
