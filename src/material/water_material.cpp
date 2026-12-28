#include "water_material.h"

void WaterMaterial::set_absorption(const Vec3f& absorption) {
    absorption_ = absorption;
    mark_changed();
}

void WaterMaterial::set_scatter_color(const Vec3f& color) {
    scatter_color_ = color;
    mark_changed();
}

void WaterMaterial::set_wave_strength(float strength) {
    wave_strength_ = strength;
    mark_changed();
}

void WaterMaterial::set_wave_length(float length) {
    wave_length_ = length;
    mark_changed();
}

void WaterMaterial::set_flow_speed(float speed) {
    flow_speed_ = speed;
    mark_changed();
}

void WaterMaterial::set_foam(float foam) {
    foam_ = foam;
    mark_changed();
}
