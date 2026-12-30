#include "shield_material.h"

void ShieldMaterial::set_color(const Vec3f& color) {
    color_ = color;
    mark_changed();
}

void ShieldMaterial::set_intensity(float intensity) {
    intensity_ = intensity;
    mark_changed();
}

void ShieldMaterial::set_pattern(float pattern) {
    pattern_ = pattern;
    mark_changed();
}

void ShieldMaterial::set_line_width(float line_width) {
    line_width_ = line_width;
    mark_changed();
}

void ShieldMaterial::set_distortion(float distortion) {
    distortion_ = distortion;
    mark_changed();
}

void ShieldMaterial::set_wave_speed(float wave_speed) {
    wave_speed_ = wave_speed;
    mark_changed();
}

void ShieldMaterial::set_cell_size(float cell_size) {
    cell_size_ = cell_size;
    mark_changed();
}

void ShieldMaterial::set_offset(float offset) {
    offset_ = offset;
    mark_changed();
}
