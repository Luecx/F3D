// Short disturbances in which some horizontal stripes slip to the side. A triangle cannot be cut, so the model is drawn once for the
// stripes in place and once for each side. Every pass only keeps its own stripes.

#include "../common/frame.glsl"
#include "../common/noise.glsl"

// Whether there is a disturbance right now. They come at irregular times, about every three seconds.
bool is_disturbed(float seed) {
    const float INTERVAL = 2.8;
    const float DURATION = 0.32;
    float beat  = frame.time / INTERVAL + seed;
    float start = hash(vec2(floor(beat), 7.0 * seed)) * (1.0 - DURATION / INTERVAL);
    float since = (fract(beat) - start) * INTERVAL;
    return since > 0.0 && since < DURATION;
}

// During a disturbance the stripes jump some times per second.
float current_jump() {
    return floor(mod(frame.time, 1000.0) * 15.0);
}

// Which pass draws the stripe at this height: -1 and 1 have slipped, 0 is in place.
int slip_at(float height, float amount, float seed) {
    if (!is_disturbed(seed)) {
        return 0;
    }
    float jump   = current_jump();
    float random = hash(vec2(floor(height / 0.09 + 5.0 * hash(vec2(jump, 3.0))), jump));
    float share  = 0.16 * amount;
    return random < share ? -1 : random > 1.0 - share ? 1 : 0;
}

// How far they slip, in meters
float slip_width() {
    return 0.06 + 0.16 * hash(vec2(current_jump(), 11.0));
}
