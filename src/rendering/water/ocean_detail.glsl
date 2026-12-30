// How finely the surface is divided.

#ifdef REFLECTION
const float EDGE_ANGLE = 0.040; // mirrors show less detail
#else
const float EDGE_ANGLE = 0.015; // length of an edge that is seen from a distance of 1, about 12 pixels in a window
#endif

// Length of the edges at this distance from the camera. Far away the surface is seen from the side, so its triangles look
// flat and may be larger.
float edge_length(float distance_to_camera) {
    return max(distance_to_camera * EDGE_ANGLE * (1.0 + distance_to_camera / 120.0), 0.05);
}
