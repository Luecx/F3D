// Chars the surface of burning objects. Needs lighting.glsl.

#include "noise.glsl"

uniform vec4 u_burning; // where the fire started and how far it has come, in meters. Without a reach nothing burns.

in vec3 v_model_position; // in meters, but without the rotation and position of the object

vec3 random_3d(vec3 cell) {
    vec3 p = fract(cell * vec3(0.1031, 0.1030, 0.0973));
    p += dot(p, p.yxz + 33.33);
    return fract((p.xxy + p.yxx) * p.zyx);
}

// Charcoal breaks into pieces. Returns the distance to the next crack, about 0 to 1, and a random number for the piece.
vec2 charred_pieces(vec3 p) {
    vec3  cell    = floor(p);
    float nearest = 1e6;
    float second  = 1e6;
    float piece   = 0.0;
    for (int i = 0; i < 27; ++i) {
        vec3  neighbour = cell + vec3(i % 3, (i / 3) % 3, i / 9) - 1.0;
        vec3  random    = random_3d(neighbour);
        float distance  = length(neighbour + 0.15 + 0.7 * random - p);
        if (distance < nearest) {
            second  = nearest;
            nearest = distance;
            piece   = random.x;
        } else {
            second = min(second, distance);
        }
    }
    return vec2(second - nearest, piece);
}

// Tilts the normal like a surface with this height, in meters.
vec3 bumped_normal(vec3 normal, vec3 position, float height) {
    vec3  dx    = dFdx(position);
    vec3  dy    = dFdy(position);
    vec3  x     = cross(dy, normal);
    vec3  y     = cross(normal, dx);
    float area  = dot(dx, x);
    vec3  slope = sign(area) * (dFdx(height) * x + dFdy(height) * y);
    return normalize(abs(area) * normal - slope);
}

// Smooth noise on a surface in space, from 0 to 1
float surface_noise(vec3 p) {
    return (noise(p.xy + 3.7 * p.z) + noise(p.yz * 1.1 + 2.9 * p.x + 17.0) + noise(p.zx * 0.9 - 3.1 * p.y + 41.0)) / 3.0;
}

void burn(inout Surface surface) {
    if (u_burning.w <= 0.0) {
        return;
    }
    vec3  p       = v_model_position;
    float coarse  = surface_noise(p * 5.0);
    float fine    = surface_noise(p * 31.0);
    float burnt   = u_burning.w - distance(p, u_burning.xyz) + 0.45 * (coarse - 0.5) + 0.10 * (fine - 0.5); // behind the edge of the fire, in meters
    float charred = smoothstep(-0.01, 0.05, burnt);

    vec2  pieces  = charred_pieces((p + 0.05 * (coarse - 0.5)) * 24.0);
    float far     = smoothstep(0.4, 1.2, 24.0 * length(fwidth(p))); // where the pieces are smaller than the pixels
    float crack   = pieces.x + 0.08 * (fine - 0.5);
    float height  = 0.005 * charred * (1.0 - far) * smoothstep(0.0, 0.35, crack);
    surface.normal = bumped_normal(surface.normal, surface.position, height);

    // Brown before it burns, then black with some ash
    float ash          = smoothstep(0.50, 0.65, surface_noise(p * 7.0 + 5.0) + 0.3 * (fine - 0.5)) * smoothstep(0.1, 0.4, burnt);
    vec3  charcoal     = mix(vec3(0.012, 0.010, 0.009) + 0.02 * pieces.y, vec3(0.20, 0.19, 0.18), 0.6 * ash);
    surface.base_color = mix(surface.base_color * mix(vec3(1.0), vec3(0.22, 0.13, 0.08), smoothstep(-0.16, 0.0, burnt)), charcoal, charred);
    surface.metallic *= 1.0 - charred;
    surface.roughness = mix(surface.roughness, 0.9, charred);

    // The edge of the fire and the cracks behind it glow. The embers breathe slowly.
    float edge   = smoothstep(-0.01, 0.0, burnt) * (1.0 - smoothstep(0.0, 0.03, burnt)) * smoothstep(0.3, 0.6, fine);
    float breath = noise(vec2(3.0 * coarse + 5.0 * pieces.y, 0.8 * frame.time));
    float hot    = smoothstep(0.46, 0.68, surface_noise(p * 5.0 - 7.0) + 0.2 * (breath - 0.5));
    float glow   = charred * hot * (0.75 * mix(1.0 - smoothstep(0.0, 0.04 + 0.2 * hot, crack), 0.3, far) + 0.3 * hot * pieces.y);
    glow         = max(glow, edge);
    surface.emission = surface.emission * (1.0 - charred) + 2.2 * glow * mix(vec3(1.0, 0.07, 0.005), vec3(1.0, 0.30, 0.04), glow);
}
