#pragma once

/** @brief Number of draw calls in the last frame. */
struct RenderStatistics {
    int main_draw_calls {0};      ///< Opaque and transparent pass.
    int shadow_draw_calls {0};    ///< All shadow maps together.
};
