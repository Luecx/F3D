// Mirrors GpuInstance in gldata/gpu_instance.h

struct Instance {
    mat4 transform;
    vec4 custom;
};

layout(std430, row_major, binding = 0) readonly buffer InstanceBuffer {
    Instance instances[];
};
