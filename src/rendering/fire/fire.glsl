// Mirrors GpuFire in gpu/gpu_fire.h
struct Fire {
    vec3  position;
    float height;
    vec3  lean;
    float radius;
    float speed;
    float turbulence;
    float intensity;
    float padding;
};

layout(std430, binding = FIRE_BINDING) readonly buffer FireBuffer {
    Fire fires[];
};

// The box around a fire relative to its position
void fire_box(Fire fire, out vec3 low, out vec3 high) {
    float side = fire.radius * (1.25 + 0.45 * fire.turbulence);
    vec2  lean = fire.lean.xz;
    low        = vec3(min(lean.x, 0.0) - side, 0.0, min(lean.y, 0.0) - side);
    high       = vec3(max(lean.x, 0.0) + side, fire.height, max(lean.y, 0.0) + side);
}
