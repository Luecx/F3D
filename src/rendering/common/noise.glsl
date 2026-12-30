// Procedural noise without textures. All functions return values in 0..1.

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

// Value noise in x, its derivatives in yz
vec3 noise_with_gradient(vec2 p) {
    vec2 cell = floor(p);
    vec2 f    = p - cell;
    vec2 u    = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    vec2 du   = 30.0 * f * f * (f * (f - 2.0) + 1.0);

    float a = hash(cell);
    float b = hash(cell + vec2(1.0, 0.0));
    float c = hash(cell + vec2(0.0, 1.0));
    float d = hash(cell + vec2(1.0, 1.0));
    float k = a - b - c + d;
    return vec3(a + (b - a) * u.x + (c - a) * u.y + k * u.x * u.y, du * (vec2(b - a, c - a) + k * u.yx));
}

float noise(vec2 p) {
    return noise_with_gradient(p).x;
}

float fbm(vec2 p, int octaves) {
    const mat2 TURN      = mat2(0.8, 0.6, -0.6, 0.8); // hides the grid
    float      sum       = 0.0;
    float      amplitude = 0.5;
    float      total     = 0.0;
    for (int i = 0; i < octaves; ++i) {
        sum += amplitude * noise(p);
        total += amplitude;
        amplitude *= 0.5;
        p = TURN * p * 2.03;
    }
    return sum / total;
}

// Regular pattern that looks like noise, for spreading samples over neighbouring pixels
float interleaved_noise(vec2 pixel) {
    return fract(52.9829189 * fract(dot(pixel, vec2(0.06711056, 0.00583715))));
}

float hash_3d(vec3 p) {
    p = fract(p * 0.1031);
    p += dot(p, p.zyx + 31.32);
    return fract((p.x + p.y) * p.z);
}

float noise_3d(vec3 p) {
    vec3 cell = floor(p);
    vec3 f    = p - cell;
    vec3 u    = f * f * (3.0 - 2.0 * f);

    vec4 low  = vec4(hash_3d(cell), hash_3d(cell + vec3(1.0, 0.0, 0.0)), hash_3d(cell + vec3(0.0, 1.0, 0.0)), hash_3d(cell + vec3(1.0, 1.0, 0.0)));
    vec4 high = vec4(hash_3d(cell + vec3(0.0, 0.0, 1.0)), hash_3d(cell + vec3(1.0, 0.0, 1.0)), hash_3d(cell + vec3(0.0, 1.0, 1.0)), hash_3d(cell + vec3(1.0, 1.0, 1.0)));
    vec4 side = mix(low, high, u.z);
    vec2 edge = mix(side.xy, side.zw, u.y);
    return mix(edge.x, edge.y, u.x);
}
