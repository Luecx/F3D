// Camera and lights. Mirrors GpuFrame in gpu/gpu_frame.h and the light structs in gpu/.
// The handles of the shadow maps are 0 if the light casts no shadows, the one of the ambient occlusion if there is none.

struct DirectionalLight {
    vec3  color;
    float intensity;
    vec3  direction;
    float shadow_bias;
    mat4  view_projection;
    uvec2 shadow_map;
    float shadow_texel_size;
    float padding;
};

struct SpotLight {
    vec3  color;
    float intensity;
    vec3  position;
    float range;
    vec3  direction;
    float cos_inner;
    float cos_outer;
    float shadow_bias;
    uvec2 shadow_map;
    mat4  view_projection;
    float shadow_texel_size;
    float padding[3];
};

struct PointLight {
    vec3  color;
    float intensity;
    vec3  position;
    float radius;
    uvec2 shadow_map;
    float shadow_bias;
    float padding;
};

// Mirrors GpuEnvironment in gpu/gpu_environment.h
struct Environment {
    vec3  zenith_color;
    float cloud_cover;
    vec3  horizon_color;
    float fog_density;
    vec3  ambient_sky;
    float fog_falloff;
    vec3  ambient_ground;
    float exposure;
    uint  sky_visible;
    float light_shafts;
    float ambient_occlusion;
    float ambient_occlusion_radius;
    float bloom;
    float bloom_threshold;
    float padding[2];
};

layout(std430, row_major, binding = 1) readonly buffer Frame {
    mat4             view_projection;
    mat4             inverse_view_projection;
    vec3             camera_position;
    int              directional_light_count;
    int              spot_light_count;
    int              point_light_count;
    float            time; // in seconds
    uint             wireframe; // 1 if only the edges of the triangles are drawn
    uvec2            ambient_occlusion;
    vec2             padding;
    Environment      environment;
    DirectionalLight directional_lights[MAX_DIRECTIONAL_LIGHTS];
    SpotLight        spot_lights[MAX_SPOT_LIGHTS];
    PointLight       point_lights[MAX_POINT_LIGHTS];
} frame;
