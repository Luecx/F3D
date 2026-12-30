// Boxes around glowing volumes, whose shaders follow every view ray through them.

// Corner of a box from 0 to 1. Six rectangles with four vertices, counterclockwise when seen from outside.
vec3 box_corner(int side, int vertex) {
    int  axis     = side / 2;
    bool positive = side % 2 == 0;
    float u       = float(vertex & 1);
    vec3 corner;
    corner[axis]           = positive ? 1.0 : 0.0;
    corner[(axis + 1) % 3] = positive ? u : 1.0 - u;
    corner[(axis + 2) % 3] = float(vertex >> 1);
    return corner;
}

// Where a ray enters and leaves a box, in lengths of the ray. The start is never behind the origin, without a hit it lies after the end.
vec2 box_range(vec3 origin, vec3 ray, vec3 low, vec3 high) {
    vec3 safe_ray = mix(ray, vec3(1e-6), lessThan(abs(ray), vec3(1e-6)));
    vec3 a        = (low - origin) / safe_ray;
    vec3 b        = (high - origin) / safe_ray;
    vec3 enter    = min(a, b);
    vec3 leave    = max(a, b);
    return vec2(max(max(enter.x, enter.y), max(enter.z, 0.0)), min(min(leave.x, leave.y), leave.z));
}
