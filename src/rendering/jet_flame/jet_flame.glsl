// Mirrors GpuJetFlame in gpu/gpu_jet_flame.h
struct JetFlame {
    vec3  position;
    float length;
    vec3  direction;
    float radius;
    vec3  core_color;
    float shock_distance;
    vec3  edge_color;
    float padding;
};

layout(std430, binding = JET_FLAME_BINDING) readonly buffer JetFlameBuffer {
    JetFlame jet_flames[];
};

// Half the width of the box around a jet relative to its radius. The light outside of it is too weak to be seen.
const float BOX_WIDTH = 1.7;

// Turns the axes of a jet into those of the world. Its z axis is the direction.
mat3 jet_axes(JetFlame jet) {
    vec3 side = normalize(cross(abs(jet.direction.y) < 0.9 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0), jet.direction));
    return mat3(side, cross(jet.direction, side), jet.direction);
}
