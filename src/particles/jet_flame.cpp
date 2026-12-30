#include "jet_flame.h"

void JetFlame::update(const Transformation& transform) {
    position_        = transform.global_position();
    world_direction_ = (transform.global_xaxis() * direction[0] + transform.global_yaxis() * direction[1] + transform.global_zaxis() * direction[2]).normalised();
}
