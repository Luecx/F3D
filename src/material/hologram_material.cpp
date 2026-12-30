#include "hologram_material.h"

void HologramMaterial::set_color(const Vec3f& color) {
    color_ = color;
    mark_changed();
}

void HologramMaterial::set_intensity(float intensity) {
    intensity_ = intensity;
    mark_changed();
}

void HologramMaterial::set_coverage(float coverage) {
    coverage_ = coverage;
    mark_changed();
}

void HologramMaterial::set_line_distance(float line_distance) {
    line_distance_ = line_distance;
    mark_changed();
}

void HologramMaterial::set_flicker(float flicker) {
    flicker_ = flicker;
    mark_changed();
}

void HologramMaterial::set_glitch(float glitch) {
    glitch_ = glitch;
    mark_changed();
}
