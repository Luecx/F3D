// Filmic curve (fit of the ACES curve by Krzysztof Narkowicz). Maps all brightnesses to 0..1.
const float TONE_A = 2.51;
const float TONE_B = 0.03;
const float TONE_C = 2.43;
const float TONE_D = 0.59;
const float TONE_E = 0.14;

vec3 tonemap(vec3 color) {
    return clamp(color * (TONE_A * color + TONE_B) / (color * (TONE_C * color + TONE_D) + TONE_E), 0.0, 1.0);
}

// For colors that should reach the screen unchanged although the whole image is tonemapped.
vec3 inverse_tonemap(vec3 color) {
    // Solves the quadratic equation of tonemap() for its input.
    vec3 y = clamp(color, vec3(0.0), vec3(0.999));
    vec3 a = TONE_A - TONE_C * y;
    vec3 b = TONE_B - TONE_D * y;
    vec3 c = -TONE_E * y;
    return (-b + sqrt(max(b * b - 4.0 * a * c, 0.0))) / (2.0 * a);
}
