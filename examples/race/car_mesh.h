#pragma once

#include "resources/mesh_geometry.h"

/// The car without its wheels, relative to its center of mass. Slots: Paint, Stripe, Carbon, Glass, Light
MeshGeometry create_car_body();

/// A wheel around the x axis. Slots: Rubber, Rim
MeshGeometry create_wheel();
