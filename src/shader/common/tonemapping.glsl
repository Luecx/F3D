// Reinhard. Maps all brightnesses to 0..1.
vec3 tonemap(vec3 color) {
    return color / (color + vec3(1.0));
}

// For colors that should reach the screen unchanged although the whole image is tonemapped.
vec3 inverse_tonemap(vec3 color) {
    vec3 limited = clamp(color, vec3(0.0), vec3(0.999));
    return limited / (vec3(1.0) - limited);
}
