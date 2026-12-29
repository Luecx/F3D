#version 460 core

#include "../common/bindless.glsl"
#include "../common/noise.glsl"
#include "../common/lighting.glsl"

layout(bindless_sampler) uniform sampler2D u_depth;

in vec2 v_uv;

layout(location = 0) out vec4 out_color;

// Sunlight that the fog scatters towards the camera. Follows the view ray and asks the shadow map at every step.
void main() {
    const int   STEPS        = 20;
    const float MAX_DISTANCE = 70.0;
    const float G            = 0.72; // how strongly the light keeps its direction

    vec4  position = frame.inverse_view_projection * vec4(vec3(v_uv, textureLod(u_depth, v_uv, 0.0).r) * 2.0 - 1.0, 1.0);
    vec3  way      = position.xyz / position.w - frame.camera_position;
    float distance = min(length(way), MAX_DISTANCE);
    vec3  ray      = normalize(way);
    float jitter   = interleaved_noise(gl_FragCoord.xy);

    vec3 sum = vec3(0.0);
    for (int i = 0; i < frame.directional_light_count; ++i) {
        DirectionalLight light = frame.directional_lights[i];
        if (!has_texture(light.shadow_map)) {
            continue; // without shadows there are no shafts
        }
        float cosine = dot(ray, -light.direction);
        float phase  = (1.0 - G * G) / (4.0 * PI * pow(1.0 + G * G - 2.0 * G * cosine, 1.5));
        float amount = 0.0;
        for (int j = 0; j < STEPS; ++j) {
            // Short steps close to the camera
            float t      = (float(j) + jitter) / float(STEPS);
            float length = distance * t * t;
            float width  = distance * 2.0 * t / float(STEPS);
            vec3  point  = frame.camera_position + ray * length;
            vec4  shadow = light.view_projection * vec4(point, 1.0);
            vec3  coords = shadow.xyz / shadow.w * 0.5 + 0.5;
            bool  inside = all(greaterThan(coords, vec3(0.0))) && all(lessThan(coords, vec3(1.0)));
            if (!inside || coords.z - light.shadow_bias <= textureLod(sampler2D(light.shadow_map), coords.xy, 0.0).r) {
                float density = frame.environment.fog_density * exp(-frame.environment.fog_falloff * point.y);
                amount += width * density * fog_transmittance(frame.camera_position, point);
            }
        }
        sum += light.color * light.intensity * phase * amount;
    }
    out_color = vec4(sum * frame.environment.light_shafts, 1.0);
}
