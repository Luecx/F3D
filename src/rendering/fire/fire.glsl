// Mirrors GpuFire in gpu/gpu_fire.h
struct Fire {
    vec3  position;
    float height;
    vec3  lean;
    float radius;
    float speed;
    float turbulence;
    float intensity;
    float foot; // width at the bottom relative to a fire on the ground
};

layout(std430, binding = FIRE_BINDING) readonly buffer FireBuffer {
    Fire fires[];
};

const int SMALL_SHEETS = 2;

// One of the many flames of a burning object. They only get a rectangle instead of a box, which has fewer empty pixels.
bool is_small(Fire fire) {
    return fire.foot < 1.0;
}

// The sheets with the flames always face the viewer, but they only tilt half as much, because flames stand upright.
// to is the way from the camera to the fire.
void sheet_axes(Fire fire, vec3 to, out vec3 right, out vec3 forward, out vec3 up) {
    vec2  ahead = normalize(to.xz + vec2(1e-5, 0.0));
    float tilt  = 0.5 * clamp((to.y + 0.4 * fire.height) / max(length(to.xz), 1e-3), -2.0, 2.0);
    right       = vec3(-ahead.y, 0.0, ahead.x);
    forward     = normalize(vec3(ahead.x, tilt, ahead.y));
    up          = cross(right, forward);
}

// The box around a fire relative to its position
void fire_box(Fire fire, out vec3 low, out vec3 high) {
    float side = fire.radius * (1.25 + 0.45 * fire.turbulence);
    vec2  lean = fire.lean.xz;
    low        = vec3(min(lean.x, 0.0) - side, 0.0, min(lean.y, 0.0) - side);
    high       = vec3(max(lean.x, 0.0) + side, fire.height, max(lean.y, 0.0) + side);
}
